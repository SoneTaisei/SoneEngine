#include "Platform/WindowsApplication.h"
#include "Renderer/DirectXCommon/D3DResourceLeakChecker.h"
#define _CRTDBG_MAP_ALLOC
#include <crtdbg.h>
#include <memory> // std::unique_ptr を使うために追加

#include "Scene/SceneManager.h"
#include "Scene/SceneFactory.h"
#include "Core/Utility/Utilityfunctions.h"
#include <chrono>
#include <format>
#ifdef USE_IMGUI
#include "Editor/EditorManager.h"
#endif


// windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
	// メモリリークチェック
#ifdef DEBUG_
	_CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
#endif // DEBUG_

    D3DResourceLeakChecker leakChecker;
    {
        // WindowsApplicationクラスのインスタンスを生成
        auto app = std::make_unique<WindowsApplication>();

        // 初期化
        app->Initialize();

        // 起動シーンの決定
        SceneType startScene = SceneType::kTitle;
#ifdef USE_IMGUI
        // エディターの場合はJSON設定から前回のシーンを復元
        EditorManager* editor = app->GetEditorManager();
        if (editor) {
            editor->LoadSceneConfig();
            startScene = editor->GetCurrentSceneType();
        }
#endif
        auto tScene0 = std::chrono::steady_clock::now();
        app->GetSceneManager()->ChangeScene(SceneFactory::CreateScene(startScene));
#ifndef USE_IMGUI
        app->GetSceneManager()->StartFadeIn();
#endif
        double sceneMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - tScene0).count();
        Log(std::format("[StartupTimer] ChangeScene(startScene): {:.1f} ms\n", sceneMs));

        // メインループの実行
        app->Run();

        app->Finalize();
    }
	return 0;
}
