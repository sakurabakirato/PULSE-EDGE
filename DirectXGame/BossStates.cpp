#include "BossStates.h"
#include "Boss.h"
#include <memory>

void BossComboReadyState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.EnterComboReadyState();
}

void BossComboReadyState::Update(Boss& boss)
{
    timer_ += 1.0f / 60.0f;

    if (timer_ >= 0.45f)
    {
        boss.RequestState(std::make_unique<BossComboStrikeState>());
    }
}

void BossComboStrikeState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.EnterComboStrikeState();
}

void BossComboStrikeState::Update(Boss& boss)
{
    timer_ += 1.0f / 60.0f;

    // ボス本体に座標更新を任せる
    boss.MoveComboStrike(timer_);

    const float duration = boss.IsSecondForm() ? 0.18f : 0.23f;

    if (timer_ < duration)
    {
        return;
    }

    // 状態自身が、次の状態を決める
    if (boss.CanContinueCombo())
    {
        boss.PrepareNextComboStrike();

        boss.RequestState(std::make_unique<BossComboGapState>());
    } 
    else
    {
        boss.RequestState(std::make_unique<BossRecoveryState>());
    }
}

void BossComboGapState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.EnterComboGapState();
}

void BossComboGapState::Update(Boss& boss)
{
    timer_ += 1.0f / 60.0f;

    if (timer_ >= 0.35f)
    {
        boss.RequestState(std::make_unique<BossComboStrikeState>());
    }
}

void BossRecoveryState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.EnterRecoveryState();
}

void BossRecoveryState::Update(Boss& boss)
{
    timer_ += 1.0f / 60.0f;

    if (timer_ >= 1.0f)
    {
        boss.RequestState(std::make_unique<BossChooseState>());
    }
}

void BossApproachState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.EnterApproachState();
}

void BossApproachState::Update(Boss& boss)
{
    timer_ += 1.0f / 60.0f;

    boss.MoveApproach(timer_);

    if (timer_ >= 0.38f)
    {
        boss.PrepareComboReady();

        boss.RequestState(std::make_unique<BossComboReadyState>());
    }
}

void BossChooseState::Enter(Boss& boss)
{
    boss.EnterChooseState();
}

void BossChooseState::Update(Boss& boss)
{
    boss.ChooseAction();
}
