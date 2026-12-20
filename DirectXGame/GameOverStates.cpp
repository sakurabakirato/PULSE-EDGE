#include "GameOverStates.h"
#include "GameOver.h"
#include <memory>

// 入場フェードを一度だけ開始する。
void GameOverFadeInState::Enter(GameOver& scene)
{
    scene.StartFadeIn();
}

// フェード完了後に入力待ちへ移る。
void GameOverFadeInState::Update(GameOver& scene)
{
    scene.UpdateFade();
    if (scene.IsFadeFinished())
    {
        scene.RequestState(std::make_unique<GameOverMainState>());
    }
}

// SPACE入力を受け付けたら退出状態を予約する。
void GameOverMainState::Update(GameOver& scene)
{
    if (scene.IsReturnPressed())
    {
        scene.RequestState(std::make_unique<GameOverFadeOutState>());
    }
}

// BGM停止と退出フェードの開始を一度だけ行う。
void GameOverFadeOutState::Enter(GameOver& scene)
{
    scene.StartFadeOut();
}

// 画面が完全に覆われたらシーンを終了させる。
void GameOverFadeOutState::Update(GameOver& scene)
{
    scene.UpdateFade();
    if (scene.IsFadeFinished())
    {
        scene.MarkFinished();
    }
}
