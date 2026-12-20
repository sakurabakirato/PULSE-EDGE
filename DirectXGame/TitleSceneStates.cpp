#include "TitleSceneStates.h"
#include "TitleScene.h"
#include <memory>

// フェードインの開始処理。ここで一度だけ必要な演出を開始する。
void TitleFadeInState::Enter(TitleScene& scene)
{
    scene.ActivatePhase(TitleScene::Phase::kFadeIn);
    scene.StartFadeIn();
}

// フェードインの更新と、次の状態へ進む判断。
void TitleFadeInState::Update(TitleScene& scene)
{
    scene.UpdateFade();
    if (scene.IsFadeFinished())
    {
        scene.RequestState(std::make_unique<TitleMainState>());
    }
}

// SPACE入力待ちの開始処理。ここで一度だけ必要な演出を開始する。
void TitleMainState::Enter(TitleScene& scene)
{
    scene.ActivatePhase(TitleScene::Phase::kMain);
}

// SPACE入力待ちの更新と、次の状態へ進む判断。
void TitleMainState::Update(TitleScene& scene)
{
    if (scene.IsStartPressed())
    {
        scene.RequestState(std::make_unique<TitleStartReactionState>());
    }
}

// SPACE押下後の拡縮演出の開始処理。ここで一度だけ必要な演出を開始する。
void TitleStartReactionState::Enter(TitleScene& scene)
{
    scene.ActivatePhase(TitleScene::Phase::kStartReaction);
    scene.BeginStartReaction();
}

// SPACE押下後の拡縮演出の更新と、次の状態へ進む判断。
void TitleStartReactionState::Update(TitleScene& scene)
{
    const float progress = scene.AdvanceStartReaction();
    if (progress >= 1.0f)
    {
        scene.RequestState(std::make_unique<TitleFadeOutState>());
    }
}

// フェードアウトの開始処理。ここで一度だけ必要な演出を開始する。
void TitleFadeOutState::Enter(TitleScene& scene)
{
    scene.ActivatePhase(TitleScene::Phase::kFadeOut);
    scene.StartFadeOut();
}

// フェードアウトの更新と、次の状態へ進む判断。
void TitleFadeOutState::Update(TitleScene& scene)
{
    scene.UpdateFade();
    if (scene.IsFadeFinished())
    {
        scene.MarkFinished();
    }
}

