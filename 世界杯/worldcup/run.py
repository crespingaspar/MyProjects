"""
一键启动脚本
功能：
1. 检查数据库是否已初始化，没有则自动初始化
2. 检查是否已有数据，没有则自动填充真实球队/球员数据
3. 启动 Flask Web 服务

使用方法：python run.py
"""
import os
import sys
import subprocess

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
DB_PATH = os.path.join(BASE_DIR, 'data', 'worldcup.db')


def check_and_setup():
    if not os.path.exists(DB_PATH):
        print("未检测到数据库，正在初始化...")
        subprocess.run([sys.executable, os.path.join(BASE_DIR, 'crawler', 'init_db.py')])
        subprocess.run([sys.executable, os.path.join(BASE_DIR, 'crawler', 'seed_real_data.py')])
        subprocess.run([sys.executable, os.path.join(BASE_DIR, 'crawler', 'seed_players.py')])
    else:
        import sqlite3
        conn = sqlite3.connect(DB_PATH)
        count = conn.execute("SELECT COUNT(*) FROM teams").fetchone()[0]
        conn.close()
        if count == 0:
            print("数据库为空，正在填充真实数据...")
            subprocess.run([sys.executable, os.path.join(BASE_DIR, 'crawler', 'seed_real_data.py')])
            subprocess.run([sys.executable, os.path.join(BASE_DIR, 'crawler', 'seed_players.py')])
        else:
            print(f"数据库已就绪，共有 {count} 支球队数据")


def main():
    check_and_setup()
    print("\n" + "=" * 50)
    print("世界杯数据分析台 启动中...")
    print("浏览器访问: http://127.0.0.1:5000")
    print("=" * 50 + "\n")

    sys.path.insert(0, os.path.join(BASE_DIR, 'app'))
    from server import app
    app.run(debug=False, host='0.0.0.0', port=5000)


if __name__ == '__main__':
    main()
