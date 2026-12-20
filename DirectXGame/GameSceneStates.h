#pragma once
#include "IGameSceneState.h"

// フェードインを担当する状態。
class GameFadeInState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

// プレイヤー登場を担当する状態。
class GamePlayerEntryState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

// ボスへのカメラ移動を担当する状態。
class GameCameraToBossState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

// ボスの威圧演出を担当する状態。
class GameBossPoseState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

// プレイヤーへのカメラ復帰を担当する状態。
class GameCameraReturnState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

// 通常戦闘を担当する状態。
class GamePlayState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

// ボス撃破演出を担当する状態。
class GameBossDefeatState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

// 勝利演出と入力待ちを担当する状態。
class GameVictoryState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

// クリア後の暗転を担当する状態。
class GameClearFadeOutState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

// 死亡パーティクル待ちを担当する状態。
class GameDeathState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

// ゲームオーバー表示と入力待ちを担当する状態。
class GameGameOverState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

// シーン終了用暗転を担当する状態。
class GameFadeOutState : public IGameSceneState
{
public:
    // 状態に入った際、描画用Phaseと開始処理を設定する。
    void Enter(GameScene& scene) override;

    // 状態を更新し、終了条件を満たしたら次の状態を予約する。
    void Update(GameScene& scene) override;
};

