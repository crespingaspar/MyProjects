"""
真实球员数据填充脚本
数据来源：FIFA官网、AP通讯社、Olympics.com等权威媒体 2026年6月报道
内容：阿根廷队2026世界杯26人正式名单（真实数据）
"""
import sqlite3
import os

DB_PATH = os.path.join(os.path.dirname(__file__), '..', 'data', 'worldcup.db')

# 阿根廷队2026世界杯26人大名单（真实数据，来源：AP通讯社2026年报道）
ARGENTINA_SQUAD = [
    # 门将
    {"name": "Emiliano Martinez", "position": "GK", "club": "Aston Villa"},
    {"name": "Geronimo Rulli", "position": "GK", "club": "Olympique de Marseille"},
    {"name": "Juan Musso", "position": "GK", "club": "Atletico de Madrid"},
    # 后卫
    {"name": "Gonzalo Montiel", "position": "DF", "club": "River Plate"},
    {"name": "Nahuel Molina", "position": "DF", "club": "Atletico de Madrid"},
    {"name": "Lisandro Martinez", "position": "DF", "club": "Manchester United"},
    {"name": "Nicolas Otamendi", "position": "DF", "club": "Benfica"},
    {"name": "Leonardo Balerdi", "position": "DF", "club": "Olympique de Marseille"},
    {"name": "Cristian Romero", "position": "DF", "club": "Tottenham"},
    {"name": "Nicolas Tagliafico", "position": "DF", "club": "Olympique de Lyon"},
    {"name": "Facundo Medina", "position": "DF", "club": "Olympique de Marseille"},
    # 中场
    {"name": "Giovani Lo Celso", "position": "MF", "club": "Real Betis"},
    {"name": "Leandro Paredes", "position": "MF", "club": "Boca Juniors"},
    {"name": "Rodrigo De Paul", "position": "MF", "club": "Inter Miami"},
    {"name": "Exequiel Palacios", "position": "MF", "club": "Bayer Leverkusen"},
    {"name": "Enzo Fernandez", "position": "MF", "club": "Chelsea"},
    {"name": "Alexis Mac Allister", "position": "MF", "club": "Liverpool"},
    {"name": "Valentin Barco", "position": "MF", "club": "RC Strasbourg"},
    # 前锋
    {"name": "Lionel Messi", "position": "FW", "club": "Inter Miami", "caps": 198, "goals": 116, "is_captain": 1},
    {"name": "Nicolas Paz", "position": "FW", "club": "Como 1907"},
    {"name": "Thiago Almada", "position": "FW", "club": "Atletico de Madrid"},
    {"name": "Nicolas Gonzalez", "position": "FW", "club": "Atletico de Madrid"},
    {"name": "Giuliano Simeone", "position": "FW", "club": "Atletico de Madrid"},
    {"name": "Lautaro Martinez", "position": "FW", "club": "Inter Milan", "goals": 36},
    {"name": "Jose Manuel Lopez", "position": "FW", "club": "Palmeiras"},
    {"name": "Julian Alvarez", "position": "FW", "club": "Atletico de Madrid"},
]


def seed_players():
    conn = sqlite3.connect(DB_PATH)
    c = conn.cursor()

    c.execute("SELECT id FROM teams WHERE name = 'Argentina'")
    row = c.fetchone()
    if not row:
        print("错误：数据库中未找到 Argentina 球队记录，请先运行 seed_real_data.py")
        return
    team_id = row[0]

    # 更新阿根廷队主教练信息
    c.execute("UPDATE teams SET coach = 'Lionel Scaloni' WHERE id = ?", (team_id,))

    inserted = 0
    for p in ARGENTINA_SQUAD:
        c.execute("SELECT id FROM players WHERE team_id = ? AND name = ?", (team_id, p['name']))
        if c.fetchone():
            continue
        c.execute('''INSERT INTO players (team_id, name, position, club, caps, goals, is_captain)
                     VALUES (?, ?, ?, ?, ?, ?, ?)''',
                  (team_id, p['name'], p['position'], p['club'],
                   p.get('caps'), p.get('goals'), p.get('is_captain', 0)))
        inserted += 1

    conn.commit()
    print(f"已写入阿根廷队 {inserted} 名球员的真实数据（来源：FIFA/AP通讯社）")
    conn.close()


if __name__ == '__main__':
    seed_players()
