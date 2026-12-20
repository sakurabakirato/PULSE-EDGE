#include "BossStates.h"
#include "Boss.h"
#include <memory>

namespace 
{ 
    constexpr float kStateDeltaTime = 1.0f / 60.0f; 
}

// 行動選択の開始。時間と行動IDを初期化する。
void BossChooseState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.EnterChooseState();
}

// 行動選択の更新。条件を満たしたら次の状態を予約する。
void BossChooseState::Update(Boss& boss)
{
    const unsigned step = boss.PrepareActionSelection();

    // 第二形態：決まった順番でワープ攻撃
    if (boss.IsSecondForm() && (step == 0 || step == 4))
    {
        boss.RequestWarpAction(step == 4);
        return;
    }

    // 強化中：離脱して遠距離攻撃へ
    if (boss.IsOverdrive() && step == 1)
    {
        boss.RequestRetreatAction();
        return;
    }

    // 第二形態：落下攻撃へ
    if (boss.IsSecondForm() && step == 2)
    {
        boss.RequestDiveAction();
        return;
    }

    // それ以外は、接近して連続攻撃へ
    boss.PrepareApproach();

    boss.RequestState(std::make_unique<BossApproachState>());
}

// 接近の開始。時間と行動IDを初期化する。
void BossApproachState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.EnterApproachState();
}

// 接近の更新。条件を満たしたら次の状態を予約する。
void BossApproachState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;

    boss.MoveApproach(timer_);

    if (timer_ >= 0.38f)
    {
        boss.PrepareComboReady();

        boss.RequestState(std::make_unique<BossComboReadyState>());
    }
}

// 連続攻撃の構えの開始。時間と行動IDを初期化する。
void BossComboReadyState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.EnterComboReadyState();
}

// 連続攻撃の構えの更新。条件を満たしたら次の状態を予約する。
void BossComboReadyState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;

    if (timer_ >= 0.45f)
    {
        boss.RequestState(std::make_unique<BossComboStrikeState>());
    }
}

// 連続攻撃の開始。時間と行動IDを初期化する。
void BossComboStrikeState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.EnterComboStrikeState();
}

// 連続攻撃の更新。条件を満たしたら次の状態を予約する。
void BossComboStrikeState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;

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

// 連続攻撃の間隔の開始。時間と行動IDを初期化する。
void BossComboGapState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.EnterComboGapState();
}

// 連続攻撃の間隔の更新。条件を満たしたら次の状態を予約する。
void BossComboGapState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;

    if (timer_ >= 0.35f)
    {
        boss.RequestState(std::make_unique<BossComboStrikeState>());
    }
}

// 後隙の開始。時間と行動IDを初期化する。
void BossRecoveryState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.EnterRecoveryState();
}

// 後隙の更新。条件を満たしたら次の状態を予約する。
void BossRecoveryState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;

    if (timer_ >= 1.0f)
    {
        boss.RequestState(std::make_unique<BossChooseState>());
    }
}

// 離脱の開始。時間と行動IDを初期化する。
void BossRetreatState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.ActivateAction(Boss::Action::kRetreat);
}

// 離脱の更新。処理の完了をこの状態自身が判断する。
void BossRetreatState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;
    boss.MoveRetreat(timer_);
    if (timer_ >= 0.23f) { boss.LockStateTarget(); boss.RequestState(std::make_unique<BossAimState>()); }
}

// 遠距離攻撃の予告の開始。時間と行動IDを初期化する。
void BossAimState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.ActivateAction(Boss::Action::kAim);
}

// 遠距離攻撃の予告の更新。処理の完了をこの状態自身が判断する。
void BossAimState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;
    if (timer_ >= (boss.IsSecondForm() ? 0.42f : 0.55f)) { boss.RequestState(std::make_unique<BossBurstState>()); }
}

// 遠距離攻撃の開始。時間と行動IDを初期化する。
void BossBurstState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.ActivateAction(Boss::Action::kBurst);
    boss.ResetAttackContact(); // 一射につき一度だけ命中判定する。
}

// 遠距離攻撃の更新。処理の完了をこの状態自身が判断する。
void BossBurstState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;
    if (timer_ >= 0.16f) { boss.RequestState(std::make_unique<BossRecoveryState>()); }
}

// ワープ攻撃の予告の開始。時間と行動IDを初期化する。
void BossWarpAimState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.ActivateAction(Boss::Action::kWarpAim);
    boss.PrepareWarpAim(); // 予告中にプレイヤーを追い続けず、開始時に固定する。
}

// ワープ攻撃の予告の更新。処理の完了をこの状態自身が判断する。
void BossWarpAimState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;
    if (timer_ >= boss.GetWarpAimDuration()) { boss.RequestState(std::make_unique<BossWarpFireState>()); }
}

// ワープ攻撃の発動の開始。時間と行動IDを初期化する。
void BossWarpFireState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.ActivateAction(Boss::Action::kWarpFire);
    boss.ResetAttackContact(); // 一射につき一度だけ命中判定する。
}

// ワープ攻撃の発動の更新。処理の完了をこの状態自身が判断する。
void BossWarpFireState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;
    if (timer_ < 0.18f) { return; }
    if (boss.HasMoreWarpShots())
    {
        boss.AdvanceWarpShot();
        boss.RequestState(std::make_unique<BossWarpAimState>());
    }
    else { boss.RequestState(std::make_unique<BossRecoveryState>()); }
}

// 第二形態への移行の開始。時間と行動IDを初期化する。
void BossPhaseShiftState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.ActivateAction(Boss::Action::kPhaseShift);
}

// 第二形態への移行の更新。処理の完了をこの状態自身が判断する。
void BossPhaseShiftState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;
    if (boss.UpdateIntroPose())
    {
        boss.CompletePhaseShift();
        boss.RequestState(std::make_unique<BossChooseState>());
    }
}

// 上昇・落下攻撃の開始。時間と行動IDを初期化する。
void BossDiveState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.ActivateAction(Boss::Action::kDive);
}

// 上昇・落下攻撃の更新。処理の完了をこの状態自身が判断する。
void BossDiveState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;
    boss.MoveDive(timer_);
    if (timer_ >= 0.96f)
    {
        boss.EmitDiveBullets(); // 着地フレームだけ生成し、直後に後隙へ進む。
        boss.RequestState(std::make_unique<BossRecoveryState>());
    }
}

// 指定地点への移動の開始。時間と行動IDを初期化する。
void BossMoveState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.ActivateAction(Boss::Action::kMove);
}

// 指定地点への移動の更新。処理の完了をこの状態自身が判断する。
void BossMoveState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;
    if (boss.MoveToSelectedPosition()) { boss.RequestState(std::make_unique<BossChooseState>()); }
}

// 弾幕の構えの開始。時間と行動IDを初期化する。
void BossShootReadyState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.ActivateAction(Boss::Action::kShootReady);
}

// 弾幕の構えの更新。処理の完了をこの状態自身が判断する。
void BossShootReadyState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;
    if (timer_ >= 0.6f)
    {
        boss.FireSelectedPattern();
        boss.RequestState(std::make_unique<BossRecoveryState>());
    }
}

// 突進の構えの開始。時間と行動IDを初期化する。
void BossDashReadyState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.ActivateAction(Boss::Action::kDashReady);
    boss.PrepareDash();
}

// 突進の構えの更新。処理の完了をこの状態自身が判断する。
void BossDashReadyState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;
    if (timer_ >= 0.6f) { boss.RequestState(std::make_unique<BossDashState>()); }
}

// 突進の開始。時間と行動IDを初期化する。
void BossDashState::Enter(Boss& boss)
{
    timer_ = 0.0f;
    boss.ActivateAction(Boss::Action::kDash);
}

// 突進の更新。処理の完了をこの状態自身が判断する。
void BossDashState::Update(Boss& boss)
{
    timer_ += kStateDeltaTime;
    boss.MoveDash();
    if (timer_ >= 0.35f) { boss.RequestState(std::make_unique<BossRecoveryState>()); }
}

