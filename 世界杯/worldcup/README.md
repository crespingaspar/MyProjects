# 世界杯数据分析与人机交互系统

一个基于真实数据的 2026 世界杯球队/球员数据分析平台，支持爬虫采集、数据库存储、可视化展示与自然语言问答。

## ⚠️ 重要说明

本系统**不提供任何形式的赛事胜负预测、下注建议或博彩相关功能**。系统定位是体育数据查询与分析工具，所有回答均基于真实历史数据，AI 问答模块已内置关键词拦截，会主动拒绝下注/赔率类问题。

## 功能模块

1. **数据爬虫**（`crawler/crawl_teams.py`）：从 Wikipedia 等公开页面爬取球队分组、排名等信息
2. **真实数据填充**（`crawler/seed_real_data.py`、`seed_players.py`）：内置 2026 世界杯 45+ 支球队及阿根廷队完整 26 人名单的真实数据，作为爬虫之外的数据保障
3. **后端 API**（`app/server.py`）：Flask 提供球队查询、球员搜索、统计图表数据、AI 问答接口
4. **前端界面**（`templates/index.html`）：球队列表、详情面板、对话式问答、大洲分布统计图

## 目录结构

```
worldcup/
├── crawler/
│   ├── init_db.py          # 数据库表结构初始化
│   ├── crawl_teams.py       # 真实爬虫脚本（需联网运行）
│   ├── seed_real_data.py    # 真实球队基础数据
│   └── seed_players.py      # 真实球员数据（阿根廷队示例）
├── app/
│   └── server.py            # Flask 后端 + API + Agent问答逻辑
├── templates/
│   └── index.html           # 前端页面
├── data/
│   └── worldcup.db          # SQLite 数据库（运行后自动生成）
├── run.py                   # 一键启动脚本
└── requirements.txt
```

## 本地运行步骤

### 1. 安装依赖
```bash
pip install -r requirements.txt
```

### 2. 一键启动（自动初始化数据库并填充真实数据）
```bash
python run.py
```

### 3. 浏览器访问
```
http://127.0.0.1:5000
```

### 4.（可选）重新运行爬虫获取最新数据
如果想测试真实爬虫流程（需要网络可访问 Wikipedia）：
```bash
python crawler/crawl_teams.py
```
注意：网站 HTML 结构可能随时间变化，若爬虫解析不到数据，需要打开目标页面查看实际结构，调整 `crawl_teams.py` 中的 BeautifulSoup 选择器逻辑。这是爬虫开发中的正常迭代过程。

## API 接口说明

| 接口 | 方法 | 说明 |
|---|---|---|
| `/api/teams` | GET | 获取球队列表，支持 `?confederation=UEFA` 筛选 |
| `/api/team/<name>` | GET | 获取指定球队详情及球员名单 |
| `/api/players/search?name=xxx` | GET | 按姓名搜索球员 |
| `/api/stats/confederations` | GET | 各大洲球队数量统计 |
| `/api/agent/ask` | POST | AI 问答接口，body: `{"question": "..."}` |

## 技术栈

- **后端**：Python + Flask
- **数据库**：SQLite
- **爬虫**：requests + BeautifulSoup4 + lxml
- **前端**：原生 HTML/CSS/JavaScript（无框架依赖，加载快）

## 已知限制 / 后续可扩展方向

- 当前球员数据仅完整覆盖阿根廷队（26人），其余球队仅有基础信息，可按 `seed_players.py` 的模式扩展更多球队
- AI 问答模块目前基于关键词规则匹配，可扩展为调用大模型 API（如通过 function calling 让大模型生成 SQL 查询）做更自然的语言理解
- 爬虫目前针对 Wikipedia 页面结构编写，可扩展支持 ESPN、FIFA官网等更多数据源
- 比赛比分（matches 表）和历史交锋（head_to_head 表）已建好表结构，可补充真实赛程数据后接入
