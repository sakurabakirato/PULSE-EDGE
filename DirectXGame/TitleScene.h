#pragma once
#include "Fade.h"
#include "Update.h"
#include "Math.h"
#include "IScene.h"
#include "ITitleSceneState.h"
#include <memory>
#include <KamataEngine.h>

using namespace KamataEngine;
/// <summary>
/// タイトルシーン
/// </summary>
class TitleScene : public IScene
{
public:

	//デストラクタ
	~TitleScene() override;

    // ISceneからの初期化はフェードインありで開始する。
	void Initialize() override;
	// trueならフェードインあり、falseなら入力待ちから開始する。
	void Initialize(bool useTransition);
	//更新
	void Update() override;
	//描画
	void Draw() override;
	// タイトルの終了演出が完了したか確認する。
	bool IsFinished() const
    {
        return finished_;
    }

	enum class Phase
	{
		kFadeIn,
		kMain,
		kStartReaction, //SPACEを押した後の演出
		kFadeOut,
	};

    // -------- 状態クラスから使う操作・確認関数 --------
    // 次の状態を予約する。現在の状態はその場で破棄しない。
    void RequestState(std::unique_ptr<ITitleSceneState> nextState);

    // 現在の状態に対応する識別値を同期する。
    void ActivatePhase(Phase phase);

    // タイトル画面を開くフェードを開始する。
    void StartFadeIn();

    // 押下演出後、ゲームへ進むために画面を閉じる。
    void StartFadeOut();

    // 現在のフェードを1フレーム分進める。
    void UpdateFade();

    // フェードが終了したか確認する。
    bool IsFadeFinished();

    // SPACEを新しく押したか確認する。
    bool IsStartPressed();

    // 押下演出の開始時に時間を戻し、スタートSEを一度再生する。
    void BeginStartReaction();

    // PUSH SPACEの拡縮を更新し、0～1の進行率を返す。
    float AdvanceStartReaction();

    // シーン管理側がゲームへ切り替えられるよう、完了を通知する。
    void MarkFinished();


private:
	uint32_t backgroundTextureHandle_ = 0;
	Sprite* backgroundSprite_ = nullptr;
	//PUSHSPACE用テクスチャ
	uint32_t textureHandle_ = 0;

	//スプライト
	Sprite* sprite_ = nullptr;

	// ビュープロジェクション
	Camera camera_;

	// ワールド変換データ
	WorldTransform worldTransformTitle_;

	//3Dモデル
	Model* modelTitle_ = nullptr;

	// 登場演出の経過時間
	float titleElapsed_ = 0.0f;

	// 登場にかける時間（秒）
	float titleDuration_ = 0.8f;

	// タイトルの開始位置と終了位置
	float titleStartX_ = 40.0f;
	float titleEndX_ = 0.0f;

	static inline const float kTimeTitleMove = 2.0f;
	float counter_ = 0.0f;

	// SPACEを押した後の演出時間
	float startElapsed_ = 0.0f;
	float startDuration_ = 0.3f;

	// PUSH SPACEの通常サイズ
	KamataEngine::Vector2 pushSpaceBaseSize_ = { 400.0f, 70.0f };

	//終了フラグ
	bool finished_ = false;

	Fade* fade_ = nullptr;
    // Phaseは識別情報として保持し、更新の振り分けには使用しない。
    Phase phase_ = Phase::kFadeIn;

    // 現在の状態と、次の更新境界で適用する予約。
    std::unique_ptr<ITitleSceneState> state_;
    std::unique_ptr<ITitleSceneState> nextState_;

    // 旧状態の終了後に新状態を開始する。Update中に自身を破棄しない。
    void ApplyRequestedState();
    // フェードと並行して動く、タイトルモデルの共通演出。
    void UpdateTitleMotion();

	// スタートSEを識別する番号
	uint32_t startSEHandle_ = 0;


};
