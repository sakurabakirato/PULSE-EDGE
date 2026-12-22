#pragma once
#include "IResultSceneState.h"

// 画面を表示する状態。
class ResultFadeInState : public IResultSceneState
{
public:
    void Enter(ResultSceneBase& scene) override;
    void Update(ResultSceneBase& scene) override;
};

// SPACE入力を待つ状態。
class ResultMainState : public IResultSceneState
{
public:
    void Update(ResultSceneBase& scene) override;
};

// タイトルへ戻るために画面を覆う状態。
class ResultFadeOutState : public IResultSceneState
{
public:
    void Enter(ResultSceneBase& scene) override;
    void Update(ResultSceneBase& scene) override;
};

