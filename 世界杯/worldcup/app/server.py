"""
世界杯数据分析系统 - Flask 后端
功能：
1. 提供球队/球员数据查询 API
2. 提供 AI 对话式问答接口（基于数据库内容回答问题，不做胜负预测）
"""
from flask import Flask, render_template, request, jsonify
import sqlite3
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(__file__)))

app = Flask(__name__,
            template_folder=os.path.join(os.path.dirname(__file__), '..', 'templates'),
            static_folder=os.path.join(os.path.dirname(__file__), '..', 'static'))

DB_PATH = os.path.join(os.path.dirname(__file__), '..', 'data', 'worldcup.db')


def get_db():
    conn = sqlite3.connect(DB_PATH)
    conn.row_factory = sqlite3.Row
    return conn


@app.route('/')
def index():
    return render_template('index.html')


@app.route('/api/teams')
def get_teams():
    """获取所有球队列表，支持按大洲/小组筛选"""
    conf = request.args.get('confederation')
    group = request.args.get('group')

    conn = get_db()
    query = "SELECT * FROM teams WHERE 1=1"
    params = []
    if conf:
        query += " AND confederation = ?"
        params.append(conf)
    if group:
        query += " AND group_name = ?"
        params.append(group)
    query += " ORDER BY fifa_rank IS NULL, fifa_rank, name"

    rows = conn.execute(query, params).fetchall()
    conn.close()
    return jsonify([dict(r) for r in rows])


@app.route('/api/team/<team_name>')
def get_team_detail(team_name):
    """获取单支球队详情及球员名单"""
    conn = get_db()
    team = conn.execute("SELECT * FROM teams WHERE name = ?", (team_name,)).fetchone()
    if not team:
        conn.close()
        return jsonify({"error": "球队未找到"}), 404

    players = conn.execute(
        "SELECT * FROM players WHERE team_id = ? ORDER BY is_captain DESC, position", (team['id'],)
    ).fetchall()
    conn.close()

    result = dict(team)
    result['players'] = [dict(p) for p in players]
    return jsonify(result)


@app.route('/api/players/search')
def search_players():
    """搜索球员"""
    name = request.args.get('name', '')
    conn = get_db()
    rows = conn.execute('''
        SELECT players.*, teams.name as team_name
        FROM players JOIN teams ON players.team_id = teams.id
        WHERE players.name LIKE ?
        ORDER BY players.name
    ''', (f'%{name}%',)).fetchall()
    conn.close()
    return jsonify([dict(r) for r in rows])


@app.route('/api/stats/confederations')
def confederation_stats():
    """各大洲球队数量统计，用于可视化图表"""
    conn = get_db()
    rows = conn.execute('''
        SELECT confederation, COUNT(*) as team_count
        FROM teams
        WHERE confederation IS NOT NULL
        GROUP BY confederation
        ORDER BY team_count DESC
    ''').fetchall()
    conn.close()
    return jsonify([dict(r) for r in rows])


@app.route('/api/agent/ask', methods=['POST'])
def agent_ask():
    """
    AI Agent 问答接口
    基于数据库真实数据回答用户问题，明确不做胜负预测/赌博相关回答
    """
    data = request.get_json()
    question = data.get('question', '').strip()

    if not question:
        return jsonify({"answer": "请输入你想了解的问题，比如：阿根廷队有哪些球员？"})

    # 关键词拦截：明确拒绝赌博/下注相关问题
    betting_keywords = ['下注', '投注', '赔率', '买球', '竞猜', '会赢', '会赢吗', '能赢吗', '稳赢', '推荐买']
    if any(kw in question for kw in betting_keywords):
        return jsonify({
            "answer": "抱歉，本系统不提供胜负预测、下注建议或赔率分析。我可以帮你查询球队历史数据、球员信息、赛程等客观事实信息，比如\"阿根廷队的队长是谁\"或\"摩洛哥队历史最好成绩是什么\"。"
        })

    answer = build_answer_from_db(question)
    return jsonify({"answer": answer})


def build_answer_from_db(question):
    """
    基于规则+数据库的简易问答引擎
    （可扩展为调用大模型API做更自然的语言理解，这里先用关键词匹配确保可控、准确、不编造数据）
    """
    conn = get_db()
    q = question

    # 中文球队名 -> 英文数据库名 映射表（数据库存的是英文名）
    CN_TO_EN = {
        '阿根廷': 'Argentina', '巴西': 'Brazil', '法国': 'France', '英格兰': 'England',
        '葡萄牙': 'Portugal', '德国': 'Germany', '西班牙': 'Spain', '荷兰': 'Netherlands',
        '比利时': 'Belgium', '克罗地亚': 'Croatia', '摩洛哥': 'Morocco', '乌拉圭': 'Uruguay',
        '美国': 'United States', '墨西哥': 'Mexico', '加拿大': 'Canada', '日本': 'Japan',
        '韩国': 'Korea Republic', '伊朗': 'Iran', '沙特': 'Saudi Arabia', '沙特阿拉伯': 'Saudi Arabia',
        '塞内加尔': 'Senegal', '埃及': 'Egypt', '阿尔及利亚': 'Algeria', '突尼斯': 'Tunisia',
        '瑞士': 'Switzerland', '苏格兰': 'Scotland', '奥地利': 'Austria', '挪威': 'Norway',
        '瑞典': 'Sweden', '土耳其': 'Turkiye', '哥伦比亚': 'Colombia', '厄瓜多尔': 'Ecuador',
        '巴拉圭': 'Paraguay', '伊拉克': 'Iraq', '约旦': 'Jordan', '乌兹别克斯坦': 'Uzbekistan',
        '卡塔尔': 'Qatar', '新西兰': 'New Zealand', '刚果民主共和国': 'DR Congo',
        '佛得角': 'Cape Verde', '牙买加': 'Jamaica', '库拉索': 'Curacao', '海地': 'Haiti',
        '巴拿马': 'Panama', '捷克': 'Czechia', '波黑': 'Bosnia and Herzegovina',
    }

    # 先按中文映射表查找，再尝试英文直接匹配
    teams = conn.execute("SELECT * FROM teams").fetchall()
    mentioned_team = None

    for cn_name, en_name in CN_TO_EN.items():
        if cn_name in q:
            mentioned_team = next((t for t in teams if t['name'] == en_name), None)
            if mentioned_team:
                break

    if not mentioned_team:
        for t in teams:
            if t['name'].lower() in q.lower():
                mentioned_team = t
                break

    if mentioned_team:
        team_id = mentioned_team['id']

        if '队长' in q or 'captain' in q.lower():
            captain = conn.execute(
                "SELECT * FROM players WHERE team_id = ? AND is_captain = 1", (team_id,)
            ).fetchone()
            conn.close()
            if captain:
                return f"{mentioned_team['name']} 的队长是 {captain['name']}（{captain['club']}）。"
            return f"数据库中暂无 {mentioned_team['name']} 队长的记录。"

        if '球员' in q or '名单' in q or 'squad' in q.lower() or 'player' in q.lower():
            players = conn.execute(
                "SELECT * FROM players WHERE team_id = ? ORDER BY position", (team_id,)
            ).fetchall()
            conn.close()
            if players:
                names = "、".join([p['name'] for p in players[:10]])
                more = f"等共{len(players)}人" if len(players) > 10 else ""
                return f"{mentioned_team['name']} 队的部分球员：{names}{more}。"
            return f"数据库中暂无 {mentioned_team['name']} 的球员名单数据。"

        if '排名' in q or 'rank' in q.lower():
            conn.close()
            rank = mentioned_team['fifa_rank']
            return f"{mentioned_team['name']} 的 FIFA 排名信息：{rank if rank else '暂无记录'}。" 

        if '小组' in q or 'group' in q.lower():
            conn.close()
            return f"{mentioned_team['name']} 所在分组：{mentioned_team['group_name'] or '暂无记录'}。"

        if '世界杯' in q and ('次数' in q or '参加' in q or '历史' in q):
            conn.close()
            return f"{mentioned_team['name']} 历史上共参加过 {mentioned_team['world_cups_played']} 次世界杯。" + \
                   (f" 最好成绩：{mentioned_team['best_result']}" if mentioned_team['best_result'] else "")

        # 默认返回球队概况
        conn.close()
        info = []
        if mentioned_team['confederation']:
            info.append(f"所属大洲足联：{mentioned_team['confederation']}")
        if mentioned_team['group_name']:
            info.append(f"分组：{mentioned_team['group_name']}")
        if mentioned_team['world_cups_played']:
            info.append(f"历史参赛次数：{mentioned_team['world_cups_played']}次")
        if mentioned_team['is_host']:
            info.append("本届赛事东道主")
        return f"{mentioned_team['name']}：" + "，".join(info) if info else f"暂无 {mentioned_team['name']} 的详细数据。"

    conn.close()
    return ("没有在数据库中找到匹配的球队信息。你可以这样问我：\n"
            "「阿根廷队的队长是谁」\n"
            "「阿根廷队有哪些球员」\n"
            "「摩洛哥历史上参加过几次世界杯」\n"
            "「英格兰队在哪个小组」")


if __name__ == '__main__':
    app.run(debug=True, host='0.0.0.0', port=5000)
