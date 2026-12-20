#pragma once
class Player;
// 操作状態の共通型。技状態と分けて、空中で攻撃できる構造を保つ。
class IPlayerControlState
{
    public:
    virtual ~IPlayerControlState() = default;
    // 状態開始時の準備が必要な場合に実装する。
    virtual void Enter(Player&)
    {
    }

    // 操作の許可・速度設定・次の操作状態への判断を担当する。
    virtual void Update(Player& player) = 0;
    virtual void Exit(Player&)
    {
    }
};
// 技状態の共通型。更新、技専用速度、接地時の遷移を分担する。
class IPlayerSkillState
{
    public:
    virtual ~IPlayerSkillState() = default;
    virtual void Enter(Player& player) = 0;
    virtual void Update(Player& player) = 0;
    // 入力なし状態など、技専用速度が不要なら何もしない。
    virtual void ApplyVelocity(Player&)
    {
    }

    // 急降下が着地したときなど、地形判定後に呼ばれる。
    virtual void OnGroundContact(Player&)
    {
    }
    virtual void Exit(Player&)
    {
    }
};
