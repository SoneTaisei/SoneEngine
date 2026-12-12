@echo off
chcp 65001 > nul
echo ==============================================
echo [ローカルAI] デバッグアドバイザーに問い合わせ中...
echo ==============================================

curl -s http://localhost:1234/v1/chat/completions ^
  -H "Content-Type: application/json" ^
  -d "{\"model\": \"qwen2.5-coder-7b-instruct\", \"messages\": [{\"role\": \"user\", \"content\": \"C++のビルドエラーです。コード修正案は出さず、原因とチェックすべき箇所を3つ教えてください。\\n\\n【エラー】fatal error C1083: Cannot open include file: 'Player.h': No such file or directory\"}]}"

echo.
echo ==============================================
pause