#include "GameSceneStates.h"
#include "GameScene.h"
#include <memory>

// フェードインの開始処理。描画条件を同期してから準備を行う。
void GameFadeInState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kFadeIn);
    scene.StartEntryFade();
}

// フェードインの更新と、次の状態へ進む条件の判断。
void GameFadeInState::Update(GameScene& scene)
{
    scene.UpdateFade();
    if (scene.IsFadeFinished())
    {
        scene.RequestState(std::make_unique<GamePlayerEntryState>());
    }
}

// プレイヤー登場の開始処理。描画条件を同期してから準備を行う。
void GamePlayerEntryState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kIntro);
    scene.BeginPlayerEntry();
}

// プレイヤー登場の更新と、次の状態へ進む条件の判断。
void GamePlayerEntryState::Update(GameScene& scene)
{
    const bool arrived = scene.AdvancePlayerEntry();
    if (arrived || scene.IsPlayerEntryTimedOut())
    {
        scene.RequestState(std::make_unique<GameCameraToBossState>());
    }
}

// ボスへのカメラ移動の開始処理。描画条件を同期してから準備を行う。
void GameCameraToBossState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kIntro);
    scene.StartBossCamera();
}

// ボスへのカメラ移動の更新と、次の状態へ進む条件の判断。
void GameCameraToBossState::Update(GameScene& scene)
{
    if (scene.AdvanceIntroCamera())
    {
        scene.RequestState(std::make_unique<GameBossPoseState>());
    }
}

// ボスの威圧演出の開始処理。描画条件を同期してから準備を行う。
void GameBossPoseState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kIntro);
    scene.BeginBossPose();
}

// ボスの威圧演出の更新と、次の状態へ進む条件の判断。
void GameBossPoseState::Update(GameScene& scene)
{
    if (scene.AdvanceBossPose())
    {
        scene.RequestState(std::make_unique<GameCameraReturnState>());
    }
}

// プレイヤーへのカメラ復帰の開始処理。描画条件を同期してから準備を行う。
void GameCameraReturnState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kIntro);
    scene.BeginCameraReturn();
}

// プレイヤーへのカメラ復帰の更新と、次の状態へ進む条件の判断。
void GameCameraReturnState::Update(GameScene& scene)
{
    if (scene.AdvanceIntroCamera())
    {
        scene.RequestState(std::make_unique<GamePlayState>());
    }
}

// 通常戦闘の開始処理。描画条件を同期してから準備を行う。
void GamePlayState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kPlay);
    scene.BeginBattle();
}

// 通常戦闘の更新と、次の状態へ進む条件の判断。
void GamePlayState::Update(GameScene& scene)
{
    scene.UpdateBattle();
    // 同時撃破時はプレイヤー死亡を優先する。
    if (scene.IsPlayerDefeated())
    {
        scene.SpawnPlayerDeathParticles();
        scene.RequestState(std::make_unique<GameGameOverState>());
    }
    else if (scene.IsBossDefeated())
    {
        scene.RequestState(std::make_unique<GameBossDefeatState>());
    }
    scene.UpdateHpBars();
}

// ボス撃破演出の開始処理。描画条件を同期してから準備を行う。
void GameBossDefeatState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kBossDefeat);
    scene.BeginBossDefeat();
}

// ボス撃破演出の更新と、次の状態へ進む条件の判断。
void GameBossDefeatState::Update(GameScene& scene)
{
    scene.AdvanceBossDefeat();
    if (scene.GetClearElapsed() >= 0.7f)
    {
        scene.SpawnBossDeathParticles();
        scene.RequestState(std::make_unique<GameVictoryState>());
    }
    // 生成したフレームから粒子を更新する既存の順番を維持する。
    scene.AdvanceDeathParticles();
}

// 勝利演出と入力待ちの開始処理。描画条件を同期してから準備を行う。
void GameVictoryState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kVictory);
}

// 勝利演出と入力待ちの更新と、次の状態へ進む条件の判断。
void GameVictoryState::Update(GameScene& scene)
{
    scene.AdvanceVictoryEffects();
    if (scene.GetClearElapsed() >= 3.0f)
    {
        if (scene.CanAcceptVictoryInput())
        {
            scene.RequestState(std::make_unique<GameClearFadeOutState>());
        }
    }
}

// クリア後の暗転の開始処理。描画条件を同期してから準備を行う。
void GameClearFadeOutState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kClearFadeOut);
    scene.StartExitFade();
}

// クリア後の暗転の更新と、次の状態へ進む条件の判断。
void GameClearFadeOutState::Update(GameScene& scene)
{
    scene.AdvanceVictoryEffects();
    scene.UpdateFade();
    if (scene.IsFadeFinished())
    {
        scene.RequestReturnToTitle();
    }
}

// 死亡パーティクル待ちの開始処理。描画条件を同期してから準備を行う。
void GameDeathState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kDeath);
    scene.SpawnPlayerDeathParticles();
}

// 死亡パーティクル待ちの更新と、次の状態へ進む条件の判断。
void GameDeathState::Update(GameScene& scene)
{
    scene.AdvanceDeathParticles();
    if (!scene.HasDeathParticles())
    {
        scene.RequestState(std::make_unique<GameGameOverState>());
    }
}

// ゲームオーバー表示と入力待ちの開始処理。描画条件を同期してから準備を行う。
void GameGameOverState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kGameOver);
    scene.BeginGameOver();
}

// ゲームオーバー表示と入力待ちの更新と、次の状態へ進む条件の判断。
void GameGameOverState::Update(GameScene& scene)
{
    scene.AdvanceGameOverBackground();
    if (scene.CanReturnFromGameOver())
    {
        scene.RequestReturnToTitle();
    }
}

// シーン終了用暗転の開始処理。描画条件を同期してから準備を行う。
void GameFadeOutState::Enter(GameScene& scene)
{
    scene.ActivatePhase(GameScene::Phase::kFadeOut);
    scene.StartExitFade();
}

// シーン終了用暗転の更新と、次の状態へ進む条件の判断。
void GameFadeOutState::Update(GameScene& scene)
{
    scene.UpdateFade();
    if (scene.IsFadeFinished())
    {
        scene.MarkSceneFinished();
    }
}

