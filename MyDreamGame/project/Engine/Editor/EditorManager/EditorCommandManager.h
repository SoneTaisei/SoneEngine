#pragma once
#ifdef USE_IMGUI
#include <functional>
#include <memory>
#include <vector>

class EditorManager;
class SceneManager;

/// <summary>
/// エディターのUndo/Redoコマンド基底インターフェース
/// </summary>
class IEditorCommand {
public:
    virtual ~IEditorCommand() = default;

    /// <summary>
    /// 操作を取り消して元の状態へ戻す
    /// </summary>
    virtual void Undo() = 0;

    /// <summary>
    /// 取り消した操作をやり直す
    /// </summary>
    virtual void Redo() = 0;
};

/// <summary>
/// 任意の型の変数値を書き換えるUndo/Redoコマンド
/// </summary>
template <typename T>
class ValueEditCommand : public IEditorCommand {
public:
    /// <summary>
    /// 値編集コマンドを生成する
    /// </summary>
    /// <param name="target">編集対象変数へのポインタ（非所有）</param>
    /// <param name="oldVal">変更前の値</param>
    /// <param name="newVal">変更後の値</param>
    /// <param name="onUpdate">Undo/Redo実行後に呼び出す更新コールバック（任意）</param>
    ValueEditCommand(T *target, const T &oldVal, const T &newVal, std::function<void()> onUpdate = nullptr)
        : target_(target), oldValue_(oldVal), newValue_(newVal), onUpdate_(onUpdate) {}

    /// <summary>
    /// 対象変数を変更前の値に戻す
    /// </summary>
    void Undo() override {
        if (target_) {
            *target_ = oldValue_;
            if (onUpdate_) {
                onUpdate_();
            }
        }
    }

    /// <summary>
    /// 対象変数を変更後の値へ再適用する
    /// </summary>
    void Redo() override {
        if (target_) {
            *target_ = newValue_;
            if (onUpdate_) {
                onUpdate_();
            }
        }
    }

private:
    // 書き換え対象変数へのポインタ（非所有、無効時はnullptr）
    T *target_ = nullptr;
    // Undo時に復元する変更前の値
    T oldValue_;
    // Redo時に適用する変更後の値
    T newValue_;
    // 値の復元・再適用後に実行するコールバック関数
    std::function<void()> onUpdate_;
};

/// <summary>
/// 任意のラムダ・関数オブジェクトでUndo/Redo処理を定義する汎用コマンド
/// </summary>
class ActionCommand : public IEditorCommand {
public:
    /// <summary>
    /// Undo/Redo用の処理を指定してコマンドを生成する
    /// </summary>
    ActionCommand(std::function<void()> undo, std::function<void()> redo)
        : undoAction_(undo), redoAction_(redo) {}

    /// <summary>
    /// 登録されたUndo処理を実行する
    /// </summary>
    void Undo() override { if (undoAction_) undoAction_(); }

    /// <summary>
    /// 登録されたRedo処理を実行する
    /// </summary>
    void Redo() override { if (redoAction_) redoAction_(); }
private:
    // Undo時に実行される処理
    std::function<void()> undoAction_;
    // Redo時に実行される処理
    std::function<void()> redoAction_;
};

/// <summary>
/// エディターのコマンド履歴（Undo/Redoスタック）を管理するクラス
/// </summary>
class EditorCommandManager {
public:
    EditorCommandManager() = default;
    ~EditorCommandManager() = default;

    /// <summary>
    /// 値編集コマンドを生成して履歴へ積む
    /// </summary>
    template <typename T>
    void PushValueCommand(T *target, const T &oldVal, const T &newVal, std::function<void()> onUpdate = nullptr) {
        PushCommand(std::make_shared<ValueEditCommand<T>>(target, oldVal, newVal, onUpdate));
    }

    /// <summary>
    /// 汎用アクションコマンドを生成して履歴へ積む
    /// </summary>
    void PushActionCommand(std::function<void()> undo, std::function<void()> redo) {
        PushCommand(std::make_shared<ActionCommand>(undo, redo));
    }

    /// <summary>
    /// コマンドをUndoスタックへ追加し、Redoスタックをクリアする
    /// </summary>
    void PushCommand(std::shared_ptr<IEditorCommand> cmd) {
        undoStack_.push_back(cmd);
        if (undoStack_.size() > kMaxHistorySize) {
            undoStack_.erase(undoStack_.begin());
        }
        redoStack_.clear();
    }

    /// <summary>
    /// 直近のコマンドを取り消す
    /// </summary>
    void Undo();

    /// <summary>
    /// 直前に取り消したコマンドをやり直す
    /// </summary>
    void Redo();

    /// <summary>
    /// Undo/Redo履歴をすべてクリアする
    /// </summary>
    void Clear() {
        undoStack_.clear();
        redoStack_.clear();
    }
    bool CanUndo() const { return !undoStack_.empty(); }
    bool CanRedo() const { return !redoStack_.empty(); }

    /// <summary>
    /// Ctrl+Z / Ctrl+Y 等のショートカット入力を監視し、アクティブなサブエディターのUndo/Redoを実行する
    /// </summary>
    void UpdateShortcuts(EditorManager *em, SceneManager *sceneManager);

private:
    // 保持するコマンド履歴の最大件数
    static constexpr size_t kMaxHistorySize = 100;
    // Undo実行待ちのコマンド履歴スタック
    std::vector<std::shared_ptr<IEditorCommand>> undoStack_;
    // Redo実行待ちのコマンド履歴スタック
    std::vector<std::shared_ptr<IEditorCommand>> redoStack_;
};

#endif // USE_IMGUI
