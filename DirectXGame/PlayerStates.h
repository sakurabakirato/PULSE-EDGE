#pragma once
#include "IPlayerState.h"
// 通常操作中の操作と、操作状態の切り替え判断を担当する。
class PlayerNormalState : public IPlayerControlState
{
    public:
    void Update(Player& player) override;
};
// 回避中の操作と、操作状態の切り替え判断を担当する。
class PlayerDodgeState : public IPlayerControlState
{
    public:
    void Update(Player& player) override;
};
// ブリンク後の硬直中の操作と、操作状態の切り替え判断を担当する。
class PlayerBlinkRecoveryState : public IPlayerControlState
{
    public:
    void Update(Player& player) override;
};
// 被弾の怯み中の操作と、操作状態の切り替え判断を担当する。
class PlayerStaggerState : public IPlayerControlState
{
    public:
    void Update(Player& player) override;
};
// 死亡中の操作と、操作状態の切り替え判断を担当する。
class PlayerDeadState : public IPlayerControlState
{
    public:
    void Update(Player& player) override;
};
// 技なしの開始処理・時間条件・次の技の判断を担当する。
class PlayerNoSkillState : public IPlayerSkillState
{
    public:
    void Enter(Player& player) override;
    void Update(Player& player) override;
};
// 上昇斬りの開始処理・時間条件・次の技の判断を担当する。
class PlayerRiseState : public IPlayerSkillState
{
    public:
    void Enter(Player& player) override;
    void Update(Player& player) override;
    void ApplyVelocity(Player& player) override;
};
// 空中斬りの開始処理・時間条件・次の技の判断を担当する。
class PlayerAirCutState : public IPlayerSkillState
{
    public:
    void Enter(Player& player) override;
    void Update(Player& player) override;
    void ApplyVelocity(Player& player) override;
};
// 急降下の開始処理・時間条件・次の技の判断を担当する。
class PlayerDiveState : public IPlayerSkillState
{
    public:
    void Enter(Player& player) override;
    void Update(Player& player) override;
    void ApplyVelocity(Player& player) override;
    void OnGroundContact(Player& player) override;
};
// 着地攻撃の開始処理・時間条件・次の技の判断を担当する。
class PlayerLandingState : public IPlayerSkillState
{
    public:
    void Enter(Player& player) override;
    void Update(Player& player) override;
    void ApplyVelocity(Player& player) override;
};
