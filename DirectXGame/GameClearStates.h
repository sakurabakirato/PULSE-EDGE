#pragma once
#include "IGameClearState.h"

// 画面を表示する状態。
class GameClearFadeInState : public IGameClearState
{
public:
    void Enter(GameClear& scene) override;
    void Update(GameClear& scene) override;
};

// SPACE入力を待つ状態。
class GameClearMainState : public IGameClearState
{
public:
    void Update(GameClear& scene) override;
};

// タイトルへ戻るために画面を覆う状態。
class GameClearFadeOutState : public IGameClearState
{
public:
    void Enter(GameClear& scene) override;
    void Update(GameClear& scene) override;
};

