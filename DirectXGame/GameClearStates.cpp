#include "GameClearStates.h"
#include "GameClear.h"
#include <memory>

// 入場フェードを一度だけ開始する。
void GameClearFadeInState::Enter(GameClear& scene)
{
    scene.StartFadeIn();
}

// フェード完了後に入力待ちへ移る。
void GameClearFadeInState::Update(GameClear& scene)
{
    scene.UpdateFade();
    if (scene.IsFadeFinished())
    {
        scene.RequestState(std::make_unique<GameClearMainState>());
    }
}

// SPACE入力を受け付けたら退出状態を予約する。
void GameClearMainState::Update(GameClear& scene)
{
    if (scene.IsReturnPressed())
    {
        scene.RequestState(std::make_unique<GameClearFadeOutState>());
    }
}

// BGM停止と退出フェードの開始を一度だけ行う。
void GameClearFadeOutState::Enter(GameClear& scene)
{
    scene.StartFadeOut();
}

// 画面が完全に覆われたらシーンを終了させる。
void GameClearFadeOutState::Update(GameClear& scene)
{
    scene.UpdateFade();
    if (scene.IsFadeFinished())
    {
        scene.MarkFinished();
    }
}
