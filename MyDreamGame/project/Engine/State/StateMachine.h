#pragma once
#include "IState.h"
#include <memory>
#include <utility>

/// <summary>
/// 汎用ステートマシン（エンジン共通）
/// TOwner: ステートを持つオーナー型
/// </summary>
template <typename TOwner>
class StateMachine {
public:
    StateMachine() = default;
    ~StateMachine() = default;

    /// <summary>
    /// 現在のステートを終了し、新しいステートへ切り替える
    /// </summary>
    /// <param name="nextState">切り替え先のステート（nullptr指定時は現在のステートを終了のみ行う）</param>
    /// <param name="owner">ステートを所有するオーナーへのポインタ（非所有）</param>
    void ChangeState(std::unique_ptr<IState<TOwner>> nextState, TOwner* owner) {
        if (currentState_) {
            currentState_->Exit(owner);
        }
        currentState_ = std::move(nextState);
        if (currentState_) {
            currentState_->Enter(owner);
        }
    }

    /// <summary>
    /// 現在のステートの更新処理を呼び出す
    /// </summary>
    /// <param name="owner">ステートを所有するオーナーへのポインタ（非所有）</param>
    /// <param name="deltaTime">前フレームからの経過時間（秒）</param>
    void Update(TOwner* owner, float deltaTime) {
        if (currentState_) {
            currentState_->Update(owner, deltaTime);
        }
    }

    /// <summary>
    /// 現在アクティブなステートを取得する
    /// </summary>
    /// <returns>現在のステートへの非所有ポインタ（未設定時はnullptr）</returns>
    IState<TOwner>* GetCurrentState() const {
        return currentState_.get();
    }

private:
    // 現在実行中のステートインスタンス（未設定時はnullptr）
    std::unique_ptr<IState<TOwner>> currentState_;
};
