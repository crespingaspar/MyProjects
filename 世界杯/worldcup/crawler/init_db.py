"""
数据库初始化脚本
创建世界杯数据分析系统所需的表结构
"""
import sqlite3
import os

DB_PATH = os.path.join(os.path.dirname(__file__), '..', 'data', 'worldcup.db')

def init_db():
    conn = sqlite3.connect(DB_PATH)
    c = conn.cursor()

    # 球队表
    c.execute('''CREATE TABLE IF NOT EXISTS teams (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        name TEXT NOT NULL UNIQUE,
        confederation TEXT,
        fifa_rank INTEGER,
        group_name TEXT,
        is_host INTEGER DEFAULT 0,
        world_cups_played INTEGER,
        best_result TEXT,
        coach TEXT
    )''')

    # 球员表
    c.execute('''CREATE TABLE IF NOT EXISTS players (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        team_id INTEGER,
        name TEXT NOT NULL,
        position TEXT,
        age INTEGER,
        club TEXT,
        caps INTEGER,
        goals INTEGER,
        is_captain INTEGER DEFAULT 0,
        FOREIGN KEY (team_id) REFERENCES teams(id)
    )''')

    # 比赛表（用于存储小组赛/淘汰赛战绩）
    c.execute('''CREATE TABLE IF NOT EXISTS matches (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        home_team TEXT,
        away_team TEXT,
        home_score INTEGER,
        away_score INTEGER,
        match_date TEXT,
        stage TEXT,
        venue TEXT,
        group_name TEXT
    )''')

    # 历史交锋记录表
    c.execute('''CREATE TABLE IF NOT EXISTS head_to_head (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        team_a TEXT,
        team_b TEXT,
        team_a_wins INTEGER DEFAULT 0,
        team_b_wins INTEGER DEFAULT 0,
        draws INTEGER DEFAULT 0,
        last_match_date TEXT,
        last_match_score TEXT
    )''')

    conn.commit()

    tables = c.execute("SELECT name FROM sqlite_master WHERE type='table'").fetchall()
    print(f"数据库初始化完成，共创建 {len(tables)} 张表：{[t[0] for t in tables]}")

    conn.close()

if __name__ == '__main__':
    init_db()
