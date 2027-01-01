#pragma once

class GameObject;

/// <summary>
/// GameObjectにアタッチされる全コンポーネントの基底インターフェース
/// </summary>
class IComponent {
public:
    virtual ~IComponent() = default;

    /// <summary>
    /// コンポーネント追加時に1度だけ呼ばれる初期化処理
    /// </summary>
    virtual void Initialize() {}

    /// <summary>
    /// 毎フレーム呼ばれる更新処理
    /// </summary>
    virtual void Update() {}

    /// <summary>
    /// 毎フレーム呼ばれる描画登録・描画処理
    /// </summary>
    virtual void Draw() {}

    /// <summary>
    /// デバッグUI（ImGui）の描画処理
    /// </summary>
    virtual void DisplayImGui() {}

    GameObject* GetGameObject() const { return gameObject_; }
    void SetGameObject(GameObject* go) { gameObject_ = go; }

    /// <summary>
    /// コンポーネントが有効かどうかを取得する（無効時はGameObject::Draw()等で描画をスキップされる）
    /// </summary>
    bool IsEnabled() const { return enabled_; }

    /// <summary>
    /// コンポーネントの有効・無効を設定する（3Dモデルを設定したブロックの立方体プリミティブを消す用途など）
    /// </summary>
    void SetEnabled(bool enabled) { enabled_ = enabled; }

private:
    // このコンポーネントを所有するGameObjectへのポインタ（非所有、未アタッチ時はnullptr）
    GameObject* gameObject_ = nullptr;
    // コンポーネントが有効かどうかのフラグ（false時は描画などがスキップされる）
    bool enabled_ = true;
};
