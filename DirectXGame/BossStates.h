#pragma once
#include "IBossState.h"

// 次の行動を選ぶ状態
class BossChooseState : public IBossState 
{
public:
    void Enter(Boss& boss) override;
    void Update(Boss& boss) override;
};

// プレイヤーへ接近する状態
class BossApproachState : public IBossState 
{
public:

    void Enter(Boss& boss) override;
    void Update(Boss& boss) override;

private:

    float timer_ = 0.0f;

};

// 連続攻撃の構え状態
class BossComboReadyState : public IBossState 
{
public:

    void Enter(Boss& boss) override;
    void Update(Boss& boss) override;

private:

    float timer_ = 0.0f;
};

// 連続攻撃を実行する状態
class BossComboStrikeState : public IBossState 
{
public:

    void Enter(Boss& boss) override;
    void Update(Boss& boss) override;

private:

    float timer_ = 0.0f;
};

// 連続攻撃の合間の状態
class BossComboGapState : public IBossState 
{
public:

    void Enter(Boss& boss) override;
    void Update(Boss& boss) override;

private:

    float timer_ = 0.0f;
};

// 攻撃後の隙の状態
class BossRecoveryState : public IBossState 
{
public:

    void Enter(Boss& boss) override;
    void Update(Boss& boss) override;

private:

    float timer_ = 0.0f;
};