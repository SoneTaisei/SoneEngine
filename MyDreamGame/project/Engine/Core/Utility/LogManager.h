#pragma once
#include <string>
#include <mutex>
#include <deque>

/// <summary>
/// ログの重要度レベル
/// </summary>
enum class LogLevel {
    Info,    // 通常情報
    Warning, // 警告
    Error    // エラー
};

/// <summary>
/// ログ1件分のデータ
/// </summary>
struct LogEntry {
    // ログの重要度レベル
    LogLevel level;
    // ログ本文
    std::string message;
    // 記録時刻の文字列表現（HH:MM:SS）
    std::string timeStr;
};

/// <summary>
/// スレッドセーフなログ収集とImGuiログウィンドウ描画を行うシングルトン
/// </summary>
class LogManager {
public:
    static LogManager* GetInstance();

    /// <summary>
    /// ログを1件追加し、デバッグ出力にも書き出す（スレッドセーフ）
    /// </summary>
    void AddLog(LogLevel level, const std::string& message);

    /// <summary>
    /// 保持しているログ履歴をすべて消去する
    /// </summary>
    void ClearLogs();

    /// <summary>
    /// ImGui上にログウィンドウを描画する
    /// </summary>
    void Draw();

private:
    LogManager() = default;
    ~LogManager() = default;
    LogManager(const LogManager&) = delete;
    LogManager& operator=(const LogManager&) = delete;

    // 保持しているログ履歴（最大1000件）
    std::deque<LogEntry> logs_;
    // ログ履歴へのアクセスをスレッドセーフにするためのミューテックス
    std::mutex mutex_;

    // ImGui描画時に最新ログへ自動スクロールするかのフラグ
    bool autoScroll_ = true;
};
