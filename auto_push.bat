@echo off
chcp 65001 >nul
echo 正在检查新项目并推送到 GitHub...
cd /d %~dp0

git add .

set "msg=Auto update %date% %time%"
git commit -m "%msg%"

git push origin main

echo 推送完成！
pause