#pragma once
#ifdef USE_IMGUI
#include <memory>

class SceneManager;
class EditorManager;
class Object3D;
class GameObject;
class ParticleManager;
class PrimitiveObject;

/// <summary>
/// シーン内の配置オブジェクト一覧と選択状態を管理するヒエラルキーウィンドウクラス
/// </summary>
class EditorHierarchy {
public:
    EditorHierarchy() = default;
    ~EditorHierarchy() = default;

    /// <summary>
    /// ヒエラルキーウィンドウのImGui UIを描画し、オブジェクト選択や追加・削除操作を処理する
    /// </summary>
    /// <param name="pOpen">ウィンドウ表示状態フラグへのポインタ（非所有、nullptr時は描画しない）</param>
    /// <param name="editorManager">EditorManagerへのポインタ（非所有）</param>
    /// <param name="sceneManager">SceneManagerへのポインタ（非所有）</param>
    void Draw(bool* pOpen, EditorManager* editorManager, SceneManager* sceneManager);

    Object3D* GetSelectedObject() const { return selectedObject_; }
    void SetSelectedObject(Object3D* obj) { selectedObject_ = obj; }

    std::shared_ptr<GameObject> GetSelectedGameObject() const { return selectedGameObject_; }
    void SetSelectedGameObject(std::shared_ptr<GameObject> obj) { selectedGameObject_ = obj; }

    ParticleManager* GetSelectedParticle() const { return selectedParticle_; }
    void SetSelectedParticle(ParticleManager* particle) { selectedParticle_ = particle; }

    PrimitiveObject* GetSelectedPrimitive() const { return selectedPrimitive_; }
    void SetSelectedPrimitive(PrimitiveObject* prim) { selectedPrimitive_ = prim; }

    bool IsPlayerSelected() const { return isPlayerSelected_; }
    void SetPlayerSelected(bool selected) { isPlayerSelected_ = selected; }

    /// <summary>
    /// すべてのオブジェクト選択状態を解除する
    /// </summary>
    void ClearSelection() {
        selectedObject_ = nullptr;
        selectedGameObject_ = nullptr;
        selectedParticle_ = nullptr;
        selectedPrimitive_ = nullptr;
        isPlayerSelected_ = false;
    }

private:
    // 選択中のObject3D（非所有、未選択時はnullptr）
    Object3D* selectedObject_ = nullptr;
    // 選択中のGameObject（未選択時はnullptr）
    std::shared_ptr<GameObject> selectedGameObject_ = nullptr;
    // 選択中のパーティクルマネージャ（非所有、未選択時はnullptr）
    ParticleManager* selectedParticle_ = nullptr;
    // 選択中のプリミティブオブジェクト（非所有、未選択時はnullptr）
    PrimitiveObject* selectedPrimitive_ = nullptr;
    // 2Dプレイヤーが選択されているかどうかのフラグ
    bool isPlayerSelected_ = false;
};
#endif // USE_IMGUI
