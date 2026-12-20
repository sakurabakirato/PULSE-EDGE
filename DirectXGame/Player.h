#pragma once
#include "DeathParticles.h"
#include "KamataEngine.h"
#include "MapChipField.h"
#include "Math.h"
#include "UpDate.h"
#include "ICharacter.h"
#include "IPlayerState.h"
#include <memory>
#include <algorithm>
#include <array>
#include <cassert>
#include <numbers>
class MapChipField;
using namespace KamataEngine;
class Boss;
class Player : public ICharacter
{
private:
    DeathParticles* dodgeFx_ = nullptr, * impactFx_ = nullptr;
public:
    // 攻撃判定・描画から参照する技の識別値。技の更新は状態クラスへ委譲する。
    enum class Skill
    {
        None, Rise, AirCut, Dive, Landing
    };
    void SetCombatParticles(DeathParticles* a, DeathParticles* b)
    {
        dodgeFx_ = a;
        impactFx_ = b;
    }

    //デストラクタ
    ~Player() override;
    // 左右
    enum class LRDirection
    {
        kRight,
        kLeft,
    };
    enum class PlayerState
    {
        kIdle,
        // 待機
        kRun,
        // 走行
        kJump,
        // 上昇
        kFall,
        // 落下
        kDead,
        // 死亡
    };
    // ふるまい
    // 攻撃フェーズ
    // 角 02_07スライド16枚目
    enum Corner
    {
        kRightBottom, kLeftBottom, kRightTop, kLeftTop, kNumCorner
    };
    /// <summary>
    /// 初期化
    /// </summary>
    void Initialize(Model* model_, Camera* camera_, const Vector3& position);
    /// <summary>
    /// 更新
    /// </summary>
    void Update() override;
    // 登場演出専用。キー入力や攻撃を処理せず、移動・重力・接地だけを更新。
    bool UpdateEntrance(float targetX);
    void StopEntrance();
    /// <summary>
    /// 描画
    /// </summary>
    void Draw() override;
    // GameSceneのModel::PostDraw()の直後、Sprite描画より前に呼ぶ。
    void DrawAttackEffects();
    // getter(02_06スライド11枚目で追加)
    const WorldTransform& GetWorldTransform() const
    {
        return worldTransform_;
    }

    // 02_06スライド28枚目で追加
    const Vector3& GetVelocity() const
    {
        return velocity_;
    }

    // 02_07 スライド4枚目
    void SetMapChipField(MapChipField* mapChipField)
    {
        mapChipField_ = mapChipField;
    }

    // ワールド座標を取得
    Vector3 GetWorldPosition() override;
    // AABBを取得
    AABB GetAABB() override;
    // 攻撃判定を取得
    AABB GetAttackAABB();
    // 02_10 21枚目 衝突応答
    void OnCollision(Boss* boss);
    void OnBulletCollision();
    // ボスの弾の当たり判定
    // 02_12 11枚目 デスフラグ
    bool IsDead() const override
    {
        return isDead_;
    }
    int GetHp() const
    {
        return hp_;
    }

    //攻撃中かどうかを確認する
    bool IsAttack();
    // GameSceneの攻撃判定から呼ぶ。命中済みの同じ攻撃は再適用しない。
    bool TryHitBoss(Boss* boss);
    // ボスはGameSceneが所有。ブリンクの停止位置の計算だけに参照する。
    void SetBoss(Boss* boss)
    {
        boss_ = boss;
    }

    // -------- 状態クラスから使う操作・確認関数 --------
    // 次の操作状態を予約する。実行中の状態は破棄しない。
    void RequestControlState(std::unique_ptr<IPlayerControlState> next);
    // 次の技状態を予約する。実行中の状態は破棄しない。
    void RequestSkillState(std::unique_ptr<IPlayerSkillState> next);
    // 技開始時の時間・命中記録・速度などを設定する。
    void ActivateSkill(Skill next);
    // 技を実行中か確認する。
    bool HasActiveSkill();
    // 回避中か確認する。
    bool IsDodgeActive();
    // 被弾による怯みが残っているか確認する。
    bool IsStaggerActive();
    // ブリンク直後の操作硬直が残っているか確認する。
    bool IsBlinkRecoveryActive();
    // 回避キー・再使用待ち・空中使用回数を確認する。
    bool CanStartDodge();
    // 回避開始時の時間・無敵判定・空中使用記録を設定する。
    void BeginDodge();
    // 回避中の水平速度を設定し、上下速度を止める。
    void ApplyDodgeVelocity();
    // 左右移動・二段ジャンプ・重力を既存の計算で処理する。
    void ApplyNormalMovement();
    // 硬直中の横入力を止め、小ジャンプ制御と重力は維持する。
    void ApplyLockedMovement();
    // 現在の技状態に、その技専用の速度を設定させる。
    void ApplyCurrentSkillVelocity();
    // Kキーの先行入力が残っているか確認する。
    bool IsSkillBuffered();
    // ブリンクの振り抜き後、または演出終了後なら技へ連携できる。
    bool CanChainFromBlink();
    // 接地しているか確認する。
    bool IsGrounded();
    // 現在の空中滞在中に空中斬りを使ったか確認する。
    bool HasUsedAirCut();
    // 現在の技に入ってからの秒数を返す。
    float GetSkillElapsed();
    // 技を開始する直前の向きから、攻撃方向を固定する。
    void PrepareSkillDirection();
    // 上昇斬り中の速度を更新する。
    void ApplyRiseVelocity();
    // 空中斬り中の前進と緩い下降速度を設定する。
    void ApplyAirCutVelocity();
    // 急降下中の前進と落下速度を設定する。
    void ApplyDiveVelocity();
    // 着地攻撃中の横移動を止め、空中なら下降させる。
    void ApplyLandingVelocity();
private:
    // 操作状態と技状態は別々に所有し、ジャンプ中の技を排他状態にしない。
    std::unique_ptr<IPlayerControlState> controlState_;
    std::unique_ptr<IPlayerControlState> nextControlState_;
    std::unique_ptr<IPlayerSkillState> skillState_;
    std::unique_ptr<IPlayerSkillState> nextSkillState_;
    // 状態Updateから戻った安全な位置で、予約を適用する。
    void ApplyControlState();
    void ApplySkillState();
    // 遷移したフレームも正しい速度を適用する。共通時間は二重更新しない。
    void UpdateControlState();
    // 技処理の後に、ブリンク入力を1回だけ確認する。
    void ProcessBlinkInput();
    Boss* boss_ = nullptr;
    static constexpr float kBlinkInvincibleTime = 0.25f;
    static constexpr float kJustDodgeWindow = 0.10f;
    float blinkInvincibleTimer_ = 0.0f;
    float justDodgeTimer_ = 0.0f;
    bool justDodgeSucceeded_ = false;
    bool hasEmpoweredAttack_ = false;
    bool currentAttackEmpowered_ = false;
    float dodgeFlashTimer_ = 0.0f;
    float impactTimer_ = 0.0f;
    float feedbackTime_ = 0.0f;
    Vector3 dodgeFlashPosition_
    {
    };
    Vector3 impactPosition_
    {
    };
    static constexpr int kFeedbackSegments = 24;
    std::array<WorldTransform, kFeedbackSegments * 3> feedbackTransforms_;
    std::array<ObjectColor, 3> feedbackColors_;
    void TryJustDodge();
    void UpdateCombatFeedback();
    void DrawCombatFeedback();
    float LimitMoveAgainstBoss(float move);
    // ブリンク攻撃。既存と同じ60Hz更新を前提とする。
    static constexpr float kBlinkDistance = 2.4f;
    static constexpr float kBlinkCooldown = 0.45f;
    static constexpr float kBlinkRecovery = 0.15f;
    // 攻撃の時間割（秒）。構え→振り抜き→ビーム。
    static constexpr float kWindupTime = 0.05f;
    static constexpr float kSwingTime = 0.10f;
    static constexpr float kBeamStartTime = kWindupTime + kSwingTime;
    static constexpr float kSlashDuration = 0.40f;
    static constexpr float kBeamGrowTime = 0.05f;
    static constexpr float kBeamMaxLength = 8.0f;
    static constexpr float kBeamHalfWidth = 0.30f;
    static constexpr float kSwordLength = 1.65f;
    // CreateSphereの元の半径。見た目の大きさが違う場合はここを調整。
    static constexpr float kEffectSphereRadius = 1.0f;
    static constexpr int kArcSegments = 20;
    float slashElapsed_ = 0.0f;
    bool beamSpawned_ = false;
    Vector3 gripPosition_ =
    {
    };
    Vector3 beamStart_ =
    {
    };
    float beamMaxLength_ = 0.0f;
    float beamLength_ = 0.0f;
    WorldTransform swordTransform_;
    WorldTransform beamOuter_;
    WorldTransform beamCore_;
    std::array<WorldTransform, kArcSegments> slashArc_;
    std::array<ObjectColor, kArcSegments> arcColors_;
    ObjectColor swordColor_;
    ObjectColor beamOuterColor_;
    ObjectColor beamCoreColor_;
    ObjectColor flashColor_;
    ObjectColor trailColor_;
    void UpdateSwordAndBeam();
    float GetBeamWallDistance(const Vector3& origin, float direction, float maximum, float halfHeight);
    static void SetEffectSegment(WorldTransform& transform, const Vector3& a, const Vector3& b, float halfThickness, float halfDepth);
    static constexpr int kTrailCount = 6;
    float blinkCooldownTimer_ = 0.0f;
    float blinkRecoveryTimer_ = 0.0f;
    float trailTimer_ = 0.0f;
    float attackDirection_ = 1.0f;
    bool attackHit_ = false;
    // 現在の単体ボス用。一発につき一回だけダメージ。
    Vector3 slashPosition_ =
    {
    };
    std::array<WorldTransform, kTrailCount> blinkTrails_;
    WorldTransform slashFlash_;
    void StartBlinkAttack();
    void UpdateBlinkEffects();
    // 全経路のブロック境界を調べ、壁の手前までの距離を返す。
    float GetSafeHorizontalMove(float distance, float halfWidth, float halfHeight);
    static void UpdateTransform(WorldTransform& transform);
    // ワールド変換データ
    // 当たり判定の基準。表示用の関節はこの座標を読むだけ。
    WorldTransform worldTransform_;
    static constexpr bool kDrawHumanoid = false;
    std::array<WorldTransform,10> bodyParts_;
    // 胴・頭・左右の上腕/前腕・太もも/すね
    std::array<ObjectColor,3> armor_;
    float stridePhase_=0.f, lastPoseX_=0.f;
    void UpdateHumanoidPose();
    Skill skill_ = Skill::None;
    float skillTime_ = 0, skillBuffer_ = 0, skillDir_ = 1;
    bool skillHit_ = false, airCutUsed_ = false;
    WorldTransform skillBlade_;
    WorldTransform landingWaveLeft_;
    // 着地点から左へ走る衝撃波
    ObjectColor skillColor_;
    void UpdateSkill(float dt);
    void UpdateSkillBlade();
    bool SkillPathClear(Vector3 target) const;
    // モデル
    Model* model_ = nullptr;
    Camera* camera_ = nullptr;
    Vector3 velocity_ =
    {
    };
    // 02_05 顔の向き
    LRDirection lrDirection_ = LRDirection::kRight;
    // 速度制限
    //  02_05 最高速度
    static inline const float kLimitRunSpeed = 0.20f;
    // 旋回開始時の角度
    float turnFirstRotationY_ = 0.0f;
    // 旋回タイマー
    float turnTimer_ = 0.0f;
    // 旋回時間<秒>
    static inline const float kTimeTurn = 0.3f;
    // 接地状態フラグ
    float stagger_=0.f, recoil_=0.f;
    bool onGround_ = true;
    // 現在のジャンプ回数（地上と空中で合計2回まで）
    int jumpCount_ = 0;
    // 回避ダッシュ中か
    bool isDashing_ = false;
    // ダッシュの残り時間
    float dashTimer_ = 0.0f;
    // 次にダッシュできるまでの時間
    float dashCooldownTimer_ = 0.0f;
    // 現在の滞空中にダッシュを使用したか
    bool airDashUsed_ = false;
    // ダッシュ速度
    static inline const float kDashSpeed = 0.45f;
    // ダッシュ継続時間
    static inline const float kDashDuration = 0.18f;
    // ダッシュの再使用待ち時間
    static inline const float kDashCooldown = 0.35f;
    // ジャンプ開始時の上向き速度を決める値
    // 実際に velocity_.y に入る値は、この値 / 60
    static inline const float kJumpAcceleration = 24.0f;
    // 上昇中の重力
    static inline const float kGravityAcceleration = 1.4f;
    // 落下中は重力を強めて、着地までを素早くする
    static inline const float kFallGravityMultiplier = 1.7f;
    // 最大落下速度
    static inline const float kLimitFallSpeed = 0.5f;
    // SPACEを離したときに残す上向き速度の上限
    static inline const float kJumpReleaseSpeed = 0.12f;
    // 空中で左右キーを離したときの減速量
    static inline const float kAirBrake = 0.025f;
    // 02_07 マップチップによるフィールド
    MapChipField* mapChipField_ = nullptr;
    // キャラクターの当たり判定サイズ
    static inline const float kWidth = 0.8f;
    static inline const float kHeight = 0.8f;
    // 02_07スライド34枚目
    static inline const float kBlank = 0.04f;
    // 着地時の速度減算衰率
    static inline const float kAttenuationLanding = 0.0f;
    // 微小な数値
    static inline const float kGroundSearchHeight = 0.06f;
    // 着地時の速度減衰率
    static inline const float kAttenuationWall = 0.2f;
    void InputMove();
    // マップチップとの当たり判定情報
    struct CollisionMapInfo
    {
        // 天井衝突フラグ
        bool ceiling = false;
        // 着地フラグ
        bool landing = false;
        // 壁接触フラグ
        bool hitWall = false;
        // 移動量
        Vector3 move;
    };
    // 02_07 スライド13枚目
    void CheckMapCollision(CollisionMapInfo& info);
    // 02_07 スライド14枚目
    void CheckMapCollisionUp(CollisionMapInfo& info);
    void CheckMapCollisionDown(CollisionMapInfo& info);
    void CheckMapCollisionRight(CollisionMapInfo& info);
    void CheckMapCollisionLeft(CollisionMapInfo& info);
    // 02_07 スライド17枚目
    Vector3 CornerPosition(const Vector3& center, Corner corner);
    // 設置状態の切り替え処理
    void UpdateOnGround(const CollisionMapInfo& info);
    // 壁接触している場合の処理
    void UpdateOnWall(const CollisionMapInfo& info);
    // デスフラグ
    bool isDead_ = false;
    // プレイヤーのHP
    int hp_ = 3;
    // 被弾後の無敵時間
    float invincibleTimer_ = 0.0f;
    // 攻撃エフェクトの残り表示時間
    float attackEffectTimer_ = 0.0f;
    // 攻撃エフェクトの表示時間
    static inline const float kAttackEffectDuration = 0.15f;
    // 予備動作
    static inline const uint32_t kAnticipationTime = 8;
    // 前進動作の時間
    static inline const uint32_t kActionTime = 5;
    // 余韻動作の時間
    static inline const uint32_t kRecoveryTime = 12;
    Model* modelAttack = nullptr;
    // 次の振るまいリクエスト
    // 攻撃フェーズ
};
