#define NOMINMAX
#include "Player.h"
#include "PlayerStates.h"
#include "MapChipField.h"
#include "Math.h"
#include "UpDate.h"
#include "Boss.h"
#include <algorithm>
#include <cassert>
#include <numbers>
#include <cmath>
using namespace KamataEngine;
Player::~Player()
{
    nextControlState_.reset();
    controlState_.reset();
    nextSkillState_.reset();
    skillState_.reset();
    delete modelAttack;
}

// プレイヤー・攻撃演出・操作状態・技状態を初期化する。
void Player::Initialize(Model* model, Camera* camera, const Vector3& position)
{
    assert(model);
    assert(camera);
    model_ = model;
    camera_ = camera;
    worldTransform_.Initialize();
    skillBlade_.Initialize();
    landingWaveLeft_.Initialize();
    skillColor_.Initialize();
    skill_ = Skill::None;
    skillBuffer_ = 0;
    airCutUsed_ = false;
    for(auto& part:bodyParts_)
    {
        part.Initialize();
    }
    for(auto& color:armor_)
    {
        color.Initialize();
    }
    armor_[0].SetColor(
    {
        .10f,.32f,.46f,1.f
    }
    );
    armor_[1].SetColor(
    {
        .25f,.92f,1.f,1.f
    }
    );
    armor_[2].SetColor(
    {
        .14f,.53f,.66f,1.f
    }
    );
    lastPoseX_=position.x;
    stridePhase_=0.f;
    blinkInvincibleTimer_ = justDodgeTimer_ = dodgeFlashTimer_ = impactTimer_ = feedbackTime_ = 0.0f;
    justDodgeSucceeded_ = hasEmpoweredAttack_ = currentAttackEmpowered_ = false;
    for (auto& transform : feedbackTransforms_)
    {
        transform.Initialize();
    }
    for (auto& color : feedbackColors_)
    {
        color.Initialize();
    }
    worldTransform_.translation_ = position;
    worldTransform_.rotation_.y = std::numbers::pi_v<float> / 2.0f;
    velocity_ =
    {
    };
    onGround_ = true;
    jumpCount_ = 0;
    lrDirection_ = LRDirection::kRight;
    turnTimer_ = 0.0f;
    hp_ = 3;
    isDead_ = false;
    invincibleTimer_ = 0.0f;
    blinkCooldownTimer_ = 0.0f;
    blinkRecoveryTimer_ = 0.0f;
    trailTimer_ = 0.0f;
    attackHit_ = false;
    attackDirection_ = 1.0f;
    for (auto& trail : blinkTrails_)
    {
        trail.Initialize();
    }
    swordTransform_.Initialize();
    beamOuter_.Initialize();
    beamCore_.Initialize();
    swordColor_.Initialize();
    beamOuterColor_.Initialize();
    beamCoreColor_.Initialize();
    flashColor_.Initialize();
    trailColor_.Initialize();
    for (int i = 0; i < kArcSegments; ++i)
    {
        slashArc_[i].Initialize();
        arcColors_[i].Initialize();
    }
    swordColor_.SetColor(
    {
        0.85f, 0.95f, 1.0f, 1.0f
    }
    );
    slashElapsed_ = 0.0f;
    beamSpawned_ = false;
    beamLength_ = 0.0f;
    beamMaxLength_ = 0.0f;
    slashFlash_.Initialize();
    UpdateTransform(worldTransform_);
    UpdateHumanoidPose();
    // 攻撃エフェクトには追加素材が不要な球モデルを使用
    delete modelAttack;
    modelAttack = Model::CreateSphere(8, 8);
    attackEffectTimer_ = 0.0f;
    isDashing_ = false;
    dashTimer_ = 0.0f;
    dashCooldownTimer_ = 0.0f;
    airDashUsed_ = false;
    // 再初期化でも古い状態と被弾硬直を残さない。
    stagger_ = 0.0f;
    recoil_ = 0.0f;
    nextControlState_.reset();
    nextSkillState_.reset();
    controlState_.reset();
    skillState_.reset();
    RequestControlState(std::make_unique<PlayerNormalState>());
    RequestSkillState(std::make_unique<PlayerNoSkillState>());
    ApplyControlState();
    ApplySkillState();
}

// 通常時の左右操作・二段ジャンプ・可変重力を計算する。
void Player::InputMove()
{
    // 地上・空中共通の左右操作
    if (Input::GetInstance()->PushKey(DIK_D))
    {
        // 押した瞬間に右方向の最高速度へ切り替える
        velocity_.x = kLimitRunSpeed;
        if (lrDirection_ != LRDirection::kRight)
        {
            lrDirection_ = LRDirection::kRight;
            turnFirstRotationY_ = worldTransform_.rotation_.y;
            turnTimer_ = kTimeTurn;
        }
    }
    else if (Input::GetInstance()->PushKey(DIK_A))
    {
        // 押した瞬間に左方向の最高速度へ切り替える
        velocity_.x = -kLimitRunSpeed;
        if (lrDirection_ != LRDirection::kLeft)
        {
            lrDirection_ = LRDirection::kLeft;
            turnFirstRotationY_ = worldTransform_.rotation_.y;
            turnTimer_ = kTimeTurn;
        }
    }
    else
    {
        if (onGround_)
        {
            // 地上ではすぐ停止する
            velocity_.x = 0.0f;
        }
        else
        {
            // 空中では短時間で減速する
            if (velocity_.x > 0.0f)
            {
                velocity_.x = (std::max)(velocity_.x - kAirBrake, 0.0f);
            }
            else if (velocity_.x < 0.0f)
            {
                velocity_.x = (std::min)(velocity_.x + kAirBrake, 0.0f);
            }
        }
    }

    // 今回の更新でジャンプを開始したか
    bool jumpedThisFrame = false;
    // SPACEを押した瞬間にジャンプする
    if (Input::GetInstance()->TriggerKey(DIK_SPACE) &&
    jumpCount_ < 2)
    {
        // 二段ジャンプでも上向き速度を設定し直す
        velocity_.y = kJumpAcceleration / 60.0f;
        onGround_ = false;
        ++jumpCount_;
        jumpedThisFrame = true;
    }
    if (!onGround_)
    {
        // 上昇中にSPACEを離したら、上向き速度を抑える
        // 一度弱めたあとに長押ししても、速度は戻らない
        if (!jumpedThisFrame &&
        !Input::GetInstance()->PushKey(DIK_SPACE) &&
        velocity_.y > kJumpReleaseSpeed)
        {
            velocity_.y = kJumpReleaseSpeed;
        }

        // ジャンプ開始フレームは初速をそのまま使う
        if (!jumpedThisFrame)
        {
            float gravity = kGravityAcceleration / 60.0f;
            // 落下中は重力を強める
            if (velocity_.y <= 0.0f)
            {
                gravity *= kFallGravityMultiplier;
            }
            velocity_.y -= gravity;
            // 落下速度が上がり続けないよう制限する
            velocity_.y =
            (std::max)(velocity_.y, -kLimitFallSpeed);
        }
    }
}

// 02_07 スライド13枚目
void Player::CheckMapCollision(CollisionMapInfo& info)
{
    CheckMapCollisionUp(info);
    CheckMapCollisionDown(info);
    CheckMapCollisionRight(info);
    CheckMapCollisionLeft(info);
}

// マップ衝突判定上方向
void Player::CheckMapCollisionUp(CollisionMapInfo& info)
{
    // 上昇あり？
    if (info.move.y <= 0)
    {
        return;
    }

    // 移動後の4つの角の計算
    std::array<Vector3, kNumCorner> positionsNew
    {
    };
    for (uint32_t i = 0; i < positionsNew.size(); ++i)
    {
        positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
    }
    MapChipType mapChipType;
    MapChipType mapChipTypeNext;
    // 真上の当たり判定を行う
    bool hit = false;
    // 左上点の判定
    MapChipField::IndexSet indexSet;
    indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
    mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
    mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex + 1);
    if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock)
    {
        hit = true;
    }

    // 右上点の判定
    indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
    mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
    mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex + 1);
    if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock)
    {
        hit = true;
    }

    // ブロックにヒット？
    if (hit)
    {
        // めり込みを排除する方向に移動量を設定する
        indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(0, +kHeight / 2.0f, 0));
        // 現在座標が壁の外か判定
        MapChipField::IndexSet indexSetNow;
        indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(0, +kHeight / 2.0f, 0));
        if (indexSetNow.yIndex != indexSet.yIndex)
        {
            // めり込み先ブロックの範囲矩形
            MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
            info.move.y = std::max(0.0f, rect.bottom - worldTransform_.translation_.y - (kHeight / 2.0f + kBlank));
            info.ceiling = true;
        }
    }
}

// マップ衝突判定下方向
void Player::CheckMapCollisionDown(CollisionMapInfo& info)
{
    // 下降あり？
    if (info.move.y >= 0)
    {
        return;
    }

    // 移動後の4つの角の計算
    std::array<Vector3, kNumCorner> positionsNew
    {
    };
    for (uint32_t i = 0; i < positionsNew.size(); ++i)
    {
        positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
    }
    MapChipType mapChipType;
    MapChipType mapChipTypeNext;
    // 真下の当たり判定を行う
    bool hit = false;
    // 左下点の判定
    MapChipField::IndexSet indexSet;
    indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
    mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
    mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex - 1);
    // 隣接セルがともにブロックであればヒット
    if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock)
    {
        hit = true;
    }

    // 右下点の判定
    indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
    mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
    mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex - 1);
    if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock)
    {
        hit = true;
    }

    // ブロックにヒット？
    if (hit)
    {
        // めり込みを排除する方向に移動量を設定する
        indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(0, -kHeight / 2.0f, 0));
        // 現在座標が壁の外か判定
        MapChipField::IndexSet indexSetNow;
        indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(0, -kHeight / 2.0f, 0));
        if (indexSetNow.yIndex != indexSet.yIndex)
        {
            // めり込み先ブロックの範囲矩形
            MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
            info.move.y = std::min(0.0f, rect.top - worldTransform_.translation_.y + (kHeight / 2.0f + kBlank));
            // 地面に当たったことを記録する
            info.landing = true;
        }
    }
}

void Player::UpdateOnGround(const CollisionMapInfo& info)
{
    // 自キャラが接地状態？
    if (onGround_)
    {
        // ジャンプ開始(スライド18）
        if (velocity_.y > 0.0f)
        {
            onGround_ = false;
        }
        else
        {
            // 移動後の4つの角の座標(スライド19）
            std::array<Vector3, kNumCorner> positionsNew
            {
            };
            for (uint32_t i = 0; i < positionsNew.size(); ++i)
            {
                //現在位置で接地確認する
                positionsNew[i] = CornerPosition(worldTransform_.translation_, static_cast<Corner>(i));
            }
            MapChipType mapChipType;
            // 真下の当たり判定を行う
            bool hit = false;
            // 左下点の判定
            MapChipField::IndexSet indexSet;
            indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom] + Vector3(0.0f, -kGroundSearchHeight, 0.0f));
            mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
            if (mapChipType == MapChipType::kBlock)
            {
                hit = true;
            }

            // 右下点の判定
            indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom] + Vector3(0.0f, -kGroundSearchHeight, 0.0f));
            mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
            if (mapChipType == MapChipType::kBlock)
            {
                hit = true;
            }

            // 落下開始
            if (!hit)
            {
                // 空中状態に切り替える
                onGround_ = false;
                // 足場から落ちた場合は地上ジャンプを使用済みにする
                if (jumpCount_ == 0)
                {
                    jumpCount_ = 1;
                }
            }
        }
    }
    else
    {
        // 着地フラグ
        //  接地フラグ(スライド16）
        if (info.landing)
        {
            // 接地状態に切り替える（落下を止める）
            onGround_ = true;
            // 着地したため二段ジャンプの回数を戻す
            jumpCount_ = 0;
            // 着地したため空中ダッシュを再使用可能にする
            airDashUsed_ = false;
            // 接地時にX速度を減衰
            velocity_.x *= (1.0f - kAttenuationLanding);
            // Y速度をゼロにする
            velocity_.y = 0.0f;
        }
    }
}

// 02_08スライド27枚目 壁接地中の処理
void Player::UpdateOnWall(const CollisionMapInfo& info)
{
    if (info.hitWall)
    {
        velocity_.x *= (1.0f - kAttenuationWall);
    }
}

// マップ衝突判定右方向
void Player::CheckMapCollisionRight(CollisionMapInfo& info)
{
    // 右移動あり？
    if (info.move.x <= 0)
    {
        return;
    }

    // 移動後の4つの角の計算
    std::array<Vector3, kNumCorner> positionsNew
    {
    };
    for (uint32_t i = 0; i < positionsNew.size(); ++i)
    {
        positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
    }
    MapChipType mapChipType;
    MapChipType mapChipTypeNext;
    // 右の当たり判定を行う
    bool hit = false;
    // 右上点の判定
    MapChipField::IndexSet indexSet;
    indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightTop]);
    mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
    mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex - 1, indexSet.yIndex);
    if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock)
    {
        hit = true;
    }

    // 右下点の判定
    indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kRightBottom]);
    mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
    mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex - 1, indexSet.yIndex);
    if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock)
    {
        hit = true;
    }

    // ブロックにヒット？
    if (hit)
    {
        // めり込みを排除する方向に移動量を設定する
        indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(+kWidth / 2.0f, 0, 0));
        // 現在座標が壁の外か判定
        MapChipField::IndexSet indexSetNow;
        indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(+kWidth / 2.0f, 0, 0));
        if (indexSetNow.xIndex != indexSet.xIndex)
        {
            // めり込み先ブロックの範囲矩形
            MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
            info.move.x = std::max(0.0f, rect.left - worldTransform_.translation_.x - (kWidth / 2.0f + kBlank));
            info.hitWall = true;
        }
    }
}

// マップチップ衝突判定左方向
void Player::CheckMapCollisionLeft(CollisionMapInfo& info)
{
    // 左移動あり？
    if (info.move.x >= 0)
    {
        return;
    }

    // 移動後の4つの角の計算
    std::array<Vector3, kNumCorner> positionsNew
    {
    };
    for (uint32_t i = 0; i < positionsNew.size(); ++i)
    {
        positionsNew[i] = CornerPosition(worldTransform_.translation_ + info.move, static_cast<Corner>(i));
    }
    MapChipType mapChipType;
    MapChipType mapChipTypeNext;
    // 左の当たり判定を行う
    bool hit = false;
    // 左上点の判定
    MapChipField::IndexSet indexSet;
    indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftTop]);
    mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
    mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex + 1, indexSet.yIndex);
    if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock)
    {
        hit = true;
    }

    // 左下点の判定
    indexSet = mapChipField_->GetMapChipIndexSetByPosition(positionsNew[kLeftBottom]);
    mapChipType = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex, indexSet.yIndex);
    mapChipTypeNext = mapChipField_->GetMapChipTypeByIndex(indexSet.xIndex + 1, indexSet.yIndex);
    if (mapChipType == MapChipType::kBlock && mapChipTypeNext != MapChipType::kBlock)
    {
        hit = true;
    }

    // ブロックにヒット？
    if (hit)
    {
        // めり込みを排除する方向に移動量を設定する
        indexSet = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + info.move + Vector3(-kWidth / 2.0f, 0, 0));
        // 現在座標が壁の外か判定
        MapChipField::IndexSet indexSetNow;
        indexSetNow = mapChipField_->GetMapChipIndexSetByPosition(worldTransform_.translation_ + Vector3(-kWidth / 2.0f, 0, 0));
        if (indexSetNow.xIndex != indexSet.xIndex)
        {
            // めり込み先ブロックの範囲矩形
            MapChipField::Rect rect = mapChipField_->GetRectByIndex(indexSet.xIndex, indexSet.yIndex);
            info.move.x = std::min(0.0f,rect.right - worldTransform_.translation_.x + (kWidth / 2.0f + kBlank));
            info.hitWall = true;
        }
    }
}

Vector3 Player::CornerPosition(const Vector3& center, Corner corner)
{
    Vector3 offsetTable[] =
    {
        {
            +kWidth / 2.0f, -kHeight / 2.0f, 0
        },
        //  kRightBottom
        {
            -kWidth / 2.0f, -kHeight / 2.0f, 0
        },
        //  kLeftBottom
        {
            +kWidth / 2.0f, +kHeight / 2.0f, 0
        },
        //  kRightTop
        {
            -kWidth / 2.0f, +kHeight / 2.0f, 0
        }

        //  kLeftTop
    };
    return center + offsetTable[static_cast<uint32_t>(corner)];
}

// 共通時間→技→操作→地形→描画用変換の順に更新する。
void Player::Update()
{
    ApplySkillState();
    ApplyControlState();
    if (isDead_)
    {
        UpdateControlState();
        return;
    }
    constexpr float dt = 1.0f / 60.0f;
    blinkInvincibleTimer_ = (std::max)(0.0f, blinkInvincibleTimer_ - dt);
    justDodgeTimer_ = (std::max)(0.0f, justDodgeTimer_ - dt);
    dodgeFlashTimer_ = (std::max)(0.0f, dodgeFlashTimer_ - dt);
    impactTimer_ = (std::max)(0.0f, impactTimer_ - dt);
    feedbackTime_ += dt;
    blinkCooldownTimer_ = (std::max)(0.0f, blinkCooldownTimer_ - dt);
    blinkRecoveryTimer_ = (std::max)(0.0f, blinkRecoveryTimer_ - dt);
    if (attackEffectTimer_ > 0.0f)
    {
        slashElapsed_ += dt;
        attackEffectTimer_ = (std::max)(0.0f, kSlashDuration - slashElapsed_);
    }
    trailTimer_ = (std::max)(0.0f, trailTimer_ - dt);
    // ダッシュの再使用待ち時間を減らす
    if (dashCooldownTimer_ > 0.0f)
    {
        dashCooldownTimer_ -= 1.0f / 60.0f;
        if (dashCooldownTimer_ < 0.0f)
        {
            dashCooldownTimer_ = 0.0f;
        }
    }

    // 被弾後の無敵時間を減らす
    if (invincibleTimer_ > 0.0f)
    {
        invincibleTimer_ -= 1.0f / 60.0f;
        if (invincibleTimer_ < 0.0f)
        {
            invincibleTimer_ = 0.0f;
        }
    }

    // 移動入力(02_07 スライド10枚目)
    stagger_=(std::max)(0.f,stagger_-dt);
    UpdateSkill(dt);
    ProcessBlinkInput();
    UpdateControlState();
    // 移動入力
    // 衝突情報を初期化
    CollisionMapInfo collisionMapInfo =
    {
    };
    collisionMapInfo.move = velocity_;
    if (blinkInvincibleTimer_ > 0.0f)
    {
        collisionMapInfo.move.x = LimitMoveAgainstBoss(collisionMapInfo.move.x);
    }

    // 移動量に速度の値をコピー
    //  マップ衝突チェック(02_07 スライド13枚目)
    if(stagger_>0.f)
    {
        collisionMapInfo.move.x=recoil_*(std::max)(0.f,(stagger_-.22f)/.24f)*.09f;
    }
    CheckMapCollision(collisionMapInfo);
    // 移動(02_07 スライド36枚目)
    worldTransform_.translation_ += collisionMapInfo.move;
    // 天井接触による落下開始(02_07 スライド38枚目)
    if (collisionMapInfo.ceiling)
    {
        velocity_.y = 0;
    }

    // 02_08 スライド27枚目 壁接触している場合の処理
    UpdateOnWall(collisionMapInfo);
    // 接地判定
    UpdateOnGround(collisionMapInfo);
    if(onGround_)
    {
        airCutUsed_ = false;
        if (skillState_)
        {
            skillState_->OnGroundContact(*this);
        }
    }
    ApplySkillState();
    if (skill_ != Skill::None)
    {
        UpdateSkillBlade();
    }

    // ダッシュ時間を減らす
    if (isDashing_)
    {
        dashTimer_ -= 1.0f / 60.0f;
        // ダッシュ中は横長にして速度感を出す
        worldTransform_.scale_ =
        {
            1.35f,
            0.75f,
            1.0f
        };
        if (dashTimer_ <= 0.0f)
        {
            dashTimer_ = 0.0f;
            isDashing_ = false;
        }
    }
    else
    {
        worldTransform_.scale_ =
        {
            1.0f,
            1.0f,
            1.0f
        };
    }
    worldTransform_.rotation_.z=stagger_>0.f ? -recoil_*.65f*(std::min)(1.f,stagger_/.22f) : 0.f;
    // 旋回制御
    if (turnTimer_ > 0.0f)
    {
        // タイマーを進める
        turnTimer_ = std::max(turnTimer_ - (1.0f / 60.0f), 0.0f);
        float destinationRotationYTable[] =
        {
            std::numbers::pi_v<float> / 2.0f, std::numbers::pi_v<float> * 3.0f / 2.0f
        };
        float destinationRotationY = destinationRotationYTable[static_cast<uint32_t>(lrDirection_)];
        worldTransform_.rotation_.y = EaseInOut(destinationRotationY, turnFirstRotationY_, turnTimer_ / kTimeTurn);
    }
    UpdateTransform(worldTransform_);
    UpdateHumanoidPose();
    UpdateBlinkEffects();
    UpdateCombatFeedback();
}

// 死亡・無敵点滅を考慮して本体または人型パーツを描画する。
void Player::Draw()
{
    if (isDead_)
    {
        return;
    }

    // 剣の本体は通常描画。光・残像はDrawAttackEffectsで描く。
    if (attackEffectTimer_ > 0.0f && slashElapsed_ < kBeamStartTime + 0.05f)
    {
        modelAttack->Draw(swordTransform_, *camera_, &swordColor_);
    }

    // 無敵時間中はプレイヤーを点滅させる
    if (invincibleTimer_ > 0.0f)
    {
        if (static_cast<int>(invincibleTimer_ * 20.0f) % 2 == 0)
        {
            return;
        }
    }
    if(kDrawHumanoid)
    {
        for(size_t i=0;i<bodyParts_.size();++i)
        {
            modelAttack->Draw(bodyParts_[i],*camera_,&armor_[i==1?1:(i%2==0?0:2)]);
        }
    }
    else
    {
        model_->Draw(worldTransform_, *camera_);
    }
}

// 02_10 10枚目
Vector3 Player::GetWorldPosition()
{
    Vector3 worldPos
    {
    };
    // ワールド行列の平行移動成分を取得（ワールド座標）
    worldPos.x = worldTransform_.matWorld_.m[3][0];
    worldPos.y = worldTransform_.matWorld_.m[3][1];
    worldPos.z = worldTransform_.matWorld_.m[3][2];
    return worldPos;
}

// 02_10 14枚目
AABB Player::GetAABB()
{
    Vector3 worldPos = GetWorldPosition();
    AABB aabb
    {
    };
    aabb.min =
    {
        worldPos.x - kWidth / 2.0f, worldPos.y - kHeight / 2.0f, worldPos.z - kWidth / 2.0f
    };
    aabb.max =
    {
        worldPos.x + kWidth / 2.0f, worldPos.y + kHeight / 2.0f, worldPos.z + kWidth / 2.0f
    };
    return aabb;
}

AABB Player::GetAttackAABB()
{
    if(skill_!=Skill::None)
    {
        const auto p=worldTransform_.translation_;
        float x=p.x+(skill_==Skill::Landing?0.f:skillDir_*.62f);
        float y=p.y+(skill_==Skill::Rise?.28f:0.f);
        float w=skill_==Skill::Landing?1.9f:1.f;
        float h=skill_==Skill::Rise?1.25f:.6f;
        return
        {
            {
                x-w,y-h,p.z-.5f
            },
            {
                x+w,y+h,p.z+.5f
            }
        };
    }

    // 斬撃の近接判定。ビームにはダメージ判定を付けない。
    return
    {
        {
            slashPosition_.x - 0.75f, slashPosition_.y - 0.5f, slashPosition_.z - 0.5f
        },
        {
            slashPosition_.x + 0.75f, slashPosition_.y + 0.5f, slashPosition_.z + 0.5f
        }
    };
}

// 現在の攻撃が命中可能な時間帯か、すでに命中済みかを確認する。
bool Player::IsAttack()
{
    if(skill_!=Skill::None)
    {
        return !isDead_ && !skillHit_ && skill_!=Skill::Dive;
    }
    return !isDead_ && !attackHit_ &&
    attackEffectTimer_ > 0.0f && slashElapsed_ >= kWindupTime && slashElapsed_ < kBeamStartTime;
}

bool Player::TryHitBoss(Boss* boss)
{
    if (!boss || boss->IsDead() || !IsAttack())
    {
        return false;
    }
    const AABB attack = GetAttackAABB();
    const AABB target = boss->GetAABB();
    const bool hit = attack.min.x <= target.max.x && attack.max.x >= target.min.x &&
    attack.min.y <= target.max.y && attack.max.y >= target.min.y &&
    attack.min.z <= target.max.z && attack.max.z >= target.min.z;
    if (!hit)
    {
        return false;
    }
    if (skill_ != Skill::None)
    {
        skillHit_ = true;
        // 同じ一撃で何度もダメージや火花を発生させない
        const bool isLanding = (skill_ == Skill::Landing);
        const int hpBefore = boss->GetHp();
        boss->OnDamage(isLanding ? 2 : 1, false);
        if (isLanding && impactFx_ && boss->GetHp() < hpBefore)
        {
            // ボスの中心ではなく、プレイヤー側の輪郭から火花を出す。
            const Vector3 p = worldTransform_.translation_;
            const float centerX = (target.min.x + target.max.x) * 0.5f;
            const bool playerIsLeft = (p.x < centerX);
            const Vector3 contact =
            {
                playerIsLeft ? target.min.x : target.max.x,
                (std::clamp)(p.y, target.min.y, target.max.y),
                target.min.z
            };
            impactFx_->Emit(DeathParticles::Effect::Impact, contact, playerIsLeft ? -1.0f : 1.0f);
        }
        return true;
    }
    const float targetNear = attackDirection_ > 0.0f ? target.min.x : target.max.x;
    const float needed = (std::max)(0.0f, (targetNear - gripPosition_.x) * attackDirection_);
    if (GetBeamWallDistance(gripPosition_, attackDirection_, needed, 0.05f) + 0.001f < needed)
    {
        return false;
    }
    attackHit_ = true;
    const Vector3 hitPosition = boss->GetWorldPosition();
    boss->OnDamage(currentAttackEmpowered_ ? 2 : 1, currentAttackEmpowered_);
    if (currentAttackEmpowered_)
    {
        impactPosition_ = hitPosition;
        if (impactFx_)
        {
            impactFx_->Emit(DeathParticles::Effect::Impact, hitPosition, attackDirection_);
        }
        impactTimer_ = 0.22f;
        UpdateCombatFeedback();
    }
    return true;
}

void Player::OnCollision(Boss* boss)
{
    if (!boss)
    {
        return;
    }

    // ボス本体との接触も弾と同じダメージ
    OnBulletCollision();
}

// 無敵と回避を判定し、被弾時は技を止めて怯みまたは死亡へ進める。
void Player::OnBulletCollision()
{
    // ブリンクや被弾無敵による回避では強化を獲得しない。
    if (isDead_)
    {
        return;
    }
    if (blinkInvincibleTimer_ > 0.0f || blinkRecoveryTimer_ > 0.0f)
    {
        return;
    }
    if (isDashing_)
    {
        if (invincibleTimer_ <= 0.0f)
        {
            TryJustDodge();
        }
        return;
    }
    if (invincibleTimer_ > 0.0f)
    {
        return;
    }
    hp_ -= 1;
    skill_ = Skill::None;
    skillBuffer_ = 0.0f;
    RequestSkillState(std::make_unique<PlayerNoSkillState>());
    if(hp_>0)
    {
        stagger_ = .46f;
        recoil_ = (boss_ && boss_->GetWorldPosition().x > worldTransform_.translation_.x) ? -1.f : 1.f;
        attackEffectTimer_ = 0.f;
    }
    invincibleTimer_ = 1.0f;
    if (hp_ <= 0)
    {
        hp_ = 0;
        isDead_ = true;
    }
}

// 未初期化のUpDateポインタを経由せず、既存Math関数で行列を更新する。
void Player::UpdateTransform(WorldTransform& transform)
{
    transform.matWorld_ = MakeAffineMatrix(transform.scale_, transform.rotation_, transform.translation_);
    transform.TransferMatrix();
}

float Player::GetSafeHorizontalMove(float distance, float halfWidth, float halfHeight)
{
    if (!mapChipField_)
    {
        return 0.0f;
    }
    const Vector3 p = worldTransform_.translation_;
    float allowed = distance;
    // 端点だけでなく経路全体を見るので、薄い壁も飛び越えない。
    for (uint32_t y = 0; y < mapChipField_->GetNumBlockVirtical(); ++y)
    {
        for (uint32_t x = 0; x < mapChipField_->GetNumBlockHorizontal(); ++x)
        {
            if (mapChipField_->GetMapChipTypeByIndex(x, y) != MapChipType::kBlock)
            {
                continue;
            }
            const auto rect = mapChipField_->GetRectByIndex(x, y);
            if (p.y + halfHeight <= rect.bottom || p.y - halfHeight >= rect.top)
            {
                continue;
            }
            if (distance > 0.0f && rect.right > p.x - halfWidth)
            {
                const float gap = rect.left - (p.x + halfWidth) - kBlank;
                allowed = (std::min)(allowed, (std::max)(0.0f, gap));
            }
            else if (distance < 0.0f && rect.left < p.x + halfWidth)
            {
                const float gap = rect.right - (p.x - halfWidth) + kBlank;
                allowed = (std::max)(allowed, (std::min)(0.0f, gap));
            }
        }
    }
    return allowed;
}

void Player::StartBlinkAttack()
{
    blinkInvincibleTimer_ = kBlinkInvincibleTime;
    currentAttackEmpowered_ = hasEmpoweredAttack_;
    hasEmpoweredAttack_ = false;
    const Vector3 start = worldTransform_.translation_;
    attackDirection_ = lrDirection_ == LRDirection::kRight ? 1.0f : -1.0f;
    worldTransform_.rotation_.y = attackDirection_ > 0.0f ?
    std::numbers::pi_v<float> / 2.0f : std::numbers::pi_v<float> * 1.5f;
    turnTimer_ = 0.0f;
    const float move = LimitMoveAgainstBoss(GetSafeHorizontalMove(attackDirection_ * kBlinkDistance, kWidth / 2.0f, kHeight / 2.0f));
    worldTransform_.translation_.x += move;
    // 残像は固有のWorldTransformを持ち、移動経路に固定する。
    for (int i = 0; i < kTrailCount; ++i)
    {
        auto& trail = blinkTrails_[i];
        trail.translation_ = start;
        trail.translation_.x += move * static_cast<float>(i) / kTrailCount;
        trail.rotation_ = worldTransform_.rotation_;
    }
    trailTimer_ = std::abs(move) > 0.01f ? kSlashDuration : 0.0f;
    blinkCooldownTimer_ = kBlinkCooldown;
    blinkRecoveryTimer_ = kBlinkRecovery;
    attackEffectTimer_ = kSlashDuration;
    slashElapsed_ = 0.0f;
    beamSpawned_ = false;
    beamLength_ = 0.0f;
    beamMaxLength_ = 0.0f;
    attackHit_ = false;
    velocity_.x = 0.0f;
    // 上昇速度と二段ジャンプ回数は維持する。
    slashPosition_ = worldTransform_.translation_;
    slashPosition_.x += attackDirection_ * 0.9f;
    CollisionMapInfo info
    {
    };
    UpdateOnGround(info);
}

void Player::UpdateBlinkEffects()
{
    if (trailTimer_ > 0.0f)
    {
        const float life = trailTimer_ / kSlashDuration;
        for (int i = 0; i < kTrailCount; ++i)
        {
            // 半透明機能を使わず、小さくして消す残像。
            const float size = life * (0.3f + 0.09f * i);
            blinkTrails_[i].scale_ =
            {
                size, size, size
            };
            UpdateTransform(blinkTrails_[i]);
        }
    }
    trailColor_.SetColor(
    {
        0.1f, 0.65f, 1.0f, 0.35f * trailTimer_ / kSlashDuration
    }
    );
    UpdateSwordAndBeam();
}

// aからbへ伸びる細長い球。中心の移動と回転を同時に設定する。
void Player::SetEffectSegment(WorldTransform& transform, const Vector3& a, const Vector3& b, float halfThickness, float halfDepth)
{
    const float dx = b.x - a.x;
    const float dy = b.y - a.y;
    const float length = std::sqrt(dx * dx + dy * dy);
    transform.translation_ =
    {
        (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, (a.z + b.z) * 0.5f
    };
    transform.rotation_ =
    {
        0.0f, 0.0f, std::atan2(dy, dx)
    };
    transform.scale_ =
    {
        (std::max)(length * 0.5f, 0.001f) / kEffectSphereRadius,
        (std::max)(halfThickness, 0.001f) / kEffectSphereRadius,
        (std::max)(halfDepth, 0.001f) / kEffectSphereRadius
    };
    UpdateTransform(transform);
}

float Player::GetBeamWallDistance(const Vector3& origin, float direction, float maximum, float halfHeight)
{
    if (!mapChipField_)
    {
        return 0.0f;
    }

    float length = maximum;
    for (uint32_t y = 0; y < mapChipField_->GetNumBlockVirtical(); ++y)
    {
        for (uint32_t x = 0; x < mapChipField_->GetNumBlockHorizontal(); ++x)
        {
            if (mapChipField_->GetMapChipTypeByIndex(x, y) != MapChipType::kBlock)
            {
                continue;
            }
            const auto rect = mapChipField_->GetRectByIndex(x, y);
            if (origin.y + halfHeight <= rect.bottom || origin.y - halfHeight >= rect.top)
            {
                continue;
            }
            if (direction > 0.0f && rect.right > origin.x)
            {
                length = (std::min)(length, (std::max)(0.0f, rect.left - origin.x - kBlank));
            }
            else if (direction < 0.0f && rect.left < origin.x)
            {
                length = (std::min)(length, (std::max)(0.0f, origin.x - rect.right - kBlank));
            }
        }
    }
    return length;
}

void Player::UpdateSwordAndBeam()
{
    swordColor_.SetColor(currentAttackEmpowered_ ?
    Vector4
    {
        1.0f, 0.85f, 0.25f, 1.0f
    }
    : Vector4
    {
        0.85f, 0.95f, 1.0f, 1.0f
    }
    );
    const float effectWidth = currentAttackEmpowered_ ? 1.5f : 1.0f;
    if (attackEffectTimer_ <= 0.0f)
    {
        return;
    }

    // 剣を持つ仮の位置。腕のボーンではなく自機座標を基準にする。
    // 振り抜くまでは自機に追従し、ビーム発射後はその位置に固定。
    if (!beamSpawned_)
    {
        gripPosition_ = worldTransform_.translation_;
        gripPosition_.y += 0.15f;
        slashPosition_ = gripPosition_;
        slashPosition_.x += attackDirection_ * 0.9f;
    }
    const float pi = std::numbers::pi_v<float>;
    float angle;
    float swing = 0.0f;
    if (slashElapsed_ < kWindupTime)
    {
        const float t = slashElapsed_ / kWindupTime;
        angle = 0.8f + (2.1f - 0.8f) * t;
    }
    else
    {
        swing = (std::clamp)((slashElapsed_ - kWindupTime) / kSwingTime, 0.0f, 1.0f);
        // 最初に速く振り抜き、最後に減速する。
        const float eased = 1.0f - (1.0f - swing) * (1.0f - swing);
        angle = 2.1f + (-1.0f - 2.1f) * eased;
    }
    const float worldAngle = attackDirection_ > 0.0f ? angle : pi - angle;
    const Vector3 tip =
    {
        gripPosition_.x + std::cos(worldAngle) * kSwordLength,
        gripPosition_.y + std::sin(worldAngle) * kSwordLength, gripPosition_.z
    };
    SetEffectSegment(swordTransform_, gripPosition_, tip, 0.055f, 0.035f);
    // 細長い球20本を弧に沿って並べて、斬撃の帯を作る。
    // 各区間は別のWorldTransformとObjectColorを持つ。
    const float swept = (std::max)(0.0f, 2.1f - angle);
    const float tailAngle = angle + (std::min)(swept, 1.8f);
    const float fade = 1.0f - (std::clamp)((slashElapsed_ - kBeamStartTime) / 0.10f, 0.0f, 1.0f);
    for (int i = 0; i < kArcSegments; ++i)
    {
        const float t0 = static_cast<float>(i) / kArcSegments;
        const float t1 = static_cast<float>(i + 1) / kArcSegments;
        float a0 = tailAngle + (angle - tailAngle) * t0;
        float a1 = tailAngle + (angle - tailAngle) * t1;
        if (attackDirection_ < 0.0f)
        {
            a0 = pi - a0;
            a1 = pi - a1;
        }
        const float radius = kSwordLength * 0.9f;
        Vector3 a =
        {
            gripPosition_.x + std::cos(a0) * radius, gripPosition_.y + std::sin(a0) * radius, gripPosition_.z
        };
        Vector3 b =
        {
            gripPosition_.x + std::cos(a1) * radius, gripPosition_.y + std::sin(a1) * radius, gripPosition_.z
        };
        SetEffectSegment(slashArc_[i], a, b, (0.02f + 0.18f * t1) * fade * effectWidth, 0.025f);
        arcColors_[i].SetColor(currentAttackEmpowered_ ?
        Vector4
        {
            1.0f, 0.55f + 0.4f * t1, 0.15f, fade * t1
        }
        :
        Vector4
        {
            0.08f + 0.6f * t1, 0.65f + 0.35f * t1, 1.0f, fade * t1
        }
        );
    }

    // >=で境界を判定する。秒数の完全一致には依存しない。
    if (!beamSpawned_ && slashElapsed_ >= kBeamStartTime)
    {
        beamSpawned_ = true;
        beamStart_ = gripPosition_;
        // 始点を壁の向こうへ置かない。始点から経路全体を確認。
        beamMaxLength_ = GetBeamWallDistance(beamStart_, attackDirection_, kBeamMaxLength, kBeamHalfWidth);
    }
    if (beamSpawned_)
    {
        const float age = slashElapsed_ - kBeamStartTime;
        const float grow = (std::clamp)(age / kBeamGrowTime, 0.0f, 1.0f);
        beamLength_ = beamMaxLength_ * (1.0f - (1.0f - grow) * (1.0f - grow));
        const float life = 1.0f - (std::clamp)((age - kBeamGrowTime) /
        (kSlashDuration - kBeamStartTime - kBeamGrowTime), 0.0f, 1.0f);
        const Vector3 end =
        {
            beamStart_.x + attackDirection_ * beamLength_, beamStart_.y, beamStart_.z
        };
        SetEffectSegment(beamOuter_, beamStart_, end, kBeamHalfWidth * life * effectWidth, 0.025f);
        SetEffectSegment(beamCore_, beamStart_, end, kBeamHalfWidth * 0.24f * life, 0.025f);
        beamOuterColor_.SetColor(currentAttackEmpowered_ ?
        Vector4
        {
            1.0f, 0.55f, 0.05f, 0.85f * life
        }
        : Vector4
        {
            0.0f, 0.5f, 1.0f, 0.7f * life
        }
        );
        beamCoreColor_.SetColor(
        {
            0.8f, 1.0f, 1.0f, life
        }
        );
        slashFlash_.translation_ = beamStart_;
        slashFlash_.scale_ =
        {
            0.25f + age * 2.0f, 0.25f + age * 2.0f, 0.04f
        };
        UpdateTransform(slashFlash_);
        flashColor_.SetColor(
        {
            0.6f, 0.95f, 1.0f, (std::max)(0.0f, 1.0f - age / 0.07f)
        }
        );
    }
}

void Player::DrawAttackEffects()
{
    DrawCombatFeedback();
    if (!isDead_ && skill_ != Skill::None)
    {
        Model::PreDraw(Model::CullingMode::kBack, Model::BlendMode::kNormal, Model::DepthTestMode::kReadOnly);
        modelAttack->Draw(skillBlade_, *camera_, &skillColor_);
        if (skill_ == Skill::Landing)
        {
            modelAttack->Draw(landingWaveLeft_, *camera_, &skillColor_);
        }
        Model::PostDraw();
    }

    // 外側でModel::PostDraw()を済ませてから呼ぶ。ここで描画を開始・終了する。
    if (isDead_ || (attackEffectTimer_ <= 0.0f && trailTimer_ <= 0.0f))
    {
        return;
    }

    // 青い外側は通常α合成。白背景でも色を残す。深度には書き込まない。
    Model::PreDraw(Model::CullingMode::kBack, Model::BlendMode::kNormal, Model::DepthTestMode::kReadOnly);
    if (trailTimer_ > 0.0f)
    {
        for (auto& trail : blinkTrails_)
        {
            model_->Draw(trail, *camera_, &trailColor_);
        }
    }
    if (attackEffectTimer_ > 0.0f)
    {
        if (slashElapsed_ >= kWindupTime && slashElapsed_ < kBeamStartTime + 0.10f)
        {
            for (int i = 0; i < kArcSegments; ++i)
            {
                modelAttack->Draw(slashArc_[i], *camera_, &arcColors_[i]);
            }
        }
        if (beamSpawned_ && beamLength_ > 0.001f)
        {
            modelAttack->Draw(beamOuter_, *camera_, &beamOuterColor_);
        }
    }
    Model::PostDraw();
    // 中心の白い線と発射光を加算で重ねる（ブルームではない）。
    if (attackEffectTimer_ > 0.0f && beamSpawned_ && beamLength_ > 0.001f)
    {
        Model::PreDraw(Model::CullingMode::kBack, Model::BlendMode::kAdd, Model::DepthTestMode::kReadOnly);
        modelAttack->Draw(beamCore_, *camera_, &beamCoreColor_);
        if (slashElapsed_ < kBeamStartTime + 0.07f)
        {
            modelAttack->Draw(slashFlash_, *camera_, &flashColor_);
        }
        Model::PostDraw();
    }
}

// GameSceneの登場演出専用に、入力を受けずに目標位置へ歩く。
bool Player::UpdateEntrance(float targetX)
{
    const float remaining = targetX - worldTransform_.translation_.x;
    velocity_.x = (std::clamp)(remaining, -0.08f, 0.08f);
    if (std::abs(velocity_.x) > 0.001f)
    {
        lrDirection_ = velocity_.x > 0.0f ? LRDirection::kRight : LRDirection::kLeft;
        worldTransform_.rotation_.y = velocity_.x > 0.0f ?
        std::numbers::pi_v<float> / 2.0f : std::numbers::pi_v<float> * 1.5f;
    }
    if (!onGround_)
    {
        velocity_.y = (std::max)(velocity_.y - kGravityAcceleration / 60.0f, -kLimitFallSpeed);
    }
    CollisionMapInfo info
    {
    };
    info.move = velocity_;
    CheckMapCollision(info);
    worldTransform_.translation_ += info.move;
    if (info.ceiling)
    {
        velocity_.y = 0.0f;
    }
    UpdateOnWall(info);
    UpdateOnGround(info);
    UpdateTransform(worldTransform_);
    UpdateHumanoidPose();
    return std::abs(targetX - worldTransform_.translation_.x) < 0.01f && onGround_;
}

// 登場演出の移動を止め、行列と姿勢を更新する。
void Player::StopEntrance()
{
    velocity_ =
    {
    };
    turnTimer_ = 0.0f;
    UpdateTransform(worldTransform_);
    UpdateHumanoidPose();
}

// ボスと高さ・奥行きが重なる場合だけ、手前に停止する。
// 最初から重なっている場合は、離れる方向への移動は許可する。
float Player::LimitMoveAgainstBoss(float move)
{
    if (!boss_ || boss_->IsDead() || move == 0.0f)
    {
        return move;
    }
    const AABB b = boss_->GetAABB();
    const Vector3 p = worldTransform_.translation_;
    if (p.y + kHeight * 0.5f <= b.min.y || p.y - kHeight * 0.5f >= b.max.y ||
    p.z + kWidth * 0.5f <= b.min.z || p.z - kWidth * 0.5f >= b.max.z)
    {
        return move;
    }
    const float center = (b.min.x + b.max.x) * 0.5f;
    if (move > 0.0f && p.x < center)
    {
        return (std::min)(move, (std::max)(0.0f, b.min.x - kWidth * 0.5f - 0.08f - p.x));
    }
    if (move < 0.0f && p.x > center)
    {
        return (std::max)(move, (std::min)(0.0f, b.max.x + kWidth * 0.5f + 0.08f - p.x));
    }
    return move;
}

void Player::TryJustDodge()
{
    if (justDodgeTimer_ <= 0.00001f || justDodgeSucceeded_)
    {
        return;
    }
    justDodgeSucceeded_ = true;
    hasEmpoweredAttack_ = true;
    // 蓄積せず、次の1回だけ
    dodgeFlashTimer_ = 0.28f;
    dodgeFlashPosition_ = worldTransform_.translation_;
    if (dodgeFx_)
    {
        dodgeFx_->Emit(DeathParticles::Effect::Dodge, dodgeFlashPosition_, lrDirection_ == LRDirection::kRight ? 1.f : -1.f);
    }
    UpdateCombatFeedback();
}

void Player::UpdateCombatFeedback()
{
    // 0:成功時の拡大リング、1:強化保持リング、2:命中リング
    for (int ring = 0; ring < 3; ++ring)
    {
        Vector3 center = worldTransform_.translation_;
        float radius = 0.62f + 0.05f * std::sin(feedbackTime_ * 8.0f);
        float alpha = hasEmpoweredAttack_ ? 0.9f : 0.0f;
        if (ring == 0)
        {
            center = dodgeFlashPosition_;
            const float life = dodgeFlashTimer_ / 0.28f;
            radius = 0.35f + (1.0f - life) * 1.3f;
            alpha = life;
        }
        if (ring == 2)
        {
            center = impactPosition_;
            const float life = impactTimer_ / 0.22f;
            radius = 0.2f + (1.0f - life) * 1.1f;
            alpha = life;
        }
        center.z -= 0.25f;
        feedbackColors_[ring].SetColor(ring == 0 ? Vector4
        {
            0.2f, 1.0f, 1.0f, alpha
        }
        : Vector4
        {
            1.0f, 0.7f, 0.1f, alpha
        }
        );
        for (int i = 0; i < kFeedbackSegments; ++i)
        {
            const float a = 2.0f * std::numbers::pi_v<float> * i / kFeedbackSegments;
            const float b = 2.0f * std::numbers::pi_v<float> * (i + 1) / kFeedbackSegments;
            SetEffectSegment(feedbackTransforms_[ring * kFeedbackSegments + i],
            {
                center.x + std::cos(a) * radius, center.y + std::sin(a) * radius, center.z
            },
            {
                center.x + std::cos(b) * radius, center.y + std::sin(b) * radius, center.z
            },
            ring == 2 ? 0.075f : 0.035f, 0.025f);
        }
    }
}

void Player::DrawCombatFeedback()
{
    if (isDead_ || (!hasEmpoweredAttack_ && dodgeFlashTimer_ <= 0.0f && impactTimer_ <= 0.0f))
    {
        return;
    }
    Model::PreDraw(Model::CullingMode::kBack, Model::BlendMode::kNormal, Model::DepthTestMode::kReadOnly);
    for (int ring = 0; ring < 3; ++ring)
    {
        if ((ring == 0 && dodgeFlashTimer_ <= 0.0f) ||
        (ring == 1 && !hasEmpoweredAttack_) || (ring == 2 && impactTimer_ <= 0.0f))
        {
            continue;
        }
        for (int i = 0; i < kFeedbackSegments; ++i)
        {
            modelAttack->Draw(feedbackTransforms_[ring * kFeedbackSegments + i], *camera_, &feedbackColors_[ring]);
        }
    }
    Model::PostDraw();
}

// XY面の関節を親から順に求める。描画専用で、衝突用の姿勢には書き戻さない。
// 地上・空中・回避・技の識別情報から人型の関節姿勢を計算する。
void Player::UpdateHumanoidPose()
{
    const auto root = worldTransform_.translation_;
    const float dx = root.x - lastPoseX_;
    lastPoseX_ = root.x;
    const float face = lrDirection_ == LRDirection::kRight ? 1.f : -1.f;
    const float speed = (std::min)(1.f, std::abs(dx) / .12f);
    if (onGround_ && !isDashing_)
    {
        stridePhase_ += (std::min)(.22f, std::abs(dx)) * 9.f;
    }
    const float walk = onGround_ ? std::sin(stridePhase_) * speed : 0.f;
    // 開始直後に腰を落とし、後半は元の高さへ戻す。
    float dodge = 0.f;
    if (isDashing_)
    {
        const float u = (std::clamp)(1.f - dashTimer_ / kDashDuration, 0.f, 1.f);
        dodge = (std::min)(1.f, .45f + 5.f * u) * (std::min)(1.f, (1.f - u) * 3.f);
    }

    Vector3 hip = root;
    hip.y -= .075f + .105f * dodge;
    // angle=0 は真下。親関節から見た角度と長さで子関節を配置する。
    auto end = [](Vector3 p, float angle, float length)
    {
        p.x += std::sin(angle) * length;
        p.y -= std::cos(angle) * length;
        return p;
    };
    auto segment = [&](int i, Vector3 a, Vector3 b, float thick)
    {
        auto& t = bodyParts_[i];
        float x = b.x - a.x, y = b.y - a.y;
        t.translation_ =
        {
            (a.x + b.x) * .5f,(a.y + b.y) * .5f,(a.z + b.z) * .5f
        };
        t.rotation_ =
        {
            0,0,std::atan2(y,x)
        };
        t.scale_ =
        {
            std::sqrt(x * x + y * y) * .54f,thick,thick
        };
        UpdateTransform(t);
    };
    const float lean = face * (.12f * speed + .72f * dodge) + worldTransform_.rotation_.z;
    Vector3 neck = hip;
    neck.x += .24f * std::sin(lean);
    neck.y += .24f * std::cos(lean);
    segment(0, hip, neck, .092f);
    auto& head = bodyParts_[1];
    head.translation_ = neck;
    head.translation_.y += .085f;
    head.scale_ =
    {
        .08f,.098f,.08f
    };
    head.rotation_ =
    {
        0,0,-lean
    };
    UpdateTransform(head);
    for (int side = 0; side < 2; ++side)
    {
        float sign = side == 0 ? 1.f : -1.f;
        Vector3 h = hip;
        h.z += sign * .055f;
        float thigh = face * (sign * (.66f * walk + .90f * dodge) + (onGround_ ? 0.f : .42f));
        Vector3 knee = end(h, thigh, .16f);
        Vector3 foot = end(knee, thigh - face * (.16f + .65f * dodge + (onGround_ ? 0.f : .65f)), .17f);
        segment(6 + 2 * side, h, knee, .052f);
        segment(7 + 2 * side, knee, foot, .044f);
        Vector3 shoulder = neck;
        shoulder.y -= .04f;
        shoulder.z += sign * .09f;
        float arm = -face * sign * (.72f * walk + .95f * dodge);
        if (side == 1 && skill_ != Skill::None)
        {
            arm = face * (skill_ == Skill::Rise ? 2.45f : skill_ == Skill::AirCut ? 1.55f : .38f);
        }

        Vector3 elbow = end(shoulder, arm, .125f), hand = end(elbow, arm + face * .76f, .12f);
        segment(2 + 2 * side, shoulder, elbow, .04f);
        segment(3 + 2 * side, elbow, hand, .035f);
    }
}

// 技の開始時だけ命中記録を消す。強化ブリンクのチャージは消費しない。
// 地形判定など外部イベントから技の変更を予約する。反映は呼び出し終了後に行う。
// Kの先行入力を短時間保持し、各技の後半に次の技へつなぐ。
// 技トラックを一度だけ更新する。操作トラックとは別に所有するため空中技を維持できる。
void Player::UpdateSkill(float dt)
{
    ApplySkillState();
    if (isDashing_ || stagger_ > 0.0f)
    {
        skillBuffer_ = 0.0f;
        return;
    }
    skillTime_ += dt;
    skillBuffer_ = (std::max)(0.0f, skillBuffer_ - dt);
    if (Input::GetInstance()->TriggerKey(DIK_K))
    {
        skillBuffer_ = 0.16f;
    }
    if (skillState_)
    {
        skillState_->Update(*this);
    }
    ApplySkillState();
}

// 高低差のある攻撃が床・壁越しにボスへ届かないよう、間の地形を調べる。
bool Player::SkillPathClear(Vector3 target) const
{
    const auto p = worldTransform_.translation_;
    const float dx = target.x - p.x, dy = target.y - p.y;
    const int steps = 1 + int(std::sqrt(dx * dx + dy * dy) / .1f);
    for (int i = 1; i < steps; ++i)
    {
        float t = float(i) / steps;
        auto cell = mapChipField_->GetMapChipIndexSetByPosition(
        {
            p.x + t * dx,p.y + t * dy,p.z
        }
        );
        if (mapChipField_->GetMapChipTypeByIndex(cell.xIndex, cell.yIndex) == MapChipType::kBlock)
        {
            return false;
        }
    }
    return true;
}

// 人型の手元を起点に上昇・横斬り・落下の方向を描き分ける。
void Player::UpdateSkillBlade()
{
    auto a = worldTransform_.translation_;
    a.z -= .18f;
    auto b = a;
    if (skill_ == Skill::Rise)
    {
        float t = (std::min)(1.f, skillTime_ / .18f);
        b.x += skillDir_ * (1.2f - .7f * t);
        b.y += -.45f + 1.95f * t;
    }
    if (skill_ == Skill::AirCut)
    {
        b.x += skillDir_ * 1.65f;
        b.y += .35f - 3.f * skillTime_;
    }
    if (skill_ == Skill::Dive)
    {
        b.x += skillDir_ * .38f;
        b.y -= 1.f;
    }
    if (skill_ == Skill::Landing)
    {
        // 着地攻撃の0.22秒を、0～1の進行度に変換する。
        const float t = (std::clamp)(skillTime_ / 0.22f, 0.0f, 1.0f);
        // 最初は勢いよく広がり、外側に近づくと減速する。
        const float spread = 1.0f - (1.0f - t) * (1.0f - t);
        const float tip = 0.28f + 1.62f * spread;
        // 波の先端。最大1.9
        const float tail = (std::max)(0.0f, tip - 0.55f);
        const Vector3 p = worldTransform_.translation_;
        const float y = p.y - kHeight * 0.5f + 0.08f;
        // 黒い床に埋まらない高さ
        const float z = p.z - 0.25f;
        // 先端だけ少し上げて、地面を蹴って広がる形にする。
        SetEffectSegment(skillBlade_,
        {
            p.x + tail, y, z
        },
        {
            p.x + tip, y + 0.14f, z
        }, 0.09f, 0.055f);
        SetEffectSegment(landingWaveLeft_,
        {
            p.x - tail, y, z
        },
        {
            p.x - tip, y + 0.14f, z
        }, 0.09f, 0.055f);
        skillColor_.SetColor(
        {
            1.0f, 0.45f, 0.12f, 1.0f - t
        }
        );
        return;
        // 下にある通常の剣の計算で、右側の波を上書きしない
    }
    SetEffectSegment(skillBlade_, a, b, 0.075f, 0.055f);
    skillColor_.SetColor(skill_ == Skill::Landing ? Vector4
    {
        1,0.45f,0.12f,1
    }
    : Vector4
    {
        0.55f,0.28f,1,1
    }
    );
}

// 技に入った瞬間の命中記録・時間・先行入力を初期化する。
void Player::ActivateSkill(Skill next)
{
    skill_ = next;
    // 技終了時は先行入力を残す。元コードと同じく次のフレームに利用できる。
    if (next == Skill::None)
    {
        return;
    }
    skillHit_ = false;
    skillTime_ = 0;
    skillBuffer_ = 0;
    if (next == Skill::Rise)
    {
        onGround_ = false;
        jumpCount_ = 1;
        velocity_.y = .27f;
    }
    if (next == Skill::AirCut)
    {
        airCutUsed_ = true;
        attackEffectTimer_ = 0;
        blinkRecoveryTimer_ = 0;
    }
}

// 次の操作状態を予約する。実行中の状態は破棄しない。
void Player::RequestControlState(std::unique_ptr<IPlayerControlState> next)
{
    nextControlState_ = std::move(next);
}

// 次の技状態を予約する。実行中の状態は破棄しない。
void Player::RequestSkillState(std::unique_ptr<IPlayerSkillState> next)
{
    nextSkillState_ = std::move(next);
}

// 技を実行中か確認する。
bool Player::HasActiveSkill()
{
    return skill_ != Skill::None;
}

// 回避中か確認する。
bool Player::IsDodgeActive()
{
    return isDashing_;
}

// 被弾による怯みが残っているか確認する。
bool Player::IsStaggerActive()
{
    return stagger_ > 0.0f;
}

// ブリンク直後の操作硬直が残っているか確認する。
bool Player::IsBlinkRecoveryActive()
{
    return blinkRecoveryTimer_ > 0.0f;
}

// 回避キー・再使用待ち・空中使用回数を確認する。
bool Player::CanStartDodge()
{
    return Input::GetInstance()->TriggerKey(DIK_LSHIFT) && dashCooldownTimer_ <= 0.0f && !airDashUsed_;
}

// 回避開始時の時間・無敵判定・空中使用記録を設定する。
void Player::BeginDodge()
{
    isDashing_ = true;
    dashTimer_ = kDashDuration;
    justDodgeTimer_ = kJustDodgeWindow;
    justDodgeSucceeded_ = false;
    dashCooldownTimer_ = kDashCooldown;
    if (!onGround_)
    {
        airDashUsed_ = true;
    }
}

// 回避中の水平速度を設定し、上下速度を止める。
void Player::ApplyDodgeVelocity()
{
    velocity_.x = lrDirection_ == LRDirection::kRight ? kDashSpeed : -kDashSpeed;
    velocity_.y = 0.0f;
}

// 左右移動・二段ジャンプ・重力を既存の計算で処理する。
void Player::ApplyNormalMovement()
{
    InputMove();
}

// 硬直中の横入力を止め、小ジャンプ制御と重力は維持する。
void Player::ApplyLockedMovement()
{
    // 振り抜くまで横入力を止める。重力は止めない。
    velocity_.x = 0.0f;
    if (!onGround_)
    {
        // 攻撃中もSPACEを離したときの小ジャンプ制御を維持。
        if (!Input::GetInstance()->PushKey(DIK_SPACE) && velocity_.y > kJumpReleaseSpeed)
        {
            velocity_.y = kJumpReleaseSpeed;
        }

        float gravity = kGravityAcceleration / 60.0f;
        if (velocity_.y <= 0.0f)
        {
            gravity *= kFallGravityMultiplier;
        }
        velocity_.y = (std::max)(velocity_.y - gravity, -kLimitFallSpeed);
    }
}

// 現在の技状態に、その技専用の速度を設定させる。
void Player::ApplyCurrentSkillVelocity()
{
    if (skillState_)
    {
        skillState_->ApplyVelocity(*this);
    }
}

// Kキーの先行入力が残っているか確認する。
bool Player::IsSkillBuffered()
{
    return skillBuffer_ > 0.0f;
}

// ブリンクの振り抜き後、または演出終了後なら技へ連携できる。
bool Player::CanChainFromBlink()
{
    return attackEffectTimer_ <= 0.0f || slashElapsed_ >= kBeamStartTime;
}

// 接地しているか確認する。
bool Player::IsGrounded()
{
    return onGround_;
}

// 現在の空中滞在中に空中斬りを使ったか確認する。
bool Player::HasUsedAirCut()
{
    return airCutUsed_;
}

// 現在の技に入ってからの秒数を返す。
float Player::GetSkillElapsed()
{
    return skillTime_;
}

// 技を開始する直前の向きから、攻撃方向を固定する。
void Player::PrepareSkillDirection()
{
    skillDir_ = lrDirection_ == LRDirection::kRight ? 1.0f : -1.0f;
}

// 上昇斬り中の速度を更新する。
void Player::ApplyRiseVelocity()
{
    velocity_.y -= 0.025f;
    velocity_.x = skillDir_ * 0.045f;
}

// 空中斬り中の前進と緩い下降速度を設定する。
void Player::ApplyAirCutVelocity()
{
    velocity_.y = -0.015f;
    velocity_.x = skillDir_ * 0.105f;
}

// 急降下中の前進と落下速度を設定する。
void Player::ApplyDiveVelocity()
{
    velocity_.y = -0.45f;
    velocity_.x = skillDir_ * 0.04f;
}

// 着地攻撃中の横移動を止め、空中なら下降させる。
void Player::ApplyLandingVelocity()
{
    velocity_.x = 0.0f;
    velocity_.y = onGround_ ? 0.0f : -0.15f;
}

// 現在フレームの技状態を反映してから、一度だけブリンク入力を確認する。
void Player::ProcessBlinkInput()
{
    if (skill_==Skill::None && stagger_<=0.f && Input::GetInstance()->TriggerKey(DIK_J) &&
    blinkCooldownTimer_ <= 0.0f && attackEffectTimer_ <= 0.0f && !isDashing_)
    {
        // 同時に方向キーを押した場合はその方向を優先。
        if (Input::GetInstance()->PushKey(DIK_D))
        {
            lrDirection_ = LRDirection::kRight;
        }
        else if (Input::GetInstance()->PushKey(DIK_A))
        {
            lrDirection_ = LRDirection::kLeft;
        }
        StartBlinkAttack();
    }
}

// 操作状態のUpdateが戻った後に、Exit→Enterの順で切り替える。
void Player::ApplyControlState()
{
    if (!nextControlState_)
    {
        return;
    }
    if (controlState_)
    {
        controlState_->Exit(*this);
    }
    controlState_ = std::move(nextControlState_);
    controlState_->Enter(*this);
}

// 技の更新や接地処理が終わってから、予約された技を開始する。
void Player::ApplySkillState()
{
    if (!nextSkillState_)
    {
        return;
    }
    if (skillState_)
    {
        skillState_->Exit(*this);
    }
    skillState_ = std::move(nextSkillState_);
    skillState_->Enter(*this);
}

// 状態だけが切り替わった場合、新状態で同フレームの速度を設定する。
// 時間・入力バッファ・地形判定はこのループの外で1回だけ更新する。
void Player::UpdateControlState()
{
    ApplyControlState();
    for (int transition = 0; transition < 4; ++transition)
    {
        if (!controlState_)
        {
            return;
        }
        controlState_->Update(*this);
        if (!nextControlState_)
        {
            return;
        }
        ApplyControlState();
    }
    assert(false && "操作状態が同じフレームで循環しています");
}
