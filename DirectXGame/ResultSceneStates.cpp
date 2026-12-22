#include "ResultSceneStates.h"
#include "ResultSceneBase.h"
#include <memory>

// 入場フェードを一度だけ開始する。
void ResultFadeInState::Enter(ResultSceneBase& scene)
{
    scene.StartFadeIn();
}

// フェード完了後に入力待ちへ移る。
void ResultFadeInState::Update(ResultSceneBase& scene)
{
    scene.UpdateFade();
    if (scene.IsFadeFinished())
    {
        scene.RequestState(std::make_unique<ResultMainState>());
    }
}

// SPACE入力を受け付けたら退出状態を予約する。
void ResultMainState::Update(ResultSceneBase& scene)
{
    if (scene.IsReturnPressed())
    {
        scene.RequestState(std::make_unique<ResultFadeOutState>());
    }
}

// BGM停止と退出フェードの開始を一度だけ行う。
void ResultFadeOutState::Enter(ResultSceneBase& scene)
{
    scene.StartFadeOut();
}

// 画面が完全に覆われたらシーンを終了させる。
void ResultFadeOutState::Update(ResultSceneBase& scene)
{
    scene.UpdateFade();
    if (scene.IsFadeFinished())
    {
        scene.MarkFinished();
    }
}
