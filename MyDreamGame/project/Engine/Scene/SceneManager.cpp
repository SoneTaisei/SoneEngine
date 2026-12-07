#include "SceneManager.h"
#include <algorithm>
#include <cassert>
#include "Core/TimeManager.h"
#include "Graphics/TextureManager.h"
#include "Resource/Sprite/Sprite.h"
#include "Resource/Sprite/SpriteCommon.h"
#include "Resource/Model/ModelCommon.h"
#include "Effect/ParticleCommon.h"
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

    // 2. フェード演出の更新（フェードアウト完了時にシーン遷移を行う）
    UpdateFade();

    // 3. 更新が終わった後、シーン遷移を処理する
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

    // 最前面にフェードオーバーレイを描画
    if (fadeAlpha_ > 0.0f && spriteCommon_) {
        EnsureFadeSprite();
        if (fadeSprite_) {
            spriteCommon_->PreDraw();
            fadeSprite_->SetPosition({ 0.0f, 0.0f });
            fadeSprite_->SetSize({ spriteCommon_->GetBaseWidth(), spriteCommon_->GetBaseHeight() });
            fadeSprite_->SetColor({ 0.0f, 0.0f, 0.0f, fadeAlpha_ });
            fadeSprite_->Draw();
        }
    }
}

void SceneManager::ChangeScene(std::unique_ptr<IScene> nextScene) {
    assert(nextScene); // 渡されたシーンがnullptrでないことを確認

    // 即時遷移が呼ばれた場合は進行中のフェードをリセットする
    fadeNextScene_.reset();
    fadeState_ = FadeState::None;
    fadeTimer_ = 0.0f;
    fadeAlpha_ = 0.0f;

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

void SceneManager::ChangeSceneWithFade(std::unique_ptr<IScene> nextScene, float duration) {
    assert(nextScene);

    // すでにフェードアウト中（遷移予約済み）の場合は二重遷移を防止
    if (fadeState_ == FadeState::FadeOut || fadeNextScene_) {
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
    fadeDuration_ = duration;
    fadeTimer_ = 0.0f;
    fadeAlpha_ = 0.0f;
    fadeState_ = FadeState::FadeOut;
}

void SceneManager::StartFadeIn(float duration) {
    if (duration <= 0.0f) {
        fadeState_ = FadeState::None;
        fadeTimer_ = 0.0f;
        fadeAlpha_ = 0.0f;
        return;
    }

    fadeNextScene_.reset();
    fadeDuration_ = duration;
    fadeTimer_ = 0.0f;
    fadeAlpha_ = 1.0f;
    fadeState_ = FadeState::FadeIn;
}

void SceneManager::UpdateFade() {
    if (fadeState_ == FadeState::None) {
        return;
    }

    float dt = TimeManager::GetInstance().GetDeltaTime();
    fadeTimer_ += dt;
    float t = (fadeDuration_ > 0.0f) ? std::clamp(fadeTimer_ / fadeDuration_, 0.0f, 1.0f) : 1.0f;

    if (fadeState_ == FadeState::FadeOut) {
        fadeAlpha_ = t;
        if (t >= 1.0f) {
            // 画面が完全に暗転したタイミングでシーンを切り替え、フェードインへ移行
            if (fadeNextScene_) {
                nextScene_ = std::move(fadeNextScene_);
                ProcessSceneTransition();
            }
            fadeState_ = FadeState::FadeIn;
            fadeTimer_ = 0.0f;
            fadeAlpha_ = 1.0f;
        }
    } else if (fadeState_ == FadeState::FadeIn) {
        fadeAlpha_ = 1.0f - t;
        if (t >= 1.0f) {
            fadeState_ = FadeState::None;
            fadeTimer_ = 0.0f;
            fadeAlpha_ = 0.0f;
        }
    }
}

void SceneManager::EnsureFadeSprite() {
    if (fadeSprite_ || !spriteCommon_) {
        return;
    }
    uint32_t whiteTexHandle = TextureManager::GetInstance()->Load("resources/Sprite/Original/UI/white.png");
    fadeSprite_ = std::make_unique<Sprite>();
    fadeSprite_->Initialize(spriteCommon_, whiteTexHandle);
    fadeSprite_->SetPosition({ 0.0f, 0.0f });
    fadeSprite_->SetSize({ spriteCommon_->GetBaseWidth(), spriteCommon_->GetBaseHeight() });
    fadeSprite_->SetColor({ 0.0f, 0.0f, 0.0f, fadeAlpha_ });
}

void SceneManager::PushScene(std::unique_ptr<IScene> nextScene) {
    assert(nextScene);
    fadeNextScene_.reset();
    fadeState_ = FadeState::None;
    fadeTimer_ = 0.0f;
    fadeAlpha_ = 0.0f;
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
    fadeState_ = FadeState::None;
    fadeTimer_ = 0.0f;
    fadeAlpha_ = 0.0f;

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
