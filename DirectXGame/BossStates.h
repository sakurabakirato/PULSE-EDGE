#pragma once
#include "IBossState.h"

// 行動選択を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossChooseState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 接近を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossApproachState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 連続攻撃の構えを担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossComboReadyState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 連続攻撃を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossComboStrikeState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 連続攻撃の間隔を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossComboGapState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 後隙を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossRecoveryState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 離脱を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossRetreatState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 遠距離攻撃の予告を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossAimState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 遠距離攻撃を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossBurstState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// ワープ攻撃の予告を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossWarpAimState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// ワープ攻撃の発動を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossWarpFireState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 第二形態への移行を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossPhaseShiftState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 上昇・落下攻撃を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossDiveState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 指定地点への移動を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossMoveState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 弾幕の構えを担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossShootReadyState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 突進の構えを担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossDashReadyState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

// 突進を担当する状態。開始処理と、次の状態への遷移判断をまとめる。
class BossDashState : public IBossState
{
public:
    // この状態に入ったときに一度だけ呼ぶ。
    void Enter(Boss& boss) override;
    // 毎フレームの処理と、次の状態の判断を行う。
    void Update(Boss& boss) override;
private:
    float timer_ = 0.0f; // この状態に入ってからの秒数（60Hz更新）。
};

