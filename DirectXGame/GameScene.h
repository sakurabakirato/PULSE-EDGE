#pragma once
#include "CameraController.h"
#include "DeathParticles.h"
#include "MapChipField.h"
#include "Player.h"
#include "Boss.h"
#include "Skydome.h"
#include "Fade.h"
#include "IScene.h"
#include "IGameSceneState.h"
#include <memory>
#include <KamataEngine.h>

using namespace KamataEngine;

// ゲームシーン
class GameScene : public IScene
{
public:
	enum class Phase 
	{
		kFadeIn,
		kIntro,      // 開始演出
		kPlay,       // ゲームプレイ
		kBossDefeat, // ボスの撃破演出
		kVictory,    // 勝利文字とパーティクル・入力待ち
		kClearFadeOut,
		kDeath,      // デス演出
		kGameOver,
		kFadeOut,
	};


	//デストラクタ
	~GameScene() override;

	// 初期化
	void Initialize() override;

	// 更新
	void Update() override;

	// 描画
	void Draw() override;

	// 演出完了後にゲームクリアへ進む
    // 同時に死亡した場合はゲームオーバーを優先
	bool IsFinished() const 
	{
		return finished_ && boss_->IsDead() && !player_->IsDead();
	}

	// 演出完了後にゲームオーバーへ進む
	bool IsDead() const 
	{
		return finished_ && player_->IsDead();
	}

	// タイトルへ戻る要求をシーン管理側へ通知する
	bool IsReturnToTitleRequested() const
    {
        return returnToTitleRequested_;
    }

    // -------- 状態クラスから使用する操作（内部データは非公開） --------
    // 次の状態を予約する。現在の状態はここでは破棄しない。
    void RequestState(std::unique_ptr<IGameSceneState> nextState);

    // 現在の状態に対応する描画用Phaseを同期する。
    void ActivatePhase(Phase phase);

    // 起動時のフェードインを開始する。
    void StartEntryFade();

    // タイトルへ戻るための暗転を開始する。
    void StartExitFade();

    // 現在のフェードを1フレーム更新する。
    void UpdateFade();

    // 現在のフェードが終了したか確認する。
    bool IsFadeFinished();

    // プレイヤー登場の計測時間を初期化する。
    void BeginPlayerEntry();

    // 登場中の移動を更新し、目標地点へ到着したかを返す。
    bool AdvancePlayerEntry();

    // 登場時の停止・時間超過を確認する。状態クラスが遷移に使用する。
    bool IsPlayerEntryTimedOut();

    // 演出用カメラを進め、移動が終わったかを返す。
    bool AdvanceIntroCamera();

    // ボスの威圧演出を開始する。
    void BeginBossPose();

    // ボスの威圧演出を進め、終了したかを返す。
    bool AdvanceBossPose();

    // カメラをプレイヤー追従位置へ戻し始める。
    void BeginCameraReturn();

    // 登場移動を止め、戦闘BGMを開始する。戦闘更新は次フレームから。
    void BeginBattle();

    // プレイヤー→ボス→衝突の順に1回ずつ更新する。勝敗判断は状態側。
    void UpdateBattle();

    // プレイヤーが死亡したか確認する。
    bool IsPlayerDefeated();

    // ボスが撃破されたか確認する。
    bool IsBossDefeated();

    // プレイヤーの死亡位置にパーティクルを一度生成する。
    void SpawnPlayerDeathParticles();

    // 死亡・撃破パーティクルを更新し、終了後に解放する。
    void AdvanceDeathParticles();

    // 寿命中の死亡・撃破パーティクルがあるか確認する。
    bool HasDeathParticles();

    // ボス撃破の共通時間を進め、縮小・点滅を更新する。
    void AdvanceBossDefeat();

    // 撃破開始からの共通経過秒数を取得する。
    float GetClearElapsed();

    // ボスが消える瞬間に撃破パーティクルを生成する。
    void SpawnBossDeathParticles();

    // 共通時間・パーティクル・勝利文字・SEを更新する。遷移判断は含まない。
    void AdvanceVictoryEffects();

    // SPACEを一度離した後の、新しい押下を確認する。
    bool CanAcceptVictoryInput();

    // ゲームオーバー中もボス・弾・死亡粒子を動かし、暗幕を濃くする。
    void AdvanceGameOverBackground();

    // 暗幕表示後、SPACEを離して押し直したか確認する。
    bool CanReturnFromGameOver();

    // シーン管理側へタイトルに戻る要求を通知する。
    void RequestReturnToTitle();

    // 汎用終了フェード完了をシーン管理側へ通知する。
    void MarkSceneFinished();

    // プレイヤーを停止し、ボスを映すカメラ移動を開始する。
    void StartBossCamera();

    // 撃破演出の時間・パーティクル・効果音を準備する。
    void BeginBossDefeat();

    // 暗幕とSPACE入力待ちを初期化する。
    void BeginGameOver();

    // プレイヤーとボスの現在HPをバーの長さに反映する。
    void UpdateHpBars();


private:
    Model* shardModel_=nullptr;
    DeathParticles dodgeFx_,impactFx_,phaseFx_;
	bool returnToTitleRequested_ = false;
	bool gameOverSpaceReady_ = false;
	static constexpr float kEntryWalkDistance = 6.0f;
	float introTargetX_ = 0.0f;
	float introEntryTime_ = 0.0f;
	float introStuckTime_ = 0.0f;

	void InitializaHpBars();
	void InitializeGameOverUI();

	void UpdateCamera();  //通常カメラとデバックカメラの切り替え


	void DrawPlay3D();    //ステージ、キャラクターなどの3D描画
	void DrawUI();        //HPバーなどの通常UI描画


	void GenerateBlocks();
	//衝突判定と応答
	void CheckAllCollisions();

	//現在のシーン管理


	// ゲームの現在フェーズ（変数）
	Phase phase_ = Phase::kFadeIn;

    // 現在の状態と、次の更新境界で適用する状態の予約。
    std::unique_ptr<IGameSceneState> state_;
    std::unique_ptr<IGameSceneState> nextState_;

    // Update実行中の状態を途中で破棄しないための遷移適用処理。
    void ApplyRequestedState();

	// HPバー用テクスチャ
	uint32_t HPtextureHandle_ = 0;

	// ボスHPバー、背景
	Sprite* bossHpBar_ = nullptr;
	Sprite* bossHpBarBack_ = nullptr;

	// プレイヤーHPバー、背景
	Sprite* playerHpBar_ = nullptr;
	Sprite* playerHpBarBack_ = nullptr;

	//------------------------3Dモデル------------------------//
	Model* model_ = nullptr;
	Model* blockModel_ = nullptr;
	Model* modelSkydome_ = nullptr;
	Model* modelPlayer_ = nullptr;
	Model* modelBoss_ = nullptr;
	Model* modelBossBullet_ = nullptr;
	Model* deathParticle_model_ = nullptr;

	WorldTransform worldTransform_;

	////カメラ
	Camera camera_;

	std::vector<std::vector<WorldTransform*>> worldTransformBlocks_;

	DebugCamera* debugCamera_ = nullptr;
	Player* player_ = nullptr;
	Boss* boss_ = nullptr;
	Skydome* skydome_ = nullptr;
	CameraController* CController_ = nullptr;
	DeathParticles* deathParticles_ = nullptr;
	Fade* fade_ = nullptr;

	// デバッグカメラ有効
	bool isDebugCameraActive_ = false;

	MapChipField* mapChipField_ = nullptr;

	bool finished_ = false;

	//---------------------------- BGM--------------------------------//

	uint32_t BGMHandle = 0;
	uint32_t voiceHandle = 0;

	float gameOverAlpha_ = 0.0f; // 暗幕の透明度
	Sprite* gameOverOverlay_ = nullptr; // 画面を覆う暗幕

	Model* modelGameOver_ = nullptr;
	WorldTransform worldTransformGameOver_;
	Camera gameOverCamera_;

	// 読み込んだ音声データを識別する番号。
    // 同じデータを使って、必要なときに再生できる。
	uint32_t bossDefeatSeHandle_ = 0;
	uint32_t gameClearSeHandle_ = 0;

	// 再生中の音を識別する番号。
	// シーンを離れるとき、StopWaveに渡して停止する。
	uint32_t bossDefeatVoiceHandle_ = 0;
	uint32_t gameClearVoiceHandle_ = 0;

	// 文字の表示SEを、毎フレーム鳴らさないためのフラグ。
	bool gameClearSePlayed_ = false;

	//----------------------------------------------------------------//


    // 勝利文字とカメラを初期化する。
	void InitializeVictory();
    // 共通経過時間を使って勝利文字の拡縮とSEを更新する。
    void UpdateVictoryText();

	Model* modelVictory_ = nullptr;
	WorldTransform worldTransformVictory_;
	Camera victoryCamera_;

	float clearTimer_ = 0.0f;
	bool clearSpaceReady_ = false;

};
