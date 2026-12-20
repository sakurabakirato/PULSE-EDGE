#pragma once
#include "ITitleSceneState.h"

// フェードインを担当する状態。
class TitleFadeInState : public ITitleSceneState
{
public:
    // 状態開始時に識別値と演出を設定する。
    void Enter(TitleScene& scene) override;

    // 状態を更新し、条件を満たしたら次の状態を予約する。
    void Update(TitleScene& scene) override;
};

// SPACE入力待ちを担当する状態。
class TitleMainState : public ITitleSceneState
{
public:
    // 状態開始時に識別値と演出を設定する。
    void Enter(TitleScene& scene) override;

    // 状態を更新し、条件を満たしたら次の状態を予約する。
    void Update(TitleScene& scene) override;
};

// SPACE押下後の拡縮演出を担当する状態。
class TitleStartReactionState : public ITitleSceneState
{
public:
    // 状態開始時に識別値と演出を設定する。
    void Enter(TitleScene& scene) override;

    // 状態を更新し、条件を満たしたら次の状態を予約する。
    void Update(TitleScene& scene) override;
};

// フェードアウトを担当する状態。
class TitleFadeOutState : public ITitleSceneState
{
public:
    // 状態開始時に識別値と演出を設定する。
    void Enter(TitleScene& scene) override;

    // 状態を更新し、条件を満たしたら次の状態を予約する。
    void Update(TitleScene& scene) override;
};

