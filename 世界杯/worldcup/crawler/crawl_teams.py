"""
世界杯球队数据爬虫
数据来源：维基百科 2026 FIFA World Cup 相关页面
功能：爬取48支参赛球队的基本信息（小组、大洲、FIFA排名等）

使用说明：
1. 本脚本需要在网络可正常访问外网的环境下运行
2. 依赖库：requests, beautifulsoup4, lxml
   安装命令：pip install requests beautifulsoup4 lxml
3. 运行：python crawler/crawl_teams.py
"""
import requests
from bs4 import BeautifulSoup
import sqlite3
import os
import time
import re

DB_PATH = os.path.join(os.path.dirname(__file__), '..', 'data', 'worldcup.db')

HEADERS = {
    'User-Agent': 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 '
                  '(KHTML, like Gecko) Chrome/124.0.0.0 Safari/537.36'
}

WIKI_URL = "https://en.wikipedia.org/wiki/2026_FIFA_World_Cup"


def fetch_page(url, retries=3):
    """带重试机制的页面请求"""
    for attempt in range(retries):
        try:
            resp = requests.get(url, headers=HEADERS, timeout=10)
            resp.raise_for_status()
            return resp.text
        except requests.RequestException as e:
            print(f"请求失败（第{attempt + 1}次）：{e}")
            time.sleep(2)
    return None


def parse_teams_from_groups(html):
    """
    从维基百科页面解析分组信息
    维基百科的世界杯页面通常有 "Group A" ~ "Group L" 的表格
    每个表格里包含球队名、FIFA排名等
    """
    soup = BeautifulSoup(html, 'lxml')
    teams = []

    # 查找所有小组标题（格式通常是 "Group A" 这样的 h3/h4 标签）
    group_headers = soup.find_all(['h3', 'h4'], string=re.compile(r'Group [A-L]'))

    for header in group_headers:
        group_name = header.get_text(strip=True).replace('[edit]', '').strip()

        # 找到该标题后面紧跟的表格
        table = header.find_next('table', class_='wikitable')
        if not table:
            continue

        rows = table.find_all('tr')[1:]  # 跳过表头
        for row in rows:
            cols = row.find_all(['td', 'th'])
            if len(cols) < 2:
                continue

            team_name = cols[0].get_text(strip=True)
            # 去掉脚注标记，如 "Mexico[A]" -> "Mexico"
            team_name = re.sub(r'\[.*?\]', '', team_name).strip()

            # 尝试提取FIFA排名（通常在括号里）
            rank_match = re.search(r'\((\d+)\)', cols[0].get_text())
            fifa_rank = int(rank_match.group(1)) if rank_match else None

            if team_name:
                teams.append({
                    'name': team_name,
                    'group_name': group_name,
                    'fifa_rank': fifa_rank
                })

    return teams


def save_teams_to_db(teams):
    """将爬取到的球队数据写入数据库"""
    conn = sqlite3.connect(DB_PATH)
    c = conn.cursor()

    inserted, updated = 0, 0
    for team in teams:
        c.execute("SELECT id FROM teams WHERE name = ?", (team['name'],))
        existing = c.fetchone()

        if existing:
            c.execute(
                "UPDATE teams SET group_name = ?, fifa_rank = ? WHERE name = ?",
                (team['group_name'], team['fifa_rank'], team['name'])
            )
            updated += 1
        else:
            c.execute(
                "INSERT INTO teams (name, group_name, fifa_rank) VALUES (?, ?, ?)",
                (team['name'], team['group_name'], team['fifa_rank'])
            )
            inserted += 1

    conn.commit()
    conn.close()
    print(f"数据写入完成：新增 {inserted} 条，更新 {updated} 条")


def main():
    print(f"开始爬取：{WIKI_URL}")
    html = fetch_page(WIKI_URL)

    if not html:
        print("页面获取失败，请检查网络连接")
        return

    teams = parse_teams_from_groups(html)
    print(f"解析到 {len(teams)} 支球队信息")

    if teams:
        for t in teams[:5]:
            print(f"  示例：{t}")
        save_teams_to_db(teams)
    else:
        print("未解析到球队数据，可能页面结构已变化，需要调整解析逻辑")
        print("建议：手动查看页面HTML结构，调整 parse_teams_from_groups 函数中的选择器")


if __name__ == '__main__':
    main()
