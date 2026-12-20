#include "PlayerStates.h"
#include "Player.h"
#include <memory>
namespace
{
    enum class ControlKind
    {
        Normal, Dodge, BlinkRecovery, Stagger, Dead
    };
    // 全操作状態に共通する遷移優先度。判断は状態側に置く。
    // 死亡→怯み→回避→ブリンク硬直→通常の順で選ぶ。
    bool RequestRequiredControl(Player& player, ControlKind current)
    {
        if (player.IsDead())
        {
            if (current != ControlKind::Dead)
            {
                player.RequestControlState(std::make_unique<PlayerDeadState>());
                return true;
            }
            return false;
        }
        if (player.IsStaggerActive())
        {
            if (current != ControlKind::Stagger)
            {
                player.RequestControlState(std::make_unique<PlayerStaggerState>());
                return true;
            }
            return false;
        }
        if (player.IsDodgeActive())
        {
            if (current != ControlKind::Dodge)
            {
                player.RequestControlState(std::make_unique<PlayerDodgeState>());
                return true;
            }
            return false;
        }
        if (player.IsBlinkRecoveryActive())
        {
            if (current != ControlKind::BlinkRecovery)
            {
                player.RequestControlState(std::make_unique<PlayerBlinkRecoveryState>());
                return true;
            }
            return false;
        }
        if (current != ControlKind::Normal)
        {
            player.RequestControlState(std::make_unique<PlayerNormalState>());
            return true;
        }
        return false;
    }
}

// 通常操作状態の更新。遷移した場合、速度設定は新状態へ任せる。
void PlayerNormalState::Update(Player& player)
{
    if (RequestRequiredControl(player, ControlKind::Normal))
    {
        return;
    }
    if (player.HasActiveSkill())
    {
        player.ApplyCurrentSkillVelocity();
        return;
    }
    if (player.CanStartDodge())
    {
        player.BeginDodge();
        player.RequestControlState(std::make_unique<PlayerDodgeState>());
        return;
    }
    player.ApplyNormalMovement();
}

// 回避状態の更新。遷移した場合、速度設定は新状態へ任せる。
void PlayerDodgeState::Update(Player& player)
{
    if (RequestRequiredControl(player, ControlKind::Dodge))
    {
        return;
    }
    player.ApplyDodgeVelocity();
}

// ブリンク後の硬直状態の更新。遷移した場合、速度設定は新状態へ任せる。
void PlayerBlinkRecoveryState::Update(Player& player)
{
    if (RequestRequiredControl(player, ControlKind::BlinkRecovery))
    {
        return;
    }
    if (player.HasActiveSkill())
    {
        player.ApplyCurrentSkillVelocity();
    }
    else
    {
        player.ApplyLockedMovement();
    }
}

// 被弾の怯み状態の更新。遷移した場合、速度設定は新状態へ任せる。
void PlayerStaggerState::Update(Player& player)
{
    if (RequestRequiredControl(player, ControlKind::Stagger))
    {
        return;
    }
    if (player.HasActiveSkill())
    {
        player.ApplyCurrentSkillVelocity();
    }
    else
    {
        player.ApplyLockedMovement();
    }
}

// 死亡状態の更新。遷移した場合、速度設定は新状態へ任せる。
void PlayerDeadState::Update(Player& player)
{
    if (RequestRequiredControl(player, ControlKind::Dead))
    {
        return;
    }

    // 死亡中は入力・移動を実行しない。
}

// 技なしの開始時に、技の識別値と必要な初期値を設定する。
void PlayerNoSkillState::Enter(Player& player)
{
    player.ActivateSkill(Player::Skill::None);
}

// 技なし中の時間条件・先行入力を見て、次の技を予約する。
void PlayerNoSkillState::Update(Player& player)
{
    if (!player.IsSkillBuffered() || !player.CanChainFromBlink())
    {
        return;
    }
    player.PrepareSkillDirection();
    if (player.IsGrounded())
    {
        player.RequestSkillState(std::make_unique<PlayerRiseState>());
    }
    else if (player.HasUsedAirCut())
    {
        player.RequestSkillState(std::make_unique<PlayerDiveState>());
    }
    else
    {
        player.RequestSkillState(std::make_unique<PlayerAirCutState>());
    }
}

// 上昇斬りの開始時に、技の識別値と必要な初期値を設定する。
void PlayerRiseState::Enter(Player& player)
{
    player.ActivateSkill(Player::Skill::Rise);
}

// 上昇斬り中の時間条件・先行入力を見て、次の技を予約する。
void PlayerRiseState::Update(Player& player)
{
    if (player.IsSkillBuffered() && player.GetSkillElapsed() >= 0.12f)
    {
        player.RequestSkillState(std::make_unique<PlayerAirCutState>());
        return;
    }
    if (player.GetSkillElapsed() >= 0.24f)
    {
        player.RequestSkillState(std::make_unique<PlayerNoSkillState>());
    }
}

// 上昇斬り専用の速度を設定する。地形判定はPlayer共通処理で行う。
void PlayerRiseState::ApplyVelocity(Player& player)
{
    player.ApplyRiseVelocity();
}

// 空中斬りの開始時に、技の識別値と必要な初期値を設定する。
void PlayerAirCutState::Enter(Player& player)
{
    player.ActivateSkill(Player::Skill::AirCut);
}

// 空中斬り中の時間条件・先行入力を見て、次の技を予約する。
void PlayerAirCutState::Update(Player& player)
{
    if (player.IsSkillBuffered() && player.GetSkillElapsed() >= 0.10f)
    {
        player.RequestSkillState(std::make_unique<PlayerDiveState>());
        return;
    }
    if (player.GetSkillElapsed() >= 0.22f)
    {
        player.RequestSkillState(std::make_unique<PlayerNoSkillState>());
    }
}

// 空中斬り専用の速度を設定する。地形判定はPlayer共通処理で行う。
void PlayerAirCutState::ApplyVelocity(Player& player)
{
    player.ApplyAirCutVelocity();
}

// 急降下の開始時に、技の識別値と必要な初期値を設定する。
void PlayerDiveState::Enter(Player& player)
{
    player.ActivateSkill(Player::Skill::Dive);
}

// 急降下中の時間条件・先行入力を見て、次の技を予約する。
void PlayerDiveState::Update(Player&)
{
    // 急降下は時間で終了しない。地形判定後の接地イベントで着地攻撃へ進む。
}

// 急降下専用の速度を設定する。地形判定はPlayer共通処理で行う。
void PlayerDiveState::ApplyVelocity(Player& player)
{
    player.ApplyDiveVelocity();
}

// 急降下の着地を受けて、衝撃波を出す着地攻撃へ移る。
void PlayerDiveState::OnGroundContact(Player& player)
{
    player.RequestSkillState(std::make_unique<PlayerLandingState>());
}

// 着地攻撃の開始時に、技の識別値と必要な初期値を設定する。
void PlayerLandingState::Enter(Player& player)
{
    player.ActivateSkill(Player::Skill::Landing);
}

// 着地攻撃中の時間条件・先行入力を見て、次の技を予約する。
void PlayerLandingState::Update(Player& player)
{
    if (player.GetSkillElapsed() >= 0.22f)
    {
        player.RequestSkillState(std::make_unique<PlayerNoSkillState>());
    }
}

// 着地攻撃専用の速度を設定する。地形判定はPlayer共通処理で行う。
void PlayerLandingState::ApplyVelocity(Player& player)
{
    player.ApplyLandingVelocity();
}
