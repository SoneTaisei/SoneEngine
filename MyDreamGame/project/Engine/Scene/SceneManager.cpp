#include "SceneManager.h"
#include <algorithm>
#include <cassert>
#include "Core/TimeManager.h"
#include "Graphics/TextureManager.h"
#include "Resource/Sprite/Sprite.h"
#include "Resource/Sprite/SpriteCommon.h"
#include "Resource/Model/ModelCommon.h"
#include "Effect/ParticleCommon.h"
#include "Effect/Fade/FadeController.h"
#include "Editor/Model3DEditor/Model3DEditorContext.h"

namespace {
    // シーンごとの3Dモデル配置JSON(エディターで作成したレベルデータ)を読み込む。
    // エディター(USE_IMGUI)の有無に関わらず動作させるため、EditorManager ではなく
    // 配置データ本体である Model3DEditorContext を直接呼ぶ。
    void LoadPlacedModelsForScene(IScene* scene) {
        if (!scene) return;
        Model3DEditorContext::GetInstance()->LoadLevelData(scene->GetLevelDataJsonPath());
    }
}

SceneManager::SceneManager() {}

SceneManager::~SceneManager() {}

void SceneManager::Initialize() {
    // シーンの生成はアプリ層で行う（StatePattern + 層分離）
    // ここではコマンドリストを保存するのみとする
    
}

void SceneManager::Update() {
    // 1. まず現在のシーンの更新を行う
    if (currentScene_) {
        currentScene_->Update(this);
    }

    // 2. 更新が終わった後、シーン遷移を処理する
    ProcessSceneTransition();
}

void SceneManager::ProcessSceneTransition() {
    // 「次のシーン」の予約があるかチェック
    if (nextScene_) {
        // 現在のシーンの終了処理を呼ぶ
        if (currentScene_) {
            currentScene_->OnExit(this);
        }

        // 現在のシーンを削除する前に、Commonに登録されている描画オブジェクトの参照をクリアする
        if (spriteCommon_) spriteCommon_->ClearAll();
        if (modelCommon_) modelCommon_->ClearAll();
        if (particleCommon_) particleCommon_->ClearAll();

        // 現在のシーンを、予約していた新しいシーンに入れ替え
        currentScene_ = std::move(nextScene_);

        // 各種Commonのセット
        if (spriteCommon_)
            currentScene_->SetSpriteCommon(spriteCommon_);
        if (modelCommon_)
            currentScene_->SetModelCommon(modelCommon_);
        if (particleCommon_)
            currentScene_->SetParticleCommon(particleCommon_);
        if (gameCamera_)
            currentScene_->SetGameCamera(gameCamera_);

        // 新しいシーンの初期化
        currentScene_->Initialize();
        
        // 新しいシーンの開始処理を呼ぶ
        currentScene_->OnEnter(this);

        LoadPlacedModelsForScene(currentScene_.get());
        
        // 初回フレームの描画前に1度Updateを呼び出し、定数バッファやワールド行列をGPUへ完全に同期させる
        currentScene_->Update(this);
    }
}

void SceneManager::Draw(const Matrix4x4 &viewProjectionMatrix) {
    if(currentScene_) {
        currentScene_->Draw(viewProjectionMatrix);
    }
}

void SceneManager::Draw2D() {
    if (currentScene_) {
        currentScene_->Draw2D();
    }
}

void SceneManager::ChangeScene(std::unique_ptr<IScene> nextScene) {
    assert(nextScene); // 渡されたシーンがnullptrでないことを確認

    // 即時遷移が呼ばれた場合は進行中のフェードをリセットする
    fadeNextScene_.reset();
    FadeController::GetInstance()->Stop();

    // currentScene_ が未設定の場合、即時適用して初期化する（アプリ層がシーン生成するため）
    if (!currentScene_) {
        currentScene_ = std::move(nextScene);

        if (spriteCommon_)
            currentScene_->SetSpriteCommon(spriteCommon_);
        if (modelCommon_)
            currentScene_->SetModelCommon(modelCommon_);
        if (particleCommon_)
            currentScene_->SetParticleCommon(particleCommon_);
        if (gameCamera_)
            currentScene_->SetGameCamera(gameCamera_);

        currentScene_->Initialize();
        currentScene_->OnEnter(this);

        LoadPlacedModelsForScene(currentScene_.get());
        
        // 初回フレームの描画前に1度Updateを呼び出し、定数バッファやワールド行列をGPUへ完全に同期させる
        currentScene_->Update(this);
    } else {
        // 次のフレームで切り替える（安全な遷移）
        nextScene_ = std::move(nextScene);
    }
}

void SceneManager::ChangeSceneWithFade(std::unique_ptr<IScene> nextScene) {
    assert(nextScene);

    auto* fadeCtrl = FadeController::GetInstance();
    // すでにフェードアウト中（遷移予約済み）の場合は二重遷移を防止
    if (fadeCtrl->IsFadingOut() || fadeNextScene_) {
        return;
    }

    auto* presetMgr = FadePresetManager::GetInstance();
    if (!currentScene_) {
        ChangeScene(std::move(nextScene));
        fadeCtrl->StartFadeInByTag("Scene", presetMgr->GetScenePickMode());
        return;
    }

    fadeNextScene_ = std::move(nextScene);
    fadeCtrl->PlayByTag("Scene", presetMgr->GetScenePickMode(), [this]() { CommitFadeSceneTransition(); });
}

void SceneManager::ChangeSceneWithFade(std::unique_ptr<IScene> nextScene, float duration) {
    assert(nextScene);

    auto* fadeCtrl = FadeController::GetInstance();
    // すでにフェードアウト中（遷移予約済み）の場合は二重遷移を防止
    if (fadeCtrl->IsFadingOut() || fadeNextScene_) {
        return;
    }

    // 最初のシーンが未設定、またはフェード時間が0以下の場合は即時遷移してフェードイン
    if (!currentScene_ || duration <= 0.0f) {
        ChangeScene(std::move(nextScene));
        if (duration > 0.0f) {
            StartFadeIn(duration);
        }
        return;
    }

    fadeNextScene_ = std::move(nextScene);
    FadePreset preset;
    if (const FadePreset* scenePreset = FadePresetManager::GetInstance()->PickByTag("Scene", FadePresetManager::GetInstance()->GetScenePickMode())) {
        preset = *scenePreset;
    }
    preset.fadeOutDuration = duration;
    preset.fadeInDuration = duration;
    fadeCtrl->PlayPreset(preset, [this]() { CommitFadeSceneTransition(); });
}

void SceneManager::ChangeSceneWithFade(std::unique_ptr<IScene> nextScene, const std::string& presetName) {
    assert(nextScene);

    auto* fadeCtrl = FadeController::GetInstance();
    if (fadeCtrl->IsFadingOut() || fadeNextScene_) {
        return;
    }

    if (!currentScene_) {
        ChangeScene(std::move(nextScene));
        fadeCtrl->StartFadeIn(presetName);
        return;
    }

    fadeNextScene_ = std::move(nextScene);
    fadeCtrl->Play(presetName, [this]() { CommitFadeSceneTransition(); });
}

void SceneManager::StartFadeIn() {
    fadeNextScene_.reset();
    FadeController::GetInstance()->StartFadeInByTag("Scene", FadePresetManager::GetInstance()->GetScenePickMode());
}

void SceneManager::StartFadeIn(float duration) {
    fadeNextScene_.reset();
    FadeController::GetInstance()->StartFadeInWithDuration(duration);
}

bool SceneManager::IsFading() const {
    return FadeController::GetInstance()->IsFading();
}

bool SceneManager::IsFadingOut() const {
    return FadeController::GetInstance()->IsFadingOut();
}

void SceneManager::CommitFadeSceneTransition() {
    if (fadeNextScene_) {
        nextScene_ = std::move(fadeNextScene_);
        ProcessSceneTransition();
    }
}

void SceneManager::PushScene(std::unique_ptr<IScene> nextScene) {
    assert(nextScene);
    fadeNextScene_.reset();
    FadeController::GetInstance()->Stop();
    if (currentScene_) {
        currentScene_->OnExit(this);
        sceneStack_.push_back(std::move(currentScene_));
    }

    if (spriteCommon_) spriteCommon_->ClearAll();
    if (modelCommon_) modelCommon_->ClearAll();
    if (particleCommon_) particleCommon_->ClearAll();

    currentScene_ = std::move(nextScene);
    if (spriteCommon_) currentScene_->SetSpriteCommon(spriteCommon_);
    if (modelCommon_) currentScene_->SetModelCommon(modelCommon_);
    if (particleCommon_) currentScene_->SetParticleCommon(particleCommon_);
    if (gameCamera_) currentScene_->SetGameCamera(gameCamera_);

    currentScene_->Initialize();
    currentScene_->OnEnter(this);

    LoadPlacedModelsForScene(currentScene_.get());

    currentScene_->Update(this);
}

void SceneManager::PopScene() {
    if (sceneStack_.empty()) return;
    fadeNextScene_.reset();
    FadeController::GetInstance()->Stop();

    if (currentScene_) {
        currentScene_->OnExit(this);
    }

    if (spriteCommon_) spriteCommon_->ClearAll();
    if (modelCommon_) modelCommon_->ClearAll();
    if (particleCommon_) particleCommon_->ClearAll();

    currentScene_ = std::move(sceneStack_.back());
    sceneStack_.pop_back();

    if (currentScene_) {
        currentScene_->OnEnter(this);
        LoadPlacedModelsForScene(currentScene_.get());
        currentScene_->Update(this);
    }
}
