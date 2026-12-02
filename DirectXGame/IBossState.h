#pragma once

class Boss;

class IBossState
{
public:
    virtual ~IBossState() = default;

    // 状態開始時の処理。必要な派生クラスで実装する
    virtual void Enter(Boss&) {}

    // 状態の更新処理
    virtual void Update(Boss& boss) = 0;

    // 状態終了時の処理。必要な派生クラスで実装する
    virtual void Exit(Boss&) {}
};