#include "Platform/WindowsApplication.h"
#include "Renderer/ConstantBufferPool.h"
#include "Editor/Replay/ReplayManager.h"

// ★ ヘッダーから追い出したインクルードを、CPP側の一番上で読み込みます
#include "Editor/Model3DEditor/Model3DEditorContext.h"
#include "Editor/LightEditor/LightEditor.h"
#include "../../Project/Game2D/Player/Player2D.h"
#ifdef USE_IMGUI
#include "Editor/EditorManager.h"
#include "Editor/Animation/AnimationPreviewScene.h"
#include "Editor/GPUParticle/GPUParticlePreviewScene.h"
#endif
#include "Effect/ParticleCommon.h"
#include "Effect/Fade/FadeController.h"
#include "Effect/Fade/FadePreset.h"
#include "Graphics/Camera/DebugCamera.h"
#include "Graphics/Camera/GameCamera.h"
#ifdef USE_IMGUI
#include "Graphics/Camera/MapEditorCamera.h"
#endif
#include "Renderer/DirectXCommon/DirectXCommon.h"
#include "Renderer/Renderer.h"
#include "Renderer/LineRenderer.h"
#include "Collision/CollisionManager.h"
#include "../../Project/Scenes/GameScene.h"
#include "GameObject/WorldGif.h"
#include "Resource/Model/ModelCommon.h"
#include "Resource/Sprite/SpriteCommon.h"
#include "Scene/SceneManager.h"
#include "Scene/SceneFactory.h"
#include "Graphics/CameraManager.h"
#include "Window.h"
#include "Core/TimeManager.h"
// (※もし足りないヘッダーがあって赤線が出たら、ここに追加してください)
#include "GameObject/Object3D.h"
#include "Resource/Primitive/PrimitiveManager.h"
#include "GameObject/PrimitiveObject.h"

#include "Core/Utility/Utilityfunctions.h"
#include "Core/Utility/ShaderCompiler.h"
#include "Graphics/TextureManager.h"
#include "Input/GamepadInput.h"
#include "Input/KeyboardInput.h"
#include "Renderer/SrvManager.h"
#include "Resource/Audio/AudioManager.h"
#include "Resource/Model/ModelManager.h"
#include "Graphics/ViewProjection.h"
#include <fstream>
#include <filesystem>
#include <chrono>
#include <format>

#pragma comment(lib, "winmm.lib")

WindowsApplication *WindowsApplication::s_Instance = nullptr;

WindowsApplication::WindowsApplication() = default;
WindowsApplication::~WindowsApplication() = default;

void WindowsApplication::Initialize() {
    s_Instance = this;
    auto appInitStart = std::chrono::steady_clock::now();
    auto stepStart = appInitStart;
    auto markStep = [&](const char* label) {
        auto now = std::chrono::steady_clock::now();
        double ms = std::chrono::duration<double, std::milli>(now - stepStart).count();
        Log(std::format("[StartupTimer] WindowsApp::{}: {:.1f} ms\n", label, ms));
        stepStart = now;
    };

    // COMの初期化
    CoInitializeEx(0, COINIT_MULTITHREADED);

    // 窓の作成を任せる
    window_ = std::make_unique<Window>();
    window_->Create(L"MyDreamGameEngine", kWindowWidth_, kWindowHeight_);

    LoadWindowConfig();
    markStep("WindowCreate+Config");

    /*********************************************************
     *DirectX初期化処理
     *********************************************************/
    // DirectXCommonクラスのインスタンスを作成し、初期化
    dxCommon_ = std::make_unique<DirectXCommon>();
    dxCommon_->Initialize(window_->GetHwnd(), kWindowWidth_, kWindowHeight_);
    markStep("DirectXCommon::Initialize");

    // Rendererの初期化
    Renderer::GetInstance()->Initialize(dxCommon_.get());

    // dxCommon_から必要なポインタを取得
    ID3D12Device *device = dxCommon_->GetDevice();
    ID3D12GraphicsCommandList *commandList = dxCommon_->GetCommandList();

    // キーボードとコントローラーの初期化
    // HINSTANCE は GetModuleHandle(nullptr) で取得できる！
    HINSTANCE hInstance = GetModuleHandle(nullptr);
    HWND hwnd = window_->GetHwnd();

    // 2. 取得した hInstance と hwnd を渡す
    KeyboardInput::GetInstance()->Initialize(hInstance, hwnd);
    GamepadInput::GetInstance()->Initialize(hInstance, hwnd);
    markStep("Input::Initialize");

    // SceneManager の生成
    sceneManager_ = std::make_unique<SceneManager>();

    SrvManager::GetInstance()->Initialize(device);

    // SrvManagerの準備が完了したので、RenderTextureを作る！
    dxCommon_->InitializeRenderTexture();
    markStep("SrvManager+RenderTexture");

    // ModelCommonの生成と初期化
    modelCommon_ = std::make_unique<ModelCommon>();
    modelCommon_->Initialize(device);

    ModelManager::GetInstance()->Initialize(modelCommon_.get());

    // SceneManagerに渡す
    sceneManager_->SetModelCommon(modelCommon_.get());
    TextureManager::GetInstance()->Initialize(device);
    PrimitiveManager::GetInstance()->Initialize(device);
    markStep("Model/Tex/PrimCommon");

    // デフォルトの環境マップ（スカイボックス用テクスチャ）をロードして設定
    uint32_t defaultSkyboxHandle = TextureManager::GetInstance()->Load("resources/Sprite/Original/skybox/BackGround.dds");
    Object3D::SetEnvironmentMapHandle(TextureManager::GetInstance()->GetGpuHandle(defaultSkyboxHandle));

    // 1x1ピクセルのデフォルト白テクスチャをロードして PrimitiveObject に設定
    uint32_t defaultWhiteHandle = TextureManager::GetInstance()->Load("white");
    PrimitiveObject::SetDefaultTextureHandle(TextureManager::GetInstance()->GetGpuHandle(defaultWhiteHandle));

    // ディゾルブ用のマスクテクスチャをロードして設定
    uint32_t dissolveMaskHandle = TextureManager::GetInstance()->Load("resources/Sprite/School/noise0.png");
    dxCommon_->SetDissolveMaskTexture(TextureManager::GetInstance()->GetGpuHandle(dissolveMaskHandle));
    markStep("DefaultTextures");

    // SpriteCommon の生成と初期化
    spriteCommon_ = std::make_unique<SpriteCommon>();
    spriteCommon_->Initialize(dxCommon_.get(), kWindowWidth_, kWindowHeight_);

    // SpriteCommon を SceneManager に渡す
    sceneManager_->SetSpriteCommon(spriteCommon_.get());

    // SceneManager初期化
    sceneManager_->Initialize();
    markStep("SpriteCommon");

    // フェードプリセット・フェードコントローラー初期化
    FadePresetManager::GetInstance()->Initialize();
    FadeController::GetInstance()->Initialize(dxCommon_.get());
    markStep("FadeController");

    // ParticleCommon の生成と初期化
    particleCommon_ = std::make_unique<ParticleCommon>();
    particleCommon_->Initialize(device);
    sceneManager_->SetParticleCommon(particleCommon_.get());
    markStep("ParticleCommon");

    // ViewProjectionリソースの作成
    viewProjection_ = std::make_unique<ViewProjection>();
    viewProjection_->Initialize(dxCommon_->GetDevice());

    // LineRenderer初期化 (コライダーやデバッグワイヤー用)
    LineRenderer::GetInstance()->Initialize(device, dxCommon_.get());
    markStep("LineRenderer");

    // 1. 本番カメラ生成
    gameCamera_ = std::make_unique<GameCamera>();
    gameCamera_->Initialize(kWindowWidth_, kWindowHeight_);

    // 2. デバッグカメラ生成
    debugCamera_ = std::make_unique<DebugCamera>();
    debugCamera_->Initialize(kWindowWidth_, kWindowHeight_);

#ifdef USE_IMGUI
    // 3. マップエディタカメラ生成
    mapEditorCamera_ = std::make_unique<MapEditorCamera>();
    mapEditorCamera_->Initialize(kWindowWidth_, kWindowHeight_);
#endif

    // GameCameraをSceneManagerにセット（シーンからカメラモードを切り替え可能にする）
    sceneManager_->SetGameCamera(gameCamera_.get());

#ifdef USE_IMGUI
    // 3. 最初は「停止中（PLAYボタン表示）」としてデバッグカメラを有効にする
    activeCamera_ = debugCamera_.get();
    isDebugCameraActive_ = true;
#else
    // 3. ImGuiを使わない場合は最初から本番カメラ
    activeCamera_ = gameCamera_.get();
    isDebugCameraActive_ = false;
#endif

    // ライティング管理の初期化（Release / Develop問わず共通）
    lightEditor_ = std::make_unique<LightEditor>();
    lightEditor_->Initialize(modelCommon_.get());

#ifdef USE_IMGUI
    editorManager_ = std::make_unique<EditorManager>();
    editorManager_->SetLightEditor(lightEditor_.get());
    // commandQueue を dxCommon から取得して渡す
    editorManager_->Initialize(hwnd, device, dxCommon_->GetCommandQueue());
    editorManager_->LoadSceneConfig();
    editorManager_->LoadLightingConfig(modelCommon_.get());
#else
    // ImGuiを使わないReleaseモード等でも、JSON設定を反映する
    modelCommon_->LoadLightingConfig();
    // ポストエフェクトアウトラインを有効化、メッシュワイヤーアウトラインは無効化
    dxCommon_->SetDepthBasedOutlineEnabled(true);
    dxCommon_->SetOutlineEnabled(false);
    // エディター非搭載ビルドでは配置モデルの実体をここで初期化する
    // (エディター搭載時は EditorManager -> Model3DEditor 経由で初期化される)
    Model3DEditorContext::GetInstance()->Initialize(device);
#endif
    markStep("Cameras+Editor/Level");

    // 音声の初期化
    AudioManager::Initialize();
#ifdef USE_IMGUI
    // エディター起動時は最初は停止状態（PLAYボタン未押下）のためBGM再生を無効化
    AudioManager::SetBGMPlaybackAllowed(false);
#else
    // リリース版等は最初からBGM再生を許可
    AudioManager::SetBGMPlaybackAllowed(true);
#endif
    markStep("AudioManager::Initialize");

    // システムタイマーの分解能を上げる
    timeBeginPeriod(1);

    // TimeManager を初期化
    TimeManager::GetInstance().Initialize();

    double totalMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - appInitStart).count();
    Log(std::format("[StartupTimer] WindowsApp::Initialize TOTAL: {:.1f} ms\n", totalMs));
}

void WindowsApplication::Run() {
    // 窓が「閉じていいよ」と言うまでループする
    while (window_->ProcessMessage()) {
        // 1. 全ての状態を計算・更新する
        Update();

        // 2. 更新された状態をもとに画面を描画する
        Draw();
    }
}

void WindowsApplication::Update() {
    // デルタタイムを計算
    TimeManager::GetInstance().Update();

    frameCount_++;
    if (frameCount_ == 2) {
        if (pendingMaximized_) {
            window_->SetMaximized(true);
        }
        if (pendingFullscreen_) {
            window_->SetFullscreen(true);
        }
    }

    // 入力の更新
    KeyboardInput::GetInstance()->Update();
    GamepadInput::GetInstance()->Update();

    // フルスクリーン切り替え
    if (KeyboardInput::GetInstance()->IsKeyPressed(DIK_F11)) {
        window_->ToggleFullscreen();
        SaveWindowConfig();
    }

#ifdef USE_IMGUI
    // エディタ表示/非表示の切り替え
    if (KeyboardInput::GetInstance()->IsKeyPressed(DIK_F1)) {
        showImGui_ = !showImGui_;
    }

    // マップエディター / ゲーム画面の切り替え
    if (KeyboardInput::GetInstance()->IsKeyPressed(DIK_F2)) {
        if (!showImGui_) {
            showImGui_ = true;
        }
        if (editorManager_) {
            editorManager_->ToggleMapEditor();
        }
    }

    // Shift + ESC で終了（開発用ショートカット。ESC単体はゲーム内のポーズ・キャンセル用に使用）
    if (KeyboardInput::GetInstance()->IsKeyPressed(DIK_ESCAPE)) {
        bool isShiftDown = KeyboardInput::GetInstance()->IsKeyDown(DIK_LSHIFT) || 
                           KeyboardInput::GetInstance()->IsKeyDown(DIK_RSHIFT);
        if (isShiftDown) {
            SendMessage(window_->GetHwnd(), WM_CLOSE, 0, 0);
        }
    }
#endif

#ifdef USE_IMGUI
    if (showImGui_) {
        // 1. フレームの開始
        editorManager_->BeginFrame();

        // 2. UIの更新（巨大なコードがこの1行に！）
        // ※ activeCamera_ の書き換えができるようにアドレス(&)を渡します
        editorManager_->UpdateUI(
            modelCommon_.get(),
            gameCamera_.get(),
            debugCamera_.get(),
            &activeCamera_,
            isDebugCameraActive_,
            dxCommon_->GetPostProcessSrvHandleGPU(),
            sceneManager_.get());

        // 3. カメラの切り替えと入力受付（シーン更新前にアクティブカメラを決定）
        bool allowCameraInput = false;
        if (editorManager_->GetActiveMainTab() == "マップチップ画面") {
            // マップエディタ表示時は再生中であっても常に2D専用のMapEditorCameraを使用（回転を完全に排除）
            activeCamera_ = mapEditorCamera_.get();
            isDebugCameraActive_ = false;
            CameraManager::GetInstance()->ClearCullingCameraInfo();

            allowCameraInput = editorManager_->IsMapEditorHovered() && !editorManager_->IsRoomDragging();
        } else if (editorManager_->UseDebugCamera()) {
            activeCamera_ = debugCamera_.get();
            isDebugCameraActive_ = true;
            
            if (EditorManager::IsPlaying() || ReplayManager::GetInstance()->IsPlaying()) {
                CameraManager::GetInstance()->SetCullingCameraInfo(gameCamera_->GetViewMatrix(), gameCamera_->GetProjectionMatrix());
            } else {
                CameraManager::GetInstance()->ClearCullingCameraInfo();
            }
            
            allowCameraInput = editorManager_->IsGameViewHovered() || 
                               editorManager_->IsReplayEditorHovered() || 
                               editorManager_->IsAnimationEditorHovered() || 
                               editorManager_->IsLightEditorHovered() || 
                               editorManager_->IsModel3DEditorHovered() || 
                               editorManager_->IsGPUParticleEditorHovered() || 
                               !ImGui::GetIO().WantCaptureMouse;
        } else {
            isDebugCameraActive_ = false;
            CameraManager::GetInstance()->ClearCullingCameraInfo();
            activeCamera_ = gameCamera_.get();
        }

        // 基底ポインタ activeCamera_ によるポリモーフィックな更新呼び出し
        if (activeCamera_) {
            activeCamera_->Update(allowCameraInput);
        }

        // --- エディターの状態に応じて更新処理を切り替え ---
        static bool wasActive = false;
        bool isCurrentlyActive = editorManager_->IsPlaying() || ReplayManager::GetInstance()->IsPlaying();
        bool isTakeoverPausing = editorManager_->IsTakeoverCountdown();
        bool isEditorPaused = EditorManager::IsPlaying() && EditorManager::IsPaused();

        if (isCurrentlyActive && !isTakeoverPausing && !isEditorPaused) {
            if (!wasActive) {
                // アクティブになった瞬間：現在の未保存のマップ状態を一時保存する
                if (sceneManager_->GetCurrentScene()) {
                    auto* map = sceneManager_->GetCurrentScene()->GetMapChip();
                    if (map) {
                        map->SaveToFile("resources/json/local/temp_play_map.txt");
                    }
                }
                // GIFの現在の配置状態も自動保存してプレイ開始
                StageGifManager::GetInstance()->SaveForStage(StageGifManager::GetInstance()->GetCurrentStageName());
                Model3DEditorContext::GetInstance()->SaveToFile();
            }

            // 【再生中 / リプレイ中】シーンを更新する（遷移処理も含む）
            sceneManager_->Update();
            wasActive = true;
        } else if (isTakeoverPausing || isEditorPaused) {
            // カウントダウン中または一時停止中はシーンを更新しないが、wasActiveは維持する
            wasActive = true; 
            if (sceneManager_->GetCurrentScene()) {
                sceneManager_->GetCurrentScene()->UpdateEditor();
            }
        } else {
            if (wasActive) {
                // アクティブから停止状態に切り替わった瞬間：シーンを再生成して初期化リセット！
                
                // プレイ開始前の未保存の変更（temp_play_map）を読み込むため、パスを一時的に差し替える
                std::string originalPath = GameScene::GetTargetMapFilePath();
                std::string currentGifStage = StageGifManager::GetInstance()->GetCurrentStageName();

                GameScene::SetTargetMapFilePath("resources/json/local/temp_play_map.txt");
                
                sceneManager_->ChangeScene(SceneFactory::CreateScene(editorManager_->GetCurrentSceneType()));
                
                // シーン遷移を即時処理してマップをロードさせる
                sceneManager_->ProcessSceneTransition();
                
                // パスを元に戻す（次回の正常なロードやSaveなどのため）
                GameScene::SetTargetMapFilePath(originalPath);

                // GIFステージを一時マップではなく本来のステージとして復帰
                StageGifManager::GetInstance()->LoadForStage(currentGifStage);
                Model3DEditorContext::GetInstance()->LoadForStage(currentGifStage);
                
                // 新しいシーンが再生成されるため、古いオブジェクトの参照（選択状態）を安全にクリアする
                editorManager_->ClearSelection();
                
                wasActive = false;
            } else {
                // 【停止中】トランスフォーム等の行列再計算のみ実行
                if (sceneManager_->GetCurrentScene()) {
                    sceneManager_->GetCurrentScene()->UpdateEditor();
                }
                // シーン遷移のみ処理する（エディターからのシーン切替に対応）
                sceneManager_->ProcessSceneTransition();
            }
        }
        
        // プレイヤー移動後のゲームカメラを更新（ViewProjectionへの反映のため）
        gameCamera_->Update();

        // エディター表示中は PLAY または Replay 再生中のみBGM再生を許可
        AudioManager::SetBGMPlaybackAllowed(isCurrentlyActive);
    } else {
        // ImGui 非表示時は通常通りシーンとカメラを更新し、アクティブカメラをゲームカメラに強制する
        sceneManager_->Update();
        gameCamera_->Update();
        activeCamera_ = gameCamera_.get();
        isDebugCameraActive_ = false;
        CameraManager::GetInstance()->ClearCullingCameraInfo();

        // ImGui非表示時はゲームプレイ中とみなしてBGM再生を許可
        AudioManager::SetBGMPlaybackAllowed(true);
    }
#else
    // IMGUI未使用時は通常通り更新
    sceneManager_->Update();
    // シーンごとに読み込んだ3Dモデル配置(レベルデータ)のワールド行列を更新する
    Model3DEditorContext::GetInstance()->Update();
    gameCamera_->Update();
    CameraManager::GetInstance()->ClearCullingCameraInfo();
    AudioManager::SetBGMPlaybackAllowed(true);
#endif

    // ライティングの更新（追従・アニメーションおよびGPU定数バッファ同期）
    // Release / Develop、および ImGui 表示 / 非表示を問わず毎フレーム常に実行！
    if (lightEditor_) {
        const Vector3* playerPos = nullptr;
        if (sceneManager_->GetCurrentScene()) {
            auto* player = sceneManager_->GetCurrentScene()->GetPlayer();
            if (player) {
                playerPos = &player->GetPosition();
            }
        }
        float dt = TimeManager::GetInstance().GetDeltaTime();
        lightEditor_->Update(dt, modelCommon_.get(), playerPos);
    }

    // まずアクティブカメラの最新の姿勢（位置・回転）を行列とCameraManagerに反映
    if (activeCamera_) {
        activeCamera_->UpdateMatrix(); 
        viewProjection_->UpdateMatrix(
            activeCamera_->GetViewMatrix(),
            activeCamera_->GetProjectionMatrix());
    } 

    // 音声の更新処理（再生終了ボイスの破棄など）
    AudioManager::Update();

    // フェード演出の進行更新（エディター停止中のプレビューとプレイ中の両方で動作）
    FadeController::GetInstance()->Update(
        TimeManager::GetInstance().GetUnscaledDeltaTime(),
        TimeManager::GetInstance().GetDeltaTime());
}

void WindowsApplication::Draw() {
    // 1. RenderTextureへの描画準備
    dxCommon_->PreDraw();

    // --- ここから RenderTexture への描画 ---
    ID3D12GraphicsCommandList *commandList = dxCommon_->GetCommandList();
    ID3D12DescriptorHeap *descriptorHeaps[] = {SrvManager::GetInstance()->GetSrvDescriptorHeap()};
    commandList->SetDescriptorHeaps(1, descriptorHeaps);

    modelCommon_->PreDraw();
    sceneManager_->Draw(viewProjection_->GetMatrix());

#ifdef USE_IMGUI
    if (editorManager_) {
        editorManager_->Draw3D();
    }
#else
    // エディター非搭載ビルドでもシーンのレベルデータを描画する (グリッド床は描かない)
    Model3DEditorContext::GetInstance()->Draw(false);
#endif

    // コライダーの3Dデバッグワイヤー描画（深度テストにより手前のブロックで正しく遮蔽される）
    // アニメーションエディターとパーティクルエディターを起動しているときは当たり判定の表示を消す
    bool suppressColliderDraw = false;
#ifdef USE_IMGUI
    if (editorManager_ && editorManager_->IsAnimationOrParticleEditorActive()) {
        suppressColliderDraw = true;
    }
    if (sceneManager_) {
        IScene* curScene = sceneManager_->GetCurrentScene();
        if (dynamic_cast<AnimationPreviewScene*>(curScene) || dynamic_cast<GPUParticlePreviewScene*>(curScene)) {
            suppressColliderDraw = true;
        }
    }
#endif
    if (!suppressColliderDraw) {
        CollisionManager::GetInstance()->Draw3D(commandList, viewProjection_->GetMatrix());
    }

    particleCommon_->SetViewProjection(viewProjection_->GetMatrix());
    particleCommon_->PreDraw();

    // ------------------------------------

    // ★ ポストエフェクトを実行 (3Dシーン・アウトライン・カラー調整など)
    dxCommon_->ExecutePostEffect();

    // ★ ポストエフェクト完了後に、最前面の2Dスプライト・UIを描画！
    // （これにより、深度アウトラインやポストプロセスが文字の上に被って透けて見える現象を完全に防止）
    dxCommon_->PreDraw2D();
    sceneManager_->Draw2D();
    FadeController::GetInstance()->Draw();
    dxCommon_->PostDraw2D();

    // 2. Swapchain（最終画面）への描画準備
    dxCommon_->PreDrawSwapchain();

    // --- ここから Swapchain への描画 ---

#ifdef USE_IMGUI
    if (showImGui_) {
        // メインウィンドウのImGuiを描画
        editorManager_->Draw();
    } else {
        // ImGui非表示時はゲーム画面を直接描画する
        dxCommon_->DrawRenderTexture();
    }
#else
    // ImGuiを使わない場合はRenderTextureを直接画面に描画する
    dxCommon_->DrawRenderTexture();
#endif
    // ------------------------------------

    // コマンドの実行と画面の表示
    dxCommon_->ExecuteCommands();
    dxCommon_->Present();
}

void WindowsApplication::OnResize(int width, int height) {
    if (width <= 0 || height <= 0) return;

    if (dxCommon_) {
        dxCommon_->ResizeSwapchain(width, height);
    }
    if (gameCamera_) {
        gameCamera_->SetResolution(width, height);
    }
    if (debugCamera_) {
        debugCamera_->SetResolution(width, height);
    }
#ifdef USE_IMGUI
    if (mapEditorCamera_) {
        mapEditorCamera_->SetResolution(width, height);
    }
#endif
    if (spriteCommon_) {
        spriteCommon_->SetResolution(width, height);
    }
}

void WindowsApplication::Finalize() {
#ifdef USE_IMGUI
    if (editorManager_) {
        // ウィンドウ閉じ時に現在のシーンをJSONに保存する
        editorManager_->SaveSceneConfig();
        editorManager_->Finalize();
        editorManager_.reset(); // ★ここで確実に破棄
    }
#endif

    // 配置モデル(レベルデータ)の実体を解放する
    Model3DEditorContext::DestroyInstance();

    ModelManager::GetInstance()->Finalize();

    // 2. ゲーム層のマネージャー・共通部の解放
    // 下にいくほど「土台」に近いものを消す順番にする
    FadeController::GetInstance()->Finalize();
    sceneManager_.reset();
    modelCommon_.reset(); // ★追加：Model共通部の実体を消す

    if (spriteCommon_) {
        spriteCommon_->Finalize();
        spriteCommon_.reset();
    }
    particleCommon_.reset();

    viewProjection_.reset();

    // 4. その他システムの解放
    AudioManager::Finalize();
    TextureManager::GetInstance()->Finalize();
    ShaderCompiler::ClearCache();

    // 6. Windows API 関連のクリーンアップ
    // timeBeginPeriod(1) に対応する解除
    timeEndPeriod(1); // ★追加：タイマー精度を元に戻す

    // 定数バッファの置き場（サブアロケータ）を解放する。
    // 使う側（コンポーネント）は上でシーンごと破棄済みなので、デバイスを消す直前に片付ける
    ConstantBufferPool::GetInstance()->Shutdown();

    // 7. 最後にすべての土台である DirectXCommon を消す
    if (dxCommon_) {
        dxCommon_->Finalize();
        // ★重要：ここで reset() すると、この瞬間に Device が消えるため、
        // 上記の 1〜5 がすべて終わっている必要があります。
        dxCommon_.reset();
    }

    // 終了前に現在のウィンドウ状態を保存する
    SaveWindowConfig();

    s_Instance = nullptr;

    // 8. COMの終了処理
    CoUninitialize();
}

void WindowsApplication::LoadWindowConfig() {
    std::ifstream ifs("resources/json/local/window_config.json");
    if (!ifs.is_open()) {
        // フォールバック: 以前のパスにあれば読み込む
        ifs.open("resources/json/shared/window_config.json");
        if (!ifs.is_open()) {
            return;
        }
    }

    std::string content;
    std::string line;
    while (std::getline(ifs, line)) {
        content += line;
    }
    ifs.close();

    bool isFullscreen = false;
    bool isMaximized = false;

    auto getBool = [&](const std::string& key, bool& out) {
        size_t pos = content.find(key);
        if (pos != std::string::npos) {
            size_t colon = content.find(':', pos);
            size_t valStart = content.find_first_not_of(" \t", colon + 1);
            if (content.substr(valStart, 4) == "true") out = true;
            else if (content.substr(valStart, 5) == "false") out = false;
        }
    };

    getBool("\"isFullscreen\"", isFullscreen);
    getBool("\"isMaximized\"", isMaximized);

    pendingFullscreen_ = isFullscreen;
    pendingMaximized_ = isMaximized;
}

void WindowsApplication::SaveWindowConfig() {
    std::filesystem::create_directories("resources/json/local");
    std::ofstream ofs("resources/json/local/window_config.json");
    if (ofs.is_open()) {
        ofs << "{" << std::endl;
        ofs << "  \"isFullscreen\": " << (window_->IsFullscreen() ? "true" : "false") << "," << std::endl;
        ofs << "  \"isMaximized\": " << (window_->IsMaximized() ? "true" : "false") << std::endl;
        ofs << "}" << std::endl;
        ofs.close();
    }
}
