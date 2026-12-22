#pragma once
#include "DeathParticles.h"
#include "KamataEngine.h"
#include "MapChipField.h"
#include "Math.h"
#include "Player.h"
#include "ICharacter.h"
#include "IBossState.h"
#include "ObjectPool.h"
#include <array>
#include <memory>

using namespace KamataEngine;

class Player;

class Boss : public ICharacter
{
private:
    DeathParticles *phaseFx_=nullptr;
public:
	enum class Action
	{
		kChoose,      // 次の行動を選ぶ
		kMove,        // 選んだ地点へ移動
		kShootReady,  // 弾幕の予備動作
		kDashReady,   // 突進の予備動作
		kDash,        // 突進
		kRecovery,    // 後隙
		kApproach,    // プレイヤーへ接近
		kComboReady,  // 連続攻撃の構え
		kComboStrike, // 攻撃中
		kWarpAim, kWarpFire, kRetreat, kAim, kBurst, kPhaseShift, kDive, kComboGap,    // 次の攻撃までの間
	};

    void SetPhaseParticles(DeathParticles* a){ phaseFx_=a; }
	/// <summary>
	/// 初期化
	/// </summary>
	// モデル・弾・演出を初期化し、行動選択状態から開始する。
	void Initialize(Model* model, Model* bulletModel, Camera* camera, MapChipField* mapChipField, Player* player, const Vector3& position);

	/// <summary>
	/// 更新
	/// </summary>
	// 状態・行列・弾を毎フレーム更新する。死亡後は戦闘更新を止める。
	void Update() override;

	/// <summary>
	/// 描画
	/// </summary>
	// ボス本体・弾・攻撃予告を描画する。
	void Draw() override;
	// 登場・形態移行で使う威圧演出を開始する。
	void BeginIntroPose();
	// 威圧演出を更新し、終了したらtrueを返す。
	bool UpdateIntroPose();
	// 威圧演出を終了し、元の座標・姿勢へ戻す。
	void EndIntroPose();
	// 通常のModel::PostDraw()の後に呼ぶ。
	// 威圧演出の衝撃波を専用の描画設定で描く。
	void DrawIntroShockwaves();

	// ワールド座標を取得
	// ワールド行列からボスの座標を取得する。
	Vector3 GetWorldPosition() override;

	// ボス本体の当たり判定範囲を返す。
	AABB GetAABB() override;

	// 衝突応答
	// 接触時の応答を行う。
	void OnCollision(Player* player);


	bool ShouldDropBlock() const 
	{ 
		return canBlockAttack_; 
	}
	void ConsumeBlockAttack() 
	{ 
		canBlockAttack_ = false; 
	}

	// 第二形態を撃破したときに立つ死亡フラグを取得する。
	bool IsDead() const override
	{ 
		return isDead; 
	}

	// 被弾とHP減少を処理し、必要なら形態移行を予約する。
	void OnDamage(int amount, bool empowered = false);

	bool IsCollisionDisabled() const 
	{ 
		return isCollisionDisabled; 
	}

	// 本体の突進攻撃が有効か確認する。
	bool IsAttack();

	// ボスの最大HP
	static inline const int kMaxHp = 12;

	// 現在HPを取得
	int GetHp() const 
	{ 
		return hp_; 
	}

	// 最大HPを取得
	int GetMaxHp() const 
	{ 
		return kMaxHp; 
	}

	// 死亡判定とは別に、演出中だけボスの表示を残す
	// GameSceneから呼ばれる撃破演出を開始する。
	void BeginDefeat();
	// GameSceneの経過時間を使い、縮小と点滅の撃破演出を更新する。
	void UpdateDefeat(float elapsed);

	// 連続・遠距離・ワープ攻撃の判定が有効か確認する。
	bool IsComboAttacking() const;
	// 現在の攻撃種類に対応する攻撃範囲を返す。
	AABB GetComboAttackAABB() const;

	bool CanResolveComboContact() const
	{
		return IsComboAttacking() && !comboContactResolved_;
	}

	void ResolveComboContact()
	{
		comboContactResolved_ = true;
	}

	// 次の状態を予約する。実行中の状態はここでは削除しない。
	void RequestState(std::unique_ptr<IBossState> nextState);

	// 連続攻撃開始時に移動前の位置を保存し、命中済み判定を解除する。
	void BeginComboStrike();

	// 状態クラスから使う操作
	// 連続攻撃中の突進座標だけを更新する。状態遷移は行わない。
	void MoveComboStrike(float elapsed);

	bool IsSecondForm() const 
	{ 
		return secondForm_; 
	}
	bool CanContinueCombo() const 
	{
		return secondForm_ && comboIndex_ == 0;
	}

	// 連続攻撃の番号を進め、次の一撃の狙いを固定する。
	void PrepareNextComboStrike();

	// プレイヤー側の足場の高さへ接近する。
	void MoveApproach(float elapsed);
	// 構え開始前に狙いと攻撃方向を再取得する。
	void PrepareComboReady();

	// 状態開始時の共通設定
	// 行動選択に入る際の行動IDと速度を初期化する。
	void EnterChooseState();
	// 接近に入る際の行動IDと速度を初期化する。
	void EnterApproachState();
	// 連続攻撃の構えに入る際の行動IDと速度を初期化する。
	void EnterComboReadyState();
	// 連続攻撃に入る際の行動IDと速度を初期化する。
	void EnterComboStrikeState();
	// 連続攻撃の間隔に入る際の行動IDと速度を初期化する。
	void EnterComboGapState();
	// 後隙に入る際の行動IDと速度を初期化する。
	void EnterRecoveryState();

	// 行動選択前の準備と、行動順の取得
	// HPによる強化判定と照準準備を行い、次の行動順を返す。
	unsigned PrepareActionSelection();

	bool IsOverdrive() const { return overdrive_; }

	// 選択した行動を始めるための操作
	// 新しい連続攻撃の一撃目に戻す。
	void PrepareApproach();
	// 退避地点を準備し、離脱状態を予約する。
	void RequestRetreatAction();
	// 落下攻撃状態への変更を予約する。
	void RequestDiveAction();
	// ワープ攻撃の種類と足場を準備し、予告状態を予約する。
	void RequestWarpAction(bool pillar);

    // 状態開始時、描画・当たり判定用の行動IDと速度を同期する。
    void ActivateAction(Action action);
    // 離脱先へ、経過時間に応じて移動する。
    void MoveRetreat(float elapsed);
    // 次の攻撃用の狙いと方向を固定する。
    void LockStateTarget();
    // 現在の一撃の命中済みフラグを解除する。
    void ResetAttackContact();
    // ワープ攻撃の予告範囲を固定する。
    void PrepareWarpAim();
    // ワープ攻撃の予告時間を取得する。
    float GetWarpAimDuration() const;
    // ワープ攻撃の連射が残っているか確認する。
    bool HasMoreWarpShots() const;
    // ワープ攻撃の連射番号を進める。
    void AdvanceWarpShot();
    // 第二形態のHP・強化状態・行動順を設定する。
    void CompletePhaseShift();
    // 落下攻撃中の座標を計算する。
    void MoveDive(float elapsed);
    // 落下攻撃の着地弾を生成する。
    void EmitDiveBullets();
    // 指定地点へ移動し、到着したらtrueを返す。
    bool MoveToSelectedPosition();
    // 選択済みの弾幕を発射する。
    void FireSelectedPattern();
    // 突進方向をプレイヤー側へ固定する。
    void PrepareDash();
    // 突進の1フレーム分の移動を行う。
    void MoveDash();

private:
	// 被弾演出。移動・当たり判定用のworldTransform_には揺れを加えない。
	static constexpr float kHitReactionDuration = 0.18f;
	static constexpr float kHitShakeAmplitude = 0.08f;
	static constexpr float kHitFlashInterval = 0.045f;
	float hitReactionTimer_ = 0.0f;
	bool empoweredHit_ = false;
	WorldTransform renderTransform_;
	ObjectColor bodyColor_;
	// 被弾による点滅・揺れの残り時間を進める。
	void UpdateHitReaction();
	// 当たり判定座標を変えず、表示用モデルに被弾演出を加える。
	void UpdateRenderTransform();

	static constexpr float kIntroPoseDuration = 1.8f;
	static constexpr float kIntroLiftHeight = 0.65f;
	static constexpr float kIntroTiltAngle = -0.35f;
	static constexpr float kShockMaxRadius = 2.2f;
	static constexpr int kShockSegments = 32;
	bool introPoseActive_ = false;
	float introPoseTime_ = 0.0f;
	Vector3 introBasePosition_ = {};
	Vector3 introBaseRotation_ = {};
	Vector3 introBaseScale_ = {1.0f, 1.0f, 1.0f};
	std::array<WorldTransform, kShockSegments * 2> introShockTransforms_;
	std::array<ObjectColor, 2> introShockColors_;
	std::array<bool, 2> introShockVisible_ = {};
	// 威圧演出中の座標・姿勢を描画用行列へ反映する。
	void UpdateIntroMatrix();
	// ワールド変換データ
	WorldTransform worldTransform_;

	// モデル
	Model* model_ = nullptr;

	Camera* camera_ = nullptr;

	static inline const float kWalkSpeed = 0.2f;
	
	Vector3 velocity_ = {};

	// 最初の角度
	static inline const float kWalkMotionAngleStart = -10.0f;

	// 最後の角度
	static inline const float kWalkMotionAngleEnd = 40.0f;

	// 02_09 19枚目
	static inline const float kWalkMotionTime = 1.0f;
	// 02_09 20枚目
	float walkTimer = 0.0f;

	// 当たり判定サイズ
	static inline const float kWidth = 0.8f;
	static inline const float kHeight = 0.8f;


	bool isFacingRight_ = false;  // false = 左向き、true = 右向き

	// デスフラグ
	bool isCollisionDisabled = false;
	bool gameScene = true;


	MapChipField* mapChipField_ = nullptr;

	AABB aabb_ = {};

	int blockAttackTimer_ = 0;
	bool canBlockAttack_ = true;

	// ボスが移動する4か所
	Vector3 movePositions_[4] = {};

	// 現在向かっている場所
	int movePositionIndex_ = 0;

	// 到着後の待機時間
	float moveWaitTimer_ = 0.0f;

	// ボスの弾
	struct Bullet
	{
		WorldTransform worldTransform;
		Vector3 velocity = {};
		float lifeTimer = 0.0f;

		// 発射までの待ち時間
		float launchDelay = 0.0f;

		bool homing = false;
		bool exploding = false;

        // プールに枠を追加したときだけ、描画用リソースを確保する。
        void InitializeForPool()
        {
            worldTransform.Initialize();
        }

        // 再発射前に前回の弾の情報を消す。描画用リソースは作り直さない。
        void ResetForReuse()
        {
            worldTransform.translation_ = {};
            worldTransform.rotation_ = {};
            worldTransform.scale_ = {1.0f, 1.0f, 1.0f};
            // 発射待ちから表示へ変わるフレームにも、前回の行列を残さない。
            worldTransform.matWorld_ = MakeAffineMatrix(
                worldTransform.scale_, worldTransform.rotation_, worldTransform.translation_);
            worldTransform.TransferMatrix();
            velocity = {};
            lifeTimer = 0.0f;
            launchDelay = 0.0f;
            homing = false;
            exploding = false;
        }

	};

	Model* bulletModel_ = nullptr;
	Player* player_ = nullptr;

	// 使用中・待機中の弾を保持する。WorldTransformも再利用する。
	ObjectPool<Bullet> bullets_;
	static constexpr std::size_t kInitialBulletCapacity = 256;

	// 0 = 円形、1 = ホーミング、2 = 3列攻撃、3 = 狙い撃ち連射
	int attackType_ = 0;

	// 現在の待機中に攻撃したか
	bool attackDone_ = false;
	bool isDead = false;

	// 弾を発射
	// 選択した弾幕種類に応じて弾の初期位置と速度を設定する。
	void Attack();

	// ボスの現在HP
	int hp_ = kMaxHp;

	// ボスが現在行っている行動


	// 現在の行動ID。描画・当たり判定の参照用で、更新の振り分けには使わない。
	Action action_ = Action::kChoose;


	// 突進方向。今回は左右だけなので、-1か1
	float dashDirectionX_ = -1.0f;

	// 調整する数値
	static constexpr float kDeltaTime = 1.0f / 60.0f;
	static constexpr float kDashReadyTime = 0.6f;
	static constexpr float kDashTime = 0.35f;
	static constexpr float kRecoveryTime = 1.0f;

	// 1秒あたりの移動量
	static constexpr float kDashSpeed = 15.0f;

	// 行動の管理
	void ChangeAction(Action next);
	void UpdateAction();

	// 各行動の具体的な処理

	//今隙があるのか
	// 現在が追加ダメージを受ける後隙状態か確認する。
	bool IsVulnerable() const;

	bool defeatVisible_ = false;

    bool overdrive_ = false, diveNext_ = false;
    Vector3 target_{}, start_{};
    bool secondForm_ = false;
    enum class WarpArt { Lane, Pillar };
    WarpArt warpArt_=WarpArt::Lane;
    int volley_=0;
    bool rightPad_=false;
    AABB warpArea_{};
    WorldTransform warpCore_;
    // ワープ攻撃の種類・連射数・出現足場を準備する。
    void BeginWarp(WarpArt art);
    // ワープ攻撃の照準範囲だけを計算する。遷移は状態クラスが決める。
    void AimWarp();

    unsigned pattern_ = 0;
    float previousX_ = 0.f;
    Vector3 retreat_{};
    std::array<WorldTransform,4> outline_;
    // 現在の行動で攻撃予告を表示するか確認する。
    bool ShowRange() const;
    // 遠距離攻撃の範囲を形態に応じて計算する。
    AABB BurstBox() const;
    ObjectColor warningColor_;
    // プレイヤーの足元の床を探し、攻撃先の位置と向きを固定する。
    void LockTarget();
    // 攻撃予告の枠とワープ攻撃本体の表示を更新する。
    void UpdateWarning();

	// 突進を再使用できるまでの残り秒数
	float dashCooldown_ = 0.0f;

	// 移動直後か。移動だけを繰り返すことを防ぐ
	bool movedLast_ = false;

	// 弾幕を選んだ回数。追尾弾の連続使用を抑える
	int shotCount_ = 0;

	int comboIndex_ = 0;          // 0：1撃目、1：2撃目、2：3撃目
	float comboDirection_ = 1.0f; // 攻撃開始時に固定する方向

	static constexpr float kApproachSpeed = 6.0f; // 1秒の移動量
	static constexpr float kComboDistance = 2.0f;

	// 外部の当たり判定処理から確認するための公開関数

	// 現在の一撃で、ダメージ・回避の判定を済ませたか
	bool comboContactResolved_ = false;

	//今のボスの状態
	std::unique_ptr<IBossState> state_;
	//次のボスの状態
	std::unique_ptr<IBossState> nextState_;


	// 状態更新の外側で旧状態を終了し、新状態の開始処理を呼ぶ。
	void ApplyRequestedState();

};

