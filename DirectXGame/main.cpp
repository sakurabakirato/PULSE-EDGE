#include "KamataEngine.h"
#include "SceneManager.h"
#include <Windows.h>

// Windowsアプリの開始地点。シーン固有の分岐は各状態クラスへ委譲する。
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
    KamataEngine::Initialize();
    KamataEngine::DirectXCommon* dxCommon = KamataEngine::DirectXCommon::GetInstance();

    // このスコープを抜けるとシーンを破棄する。エンジン終了より先に解放する。
    {
        SceneManager sceneManager;
        sceneManager.Initialize();

        // エンジンの終了要求が来るまでゲームを更新する。
        while (true)
        {
            if (KamataEngine::Update())
            {
                break;
            }

            sceneManager.Update();
            dxCommon->PreDraw();
            sceneManager.Draw();
            dxCommon->PostDraw();
        }
    }

    KamataEngine::Finalize();
    return 0;
}
