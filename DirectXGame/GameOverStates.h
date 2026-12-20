#pragma once
#include "IGameOverState.h"

// 画面を表示する状態。
class GameOverFadeInState : public IGameOverState
{
public:
    void Enter(GameOver& scene) override;
    void Update(GameOver& scene) override;
};

// SPACE入力を待つ状態。
class GameOverMainState : public IGameOverState
{
public:
    void Update(GameOver& scene) override;
};

// タイトルへ戻るために画面を覆う状態。
class GameOverFadeOutState : public IGameOverState
{
public:
    void Enter(GameOver& scene) override;
    void Update(GameOver& scene) override;
};

