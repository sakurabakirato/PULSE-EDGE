#include "GameScene.h"
#include "KamataEngine.h"
#include "TitleScene.h"
#include "GameClear.h"
#include "GameOver.h"
#include "IScene.h"
#include <memory>
#include <Windows.h>

using namespace KamataEngine;

// エンジンの初期化後に、最初のシーンを作る
std::unique_ptr<IScene> currentScene;

enum class Scene 
{
	kUnknown = 0,
	kTitle,
	kGame,
	kClear,
	kOver,
};

// 現在シーン（型）
Scene scene = Scene::kUnknown;

void ChangeScene()
{
    switch (scene)
    {
    case Scene::kTitle:
    {
        auto* title = static_cast<TitleScene*>(currentScene.get());

        if (title->IsFinished())
        {
            currentScene.reset(); // 古いシーンを破棄

            currentScene = std::make_unique<GameScene>();
            currentScene->Initialize();

            scene = Scene::kGame;
        }
        break;
    }

    case Scene::kGame:
    {
        auto* game = static_cast<GameScene*>(currentScene.get());

        if (game->IsReturnToTitleRequested())
        {
            currentScene.reset();

            currentScene = std::make_unique<TitleScene>();
            currentScene->Initialize();

            scene = Scene::kTitle;
        } else if (game->IsFinished())
        {
            currentScene.reset();

            currentScene = std::make_unique<GameClear>();
            currentScene->Initialize();

            scene = Scene::kClear;
        }
        break;
    }

    case Scene::kClear:
    {
        auto* clear = static_cast<GameClear*>(currentScene.get());

        if (clear->IsFinished())
        {
            currentScene.reset();

            currentScene = std::make_unique<TitleScene>();
            currentScene->Initialize();

            scene = Scene::kTitle;
        }
        break;
    }

    default:
        break;
    }
}

void UpdataScene() 
{
	currentScene->Update();
}

void DrawScene() 
{
	currentScene->Draw();
}

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) 
{

	KamataEngine::Initialize();

	DirectXCommon* dxCommon = DirectXCommon::GetInstance();


	scene = Scene::kTitle;
	currentScene = std::make_unique<TitleScene>();
	currentScene->Initialize();


	// メインループ
	while (true) 
	{

		// エンジンの更新
		if (KamataEngine::Update()) 
		{
			break;
		}

		// シーン切り替え
		ChangeScene();

		// 現在シーン更新
		UpdataScene();

		// 描画更新
		dxCommon->PreDraw();

		// ゲームシーンの描画
		DrawScene();

		// 描画終了
		dxCommon->PostDraw();
	}

    // エンジンが終了する前にシーンを破棄する
    currentScene.reset();

	KamataEngine::Finalize();

	return 0;
}
