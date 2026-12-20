#pragma once
class Boss;

// ボスの全行動に共通する状態インターフェース。
class IBossState
{
public:
    // 基底ポインタ経由で各状態を安全に破棄する。
    virtual ~IBossState() = default;
    // 状態開始時に一度呼ぶ。必要な派生クラスで初期化する。
    virtual void Enter(Boss&) {}
    // 状態の更新と遷移判断。各状態で必ず実装する。
    virtual void Update(Boss& boss) = 0;
    // 状態終了時に一度呼ぶ。後片付けが必要な状態で上書きする。
    virtual void Exit(Boss&) {}
};
