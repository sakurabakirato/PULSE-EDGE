#include "Boss.h"
#include "BossStates.h"
#include <cmath>
#include <algorithm>
#include <cassert>
#include <numbers>

using namespace KamataEngine;

void Boss::Initialize(Model* model, Model* bulletModel, Camera* camera, MapChipField* mapChipField, Player* player, const Vector3& position)
{
	assert(model);
	assert(bulletModel);
	assert(player);

	for (auto& edge : outline_) 
	{ 
		edge.Initialize(); 
	}
    warpCore_.Initialize();
    rightPad_ = false;
    secondForm_ = false;
    pattern_ = 0;
    warningColor_.Initialize();
    overdrive_ = diveNext_ = false;
    model_ = model;
	camera_ = camera;
	mapChipField_ = mapChipField;
	bulletModel_ = bulletModel;
	player_ = player;

	worldTransform_.Initialize();
	renderTransform_.Initialize();
	bodyColor_.Initialize();
	empoweredHit_ = false;
	hp_ = kMaxHp;
	isDead = false;
	bullets_.Initialize(kInitialBulletCapacity);
	worldTransform_.translation_ = position;
	// 角度調整
	worldTransform_.rotation_.y = std::numbers::pi_v<float> *3.0f / 2.0f;

	velocity_ = { -kWalkSpeed, 0, 0 };

	isFacingRight_ = false;

	walkTimer = 0.0f;

	// ---- AABB 初期化 ----
	const float halfSize = 0.5f; // ボスの大きさに応じて調整
	aabb_.min = { position.x - halfSize, position.y - halfSize, position.z - halfSize };
	aabb_.max = { position.x + halfSize, position.y + halfSize, position.z + halfSize };

	// 左上の足場
	movePositions_[0] =
		mapChipField_->GetMapChipPositionByIndex(17, 10);

	// 左下の床
	movePositions_[1] =
		mapChipField_->GetMapChipPositionByIndex(10, 18);

	// 右下の床
	movePositions_[2] =
		mapChipField_->GetMapChipPositionByIndex(89, 18);

	// 右上の足場
	movePositions_[3] =
		mapChipField_->GetMapChipPositionByIndex(82, 10);

	movePositionIndex_ = 0;
	moveWaitTimer_ = 0.0f;

	attackType_ = 0;
	attackDone_ = false;

	introPoseActive_ = false;
	introPoseTime_ = 0.0f;
	introShockVisible_.fill(false);
	for (auto& transform : introShockTransforms_) 
	{ 
		transform.Initialize(); 
	}
	for (auto& color : introShockColors_) 
	{ 
		color.Initialize(); 
	}
	// 待機中も最初のフレームから正しい位置で描画する。
	UpdateIntroMatrix();
	
	dashCooldown_ = 0.0f;
	movedLast_ = false;
	shotCount_ = 0;

	isCollisionDisabled = false;

	state_.reset();
	nextState_.reset();

	ChangeAction(Action::kChoose);
	ApplyRequestedState();

	defeatVisible_ = false;

}

void Boss::Attack()
{
	Vector3 bossPosition = worldTransform_.translation_;
	Vector3 playerPosition = player_->GetWorldPosition();

	// 1. ボスを中心に円形に広がる攻撃
	if (attackType_ == 0)
	{
		// 1周あたりの弾数
		const int bulletCount = 24;

		// 円形弾を2重に発射
		const int circleCount = 2;

		for (int circle = 0; circle < circleCount; ++circle)
		{
			// 1周目は遅く、2周目は少しだけ速くする
			float bulletSpeed =
				0.07f + static_cast<float>(circle) * 0.015f;

			for (int i = 0; i < bulletCount; ++i)
			{
				float angle =
					std::numbers::pi_v<float> *2.0f *
					static_cast<float>(i) /
					static_cast<float>(bulletCount);

				// 2周目の角度を少しずらす
				if (circle == 1)
				{
					angle +=
						std::numbers::pi_v<float> /
						static_cast<float>(bulletCount);
				}

				// 待機中の弾を取得する。初期化済みの描画リソースを使い回す。
				Bullet& bullet = bullets_.Acquire();
				bullet.worldTransform.translation_ =
					bossPosition;

				bullet.worldTransform.scale_ = 
				{
					0.2f,
					0.2f,
					0.2f
				};

				bullet.velocity.x =
					std::cos(angle) * bulletSpeed;

				bullet.velocity.y =
					std::sin(angle) * bulletSpeed;

				bullet.velocity.z = 0.0f;

				bullet.homing = false;
				bullet.lifeTimer = 0.0f;
			}
		}
	}

	// 2. 複数のホーミング弾
	if (attackType_ == 1)
	{
		const int bulletCount = 5;

		// 弾ごとに発射タイミングを変える
		float launchDelays[bulletCount] = 
		{
			0.00f,
			0.12f,
			0.28f,
			0.46f,
			0.68f
		};

		// 弾ごとに左右の広がりを変える
		float sideSpeeds[bulletCount] = 
		{
			-0.07f,
			-0.035f,
			0.0f,
			0.035f,
			0.07f
		};

		// 弾ごとに上方向の速度を変える
		float upSpeeds[bulletCount] = 
		{
			0.17f,
			0.20f,
			0.18f,
			0.21f,
			0.19f
		};

		for (int i = 0; i < bulletCount; ++i)
		{
			// 待機中の弾を取得する。初期化済みの描画リソースを使い回す。
			Bullet& bullet = bullets_.Acquire();

			// ボスより少し上から発射
			bullet.worldTransform.translation_ =
				bossPosition;

			bullet.worldTransform.translation_.y += 0.6f;

			bullet.worldTransform.scale_ = 
			{
				0.45f,
				0.45f,
				0.45f
			};

			// 最初は斜め上へ飛ばす
			bullet.velocity.x = sideSpeeds[i];
			bullet.velocity.y = upSpeeds[i];
			bullet.velocity.z = 0.0f;

			bullet.launchDelay = launchDelays[i];
			bullet.lifeTimer = 0.0f;
			bullet.homing = true;
			bullet.exploding = false;
		}
	}

	// 3. プレイヤーへ向かう3列の弾
	if (attackType_ == 2)
	{
		const float bulletSpeed = 0.18f;

		Vector3 direction = {};
		direction.x = playerPosition.x - bossPosition.x;
		direction.y = playerPosition.y - bossPosition.y;

		float distance = std::sqrt(
			direction.x * direction.x +
			direction.y * direction.y);

		if (distance > 0.0f)
		{
			direction.x /= distance;
			direction.y /= distance;
		}

		// 進行方向に対して垂直な方向
		Vector3 sideDirection = {};
		sideDirection.x = -direction.y;
		sideDirection.y = direction.x;

		for (int line = -1; line <= 1; ++line)
		{
			for (int i = 0; i < 5; ++i)
			{
				// 待機中の弾を取得する。初期化済みの描画リソースを使い回す。
				Bullet& bullet = bullets_.Acquire();

				bullet.worldTransform.translation_.x =
					bossPosition.x +
					sideDirection.x *
					static_cast<float>(line) * 1.2f -
					direction.x *
					static_cast<float>(i) * 0.7f;

				bullet.worldTransform.translation_.y =
					bossPosition.y +
					sideDirection.y *
					static_cast<float>(line) * 1.2f -
					direction.y *
					static_cast<float>(i) * 0.7f;

				bullet.worldTransform.translation_.z =
					bossPosition.z;

				bullet.worldTransform.scale_ = {
					0.25f, 0.25f, 0.25f
				};

				bullet.velocity.x =
					direction.x * bulletSpeed;

				bullet.velocity.y =
					direction.y * bulletSpeed;

				bullet.velocity.z = 0.0f;

				bullet.homing = false;
				bullet.lifeTimer = 0.0f;
			}
		}
	}


}

// 行動IDに対応する状態を生成して予約する。行動の選択判断は各状態が担当する。
void Boss::ChangeAction(Action next)
{
    // 被弾処理から形態移行を予約した直後も、追加被弾を防ぐためIDを同期する。
    action_ = next;
    switch (next)
    {
    case Action::kChoose: 
		RequestState(std::make_unique<BossChooseState>()); 
		break;
    case Action::kApproach: 
		RequestState(std::make_unique<BossApproachState>()); 
		break;
    case Action::kComboReady: 
		RequestState(std::make_unique<BossComboReadyState>()); 
		break;
    case Action::kComboStrike: 
		RequestState(std::make_unique<BossComboStrikeState>()); 
		break;
    case Action::kComboGap: 
		RequestState(std::make_unique<BossComboGapState>()); 
		break;
    case Action::kRecovery: 
		RequestState(std::make_unique<BossRecoveryState>()); 
		break;
    case Action::kRetreat: 
		RequestState(std::make_unique<BossRetreatState>()); 
		break;
    case Action::kAim: 
		RequestState(std::make_unique<BossAimState>()); 
		break;
    case Action::kBurst: 
		RequestState(std::make_unique<BossBurstState>()); 
		break;
    case Action::kWarpAim: 
		RequestState(std::make_unique<BossWarpAimState>()); 
		break;
    case Action::kWarpFire: 
		RequestState(std::make_unique<BossWarpFireState>()); 
		break;
    case Action::kPhaseShift: 
		RequestState(std::make_unique<BossPhaseShiftState>()); 
		break;
    case Action::kDive: 
		RequestState(std::make_unique<BossDiveState>()); 
		break;
    case Action::kMove: 
		RequestState(std::make_unique<BossMoveState>()); 
		break;
    case Action::kShootReady: 
		RequestState(std::make_unique<BossShootReadyState>()); 
		break;
    case Action::kDashReady: 
		RequestState(std::make_unique<BossDashReadyState>()); 
		break;
    case Action::kDash: 
		RequestState(std::make_unique<BossDashState>()); 
		break;

    }
}

// 行動を二重更新せず、現在の状態のUpdateだけを1フレームに1回呼ぶ。
void Boss::UpdateAction()
{
    ApplyRequestedState();
    dashCooldown_ = (std::max)(0.0f, dashCooldown_ - kDeltaTime);
    if (state_) 
	{ 
		state_->Update(*this); 
	}
    // 実行中の状態を破棄しないよう、Updateが戻ってから遷移する。
    ApplyRequestedState();
}


void Boss::Update() 
{

	// ボス死亡後は移動と攻撃を更新しない
	if (IsDead())
	{
		return;
	}

	// 被弾演出の時間を更新
	UpdateHitReaction();

    // 現在の状態だけを更新し、予約した遷移を安全な位置で適用する。
    UpdateAction();
    if (ShowRange()) 
	{ 
		UpdateWarning(); 
	}

	// 移動結果を当たり判定用の行列へ反映
	worldTransform_.matWorld_ = MakeAffineMatrix(
		worldTransform_.scale_,
		worldTransform_.rotation_,
		worldTransform_.translation_);

	worldTransform_.TransferMatrix();

	// 被弾時の揺れなどを表示用の位置へ反映
	UpdateRenderTransform();

	// ボスの弾を更新
	for (auto bulletIterator = bullets_.begin();bulletIterator != bullets_.end();)
	{
		Bullet& bullet = *bulletIterator;

		bool releaseBullet = false;

		// まだ発射時刻になっていない
		if (bullet.launchDelay > 0.0f)
		{
			bullet.launchDelay -= 1.0f / 60.0f;

			if (bullet.launchDelay < 0.0f)
			{
				bullet.launchDelay = 0.0f;
			}

			++bulletIterator;
			continue;
		}

		// 爆発していない弾
		if (!bullet.exploding)
		{
			// 発射後0.35秒は上昇し、その後1.45秒だけ追尾
			if (bullet.homing &&
				bullet.lifeTimer >= 0.35f &&
				bullet.lifeTimer < 1.8f)
			{

				Vector3 playerPosition =
					player_->GetWorldPosition();

				Vector3 direction = {};

				direction.x =
					playerPosition.x -
					bullet.worldTransform.translation_.x;

				direction.y =
					playerPosition.y -
					bullet.worldTransform.translation_.y;

				float distance = std::sqrt(
					direction.x * direction.x +
					direction.y * direction.y);

				if (distance > 0.0f)
				{
					direction.x /= distance;
					direction.y /= distance;

					// 現在の弾速を維持
					float homingSpeed = std::sqrt(
						bullet.velocity.x *
						bullet.velocity.x +
						bullet.velocity.y *
						bullet.velocity.y);

					// 少しずつプレイヤー方向へ曲げる
					bullet.velocity.x =
						bullet.velocity.x * 0.96f +
						direction.x *
						homingSpeed * 0.04f;

					bullet.velocity.y =
						bullet.velocity.y * 0.96f +
						direction.y *
						homingSpeed * 0.04f;

					float velocityLength = std::sqrt(
						bullet.velocity.x *
						bullet.velocity.x +
						bullet.velocity.y *
						bullet.velocity.y);

					if (velocityLength > 0.0f)
					{
						bullet.velocity.x = bullet.velocity.x / velocityLength * homingSpeed;

						bullet.velocity.y = bullet.velocity.y / velocityLength * homingSpeed;
					}
				}
			}
		
			// 移動前の位置を保存
			Vector3 previousPosition = bullet.worldTransform.translation_;

			// 弾を移動
			bullet.worldTransform.translation_ += bullet.velocity;

			// ホーミング弾だけ地形との接触を確認
			if (bullet.homing)
			{
				MapChipField::IndexSet index =
					mapChipField_->
					GetMapChipIndexSetByPosition(
						bullet.worldTransform.translation_);

				MapChipType mapChipType =
					mapChipField_->
					GetMapChipTypeByIndex(
						index.xIndex,
						index.yIndex);

				// 下降中にブロックの上面へ触れた場合だけ着弾
				if (mapChipType == MapChipType::kBlock &&
					bullet.velocity.y < 0.0f)
				{
					MapChipField::Rect blockRect =
						mapChipField_->GetRectByIndex(
							index.xIndex,
							index.yIndex);

					// 横から壁へ入った場合は通過させる
					if (previousPosition.y >= blockRect.top)
					{
						// ブロックの上面へ着弾位置を合わせる
						bullet.worldTransform.translation_.y =
							blockRect.top + 0.25f;

						bullet.velocity = 
						{
							0.0f,
							0.0f,
							0.0f
						};

						// 爆発開始
						bullet.exploding = true;

						// 同じタイマーを爆発時間に再利用
						bullet.lifeTimer = 0.0f;

						bullet.worldTransform.scale_ = 
						{
							0.45f,
							0.45f,
							0.45f
						};
					}
				}
			}
		} 
        else
		{
			// 爆発中は球を大きくする
			bullet.worldTransform.scale_.x += 0.06f;
			bullet.worldTransform.scale_.y += 0.06f;
			bullet.worldTransform.scale_.z += 0.06f;
		}

		bullet.lifeTimer += 1.0f / 60.0f;

		// ワールド行列を更新
		bullet.worldTransform.matWorld_ =
			MakeAffineMatrix(
				bullet.worldTransform.scale_,
				bullet.worldTransform.rotation_,
				bullet.worldTransform.translation_);

		bullet.worldTransform.TransferMatrix();

		// 通常弾の当たり判定サイズ
		float bulletHalfSize = 0.25f;

		// 爆発中は見た目に合わせて当たり判定を拡大
		if (bullet.exploding)
		{
			bulletHalfSize =
				bullet.worldTransform.scale_.x;
		}

		AABB bulletAABB = {};

		bulletAABB.min = 
		{
			bullet.worldTransform.translation_.x -
				bulletHalfSize,
			bullet.worldTransform.translation_.y -
				bulletHalfSize,
			bullet.worldTransform.translation_.z -
				bulletHalfSize
		};

		bulletAABB.max = 
		{
			bullet.worldTransform.translation_.x +
				bulletHalfSize,
			bullet.worldTransform.translation_.y +
				bulletHalfSize,
			bullet.worldTransform.translation_.z +
				bulletHalfSize
		};

		// 弾または爆発とプレイヤーの判定
		if (IsCollision(
			bulletAABB,
			player_->GetAABB()))
		{
			player_->OnBulletCollision();
			releaseBullet = true;
		}

		if (bullet.exploding)
		{
			// 爆発は0.4秒で終了
			if (bullet.lifeTimer >= 0.4f)
			{
				releaseBullet = true;
			}
		} 
		else
		{
			// 通常状態の弾は8秒で消す
			if (bullet.lifeTimer >= 8.0f)
			{
				releaseBullet = true;
			}
		}

		// 命中・寿命切れの弾は破棄せず、待機中へ戻す。
		if (releaseBullet)
		{
			bulletIterator =
				bullets_.Release(bulletIterator);
		} 
		else
		{
			++bulletIterator;
		}
	}

}

AABB Boss::GetAABB() 
{
	Vector3 worldPos = GetWorldPosition();

	AABB aabb{};

	aabb.min = { worldPos.x - kWidth / 2.0f, worldPos.y - kHeight / 2.0f, worldPos.z - kWidth / 2.0f };
	aabb.max = { worldPos.x + kWidth / 2.0f, worldPos.y + kHeight / 2.0f, worldPos.z + kWidth / 2.0f };

	return aabb;
}

void Boss::OnDamage(int amount, bool empowered)
{
	// 0以下のダメージや、撃破後の追加ヒットは受け付けない。
	if (amount <= 0 || IsDead() || action_==Action::kPhaseShift) 
	{
		return; 
	}

	empoweredHit_ = empowered;
	if (IsVulnerable())
	{
		// HPを超える分は不要なので、上限を付けて2倍にする
		amount = static_cast<int>((std::min)(static_cast<long long>(amount) * 2, static_cast<long long>(hp_)));
	}

	if (amount >= hp_)
	{
		hp_ = 0;
        if(!secondForm_)
		{
            // 形態移行時は全弾を待機中へ戻す。確保済みの枠は残す。
            bullets_.ReleaseAll();
            hitReactionTimer_ = 0;
            BeginIntroPose(); 
			if (phaseFx_)
            {
                phaseFx_->Emit(DeathParticles::Effect::Gather, worldTransform_.translation_);
            } 
			ChangeAction(Action::kPhaseShift); 
			return;
        }
        isDead = true;
		bullets_.ReleaseAll();
	}
	else
	{
		hp_ -= amount;
		// 被弾するたびに演出を先頭から再生。行動は中断しない。
		hitReactionTimer_ = kHitReactionDuration;
	}
	// Update後に当たり判定があっても、そのフレームから色を反映する。
	UpdateRenderTransform();
}

// 次の状態を予約する。この関数の中では現在の状態を削除しない。
void Boss::RequestState(std::unique_ptr<IBossState> nextState)
{
    nextState_ = std::move(nextState);
}

// 旧状態の終了→新状態の開始の順で、予約済みの状態変更を適用する。
void Boss::ApplyRequestedState()
{
    if (!nextState_) { return; }
    if (state_) { state_->Exit(*this); }
    state_ = std::move(nextState_);
    state_->Enter(*this);
}

// 連続攻撃の一撃開始時に、判定の基準位置と命中済みフラグを初期化する。
void Boss::BeginComboStrike()
{
	previousX_ = worldTransform_.translation_.x;
	comboContactResolved_ = false;
}

// 連続攻撃の座標だけを更新する。終了時刻と次の状態は状態クラスが決める。
void Boss::MoveComboStrike(float elapsed)
{
	auto& position = worldTransform_.translation_;
	previousX_ = position.x;

	const float moveDuration = secondForm_ ? 0.13f : 0.18f;
	const float t = (std::min)(1.0f, elapsed / moveDuration);

	const float distance = (std::max)(0.0f, std::abs(target_.x - start_.x) - 0.65f);

	position.x = start_.x + comboDirection_ * distance * t;
	position.y = start_.y + (target_.y - start_.y) * t;
}

// 次の一撃の番号へ進め、現在のプレイヤーを狙い直す。
void Boss::PrepareNextComboStrike()
{
	++comboIndex_;
	LockTarget();
}

// 行動選択時の高さから、対象の足場の高さへ補間する。
void Boss::MoveApproach(float elapsed)
{
	auto& position = worldTransform_.translation_;

	const float t = (std::min)(1.0f, elapsed / 0.38f);

	position.y = start_.y + (target_.y - start_.y) * t;
}

// 接近終了時に、構えに使う狙いと方向を再取得する。
void Boss::PrepareComboReady()
{
	LockTarget();
}


// 行動選択状態に入った際、当たり判定・描画用の行動IDを同期する。
void Boss::EnterChooseState()
{
    ActivateAction(Action::kChoose);
}

// 接近状態に入った際、当たり判定・描画用の行動IDを同期する。
void Boss::EnterApproachState()
{
    ActivateAction(Action::kApproach);
}

// 連続攻撃の構え状態に入った際、当たり判定・描画用の行動IDを同期する。
void Boss::EnterComboReadyState()
{
    ActivateAction(Action::kComboReady);
}

// 連続攻撃状態に入った際、当たり判定・描画用の行動IDを同期する。
void Boss::EnterComboStrikeState()
{
    ActivateAction(Action::kComboStrike);
    BeginComboStrike();
}

// 連続攻撃の間隔状態に入った際、当たり判定・描画用の行動IDを同期する。
void Boss::EnterComboGapState()
{
    ActivateAction(Action::kComboGap);
}

// 後隙状態に入った際、当たり判定・描画用の行動IDを同期する。
void Boss::EnterRecoveryState()
{
    ActivateAction(Action::kRecovery);
}

// HPから強化状態を更新し、狙いを準備して行動順を返す。
unsigned Boss::PrepareActionSelection()
{
	if (hp_ * 2 <= kMaxHp)
	{
		overdrive_ = true;
	}

	LockTarget();

	// 行動の順番を取得して、次へ進める
	return pattern_++ % (secondForm_ ? 6u : 2u);
}

// 近接攻撃を一撃目から始める準備をする。
void Boss::PrepareApproach()
{
	comboIndex_ = 0;
}

// プレイヤーから距離を取る退避地点を決め、離脱状態を予約する。
void Boss::RequestRetreatAction()
{
	// プレイヤーから遠い側の地点を選ぶ
	retreat_ = std::abs(target_.x - movePositions_[1].x) > std::abs(target_.x - movePositions_[2].x) ? movePositions_[1] : movePositions_[2];

	// カメラから離れすぎないよう距離を制限
	retreat_.x = target_.x + (std::clamp)(retreat_.x - target_.x, -7.0f, 7.0f);

	retreat_.y = target_.y + 2.0f;

	ChangeAction(Action::kRetreat);
}

// 落下攻撃への状態変更を予約する。
void Boss::RequestDiveAction()
{
	ChangeAction(Action::kDive);
}

// ワープ位置と攻撃種類を準備し、予告状態への変更を予約する。
void Boss::RequestWarpAction(bool pillar)
{
    BeginWarp(pillar ? WarpArt::Pillar : WarpArt::Lane);
    ChangeAction(Action::kWarpAim);
}


void Boss::UpdateHitReaction()
{
	hitReactionTimer_ = (std::max)(0.0f, hitReactionTimer_ - 1.0f / 60.0f);
}

void Boss::UpdateRenderTransform()
{
	// GPUリソースを含むWorldTransform全体ではなく、座標・姿勢だけコピー。
	renderTransform_.translation_ = worldTransform_.translation_;
	renderTransform_.rotation_ = worldTransform_.rotation_;
	renderTransform_.scale_ = worldTransform_.scale_;
	bodyColor_.SetColor({1.0f, 1.0f, 1.0f, 1.0f});

	if(secondForm_) bodyColor_.SetColor({1.f,.2f,.6f,1.f});
    if(action_==Action::kComboStrike)
	{
		renderTransform_.rotation_.z=-comboDirection_*.3f; renderTransform_.scale_.x*=1.25f;
	}
    if (IsVulnerable() && hitReactionTimer_ <= 0.0f)
	{
		bodyColor_.SetColor({ 1.0f, 0.8f, 0.1f, 1.0f });
	}

	if (hitReactionTimer_ > 0.0f)
	{
		const float elapsed = kHitReactionDuration - hitReactionTimer_;
		const float strength = hitReactionTimer_ / kHitReactionDuration;
		// 約3往復しながら揺れを弱める。毎回元の位置から計算する。
		renderTransform_.translation_.x += std::sin(elapsed / kHitReactionDuration * 6.0f * std::numbers::pi_v<float>) * kHitShakeAmplitude * strength * (empoweredHit_ ? 2.0f : 1.0f);

		const int flashIndex = static_cast<int>(elapsed / kHitFlashInterval);
		if (flashIndex % 2 == 0)
		{
			bodyColor_.SetColor(empoweredHit_ ? Vector4{1.0f, 0.85f, 0.2f, 1.0f} : Vector4{1.0f, 0.25f, 0.25f, 1.0f});
		}
	}
	renderTransform_.matWorld_ = MakeAffineMatrix(renderTransform_.scale_, renderTransform_.rotation_, renderTransform_.translation_);
	renderTransform_.TransferMatrix();
}

Vector3 Boss::GetWorldPosition()
{

	Vector3 worldPos{};

	// ワールド行列の平行移動成分を取得（ワールド座標）
	worldPos.x = worldTransform_.matWorld_.m[3][0];
	worldPos.y = worldTransform_.matWorld_.m[3][1];
	worldPos.z = worldTransform_.matWorld_.m[3][2];

	return worldPos;
}

void Boss::OnCollision(Player* player)
{
	(void)player;

	if (!player)
	{
		return;
	}

	if (IsDead())
	{
		return;
	}

	if (player->IsAttack())
	{
		OnDamage(1);
	}
}

void Boss::Draw()
{
	// モデル描画
	// HPが0になって攻撃を停止したあとも、撃破演出中は表示できるようにする
	if (!isDead || defeatVisible_)
	{
		model_->Draw(renderTransform_, *camera_, &bodyColor_);
	} 

	if (!IsDead() && action_ == Action::kWarpFire)
    {
        bulletModel_->Draw(warpCore_, *camera_, &warningColor_);
    }
    if (!IsDead() && ShowRange())
    {
        for (auto& edge : outline_)
        {
            bulletModel_->Draw(edge, *camera_, &warningColor_);
        }
    }
	for (Bullet& bullet : bullets_)
	{
		// 発射時刻になっていない弾は表示しない
		if (bullet.launchDelay > 0.0f)
		{
			continue;
		}

		bulletModel_->Draw(bullet.worldTransform, *camera_);
	}
}

void Boss::UpdateIntroMatrix()
{
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
	UpdateRenderTransform();
}

void Boss::BeginIntroPose()
{
	introBasePosition_ = worldTransform_.translation_;
	introBaseRotation_ = worldTransform_.rotation_;
	introBaseScale_ = worldTransform_.scale_;
	introPoseTime_ = 0.0f;
	introPoseActive_ = true;
	introShockVisible_.fill(false);
}

bool Boss::UpdateIntroPose()
{
	if (!introPoseActive_) 
	{ 
		return true; 
	}
	introPoseTime_ = (std::min)(introPoseTime_ + 1.0f / 60.0f, kIntroPoseDuration);
	const float t = introPoseTime_;
	// 0～0.45秒で浮く。1.25秒から元の位置・姿勢へ戻す。
	float amount = (std::clamp)(t / 0.45f, 0.0f, 1.0f);
	if (t > 1.25f) 
	{ 
		amount = 1.0f - (std::clamp)((t - 1.25f) / 0.55f, 0.0f, 1.0f); 
	}
	amount = amount * amount * (3.0f - 2.0f * amount);
	const float nod = t >= 0.45f && t <= 1.25f ?
	    std::sin((t - 0.45f) / 0.8f * 4.0f * std::numbers::pi_v<float>) : 0.0f;
	worldTransform_.translation_ = introBasePosition_;
	worldTransform_.translation_.y += kIntroLiftHeight * amount + nod * 0.035f;
	worldTransform_.rotation_ = introBaseRotation_;
	// 単一モデルなので、頭の代わりに全体をローカルX軸で軽くうなずかせる。
	worldTransform_.rotation_.x += kIntroTiltAngle * amount + nod * 0.045f;
	UpdateIntroMatrix();
	for (int wave = 0; wave < 2; ++wave)
	{
		const float age = t - (0.55f + 0.38f * wave);
		introShockVisible_[wave] = age >= 0.0f && age < 0.55f;
		if (!introShockVisible_[wave]) 
		{ 
			continue; 
		}
		const float progress = age / 0.55f;
		const float radius = 0.35f + (kShockMaxRadius - 0.35f) * progress;
		introShockColors_[wave].SetColor({0.08f, 0.65f, 1.0f, (1.0f - progress) * 0.8f});
		for (int i = 0; i < kShockSegments; ++i)
		{
			const float angle = 2.0f * std::numbers::pi_v<float> * (i + 0.5f) / kShockSegments;
			auto& transform = introShockTransforms_[wave * kShockSegments + i];
			transform.translation_ = introBasePosition_;
			transform.translation_.x += std::cos(angle) * radius;
			transform.translation_.y += 0.45f + std::sin(angle) * radius;
			transform.translation_.z -= 0.15f;
			transform.rotation_ = {0.0f, 0.0f, angle + std::numbers::pi_v<float> / 2.0f};
			transform.scale_ = {radius * std::sin(std::numbers::pi_v<float> / kShockSegments) * 1.15f,
			    0.035f * (1.0f - progress) + 0.008f, 0.025f};
			transform.matWorld_ = MakeAffineMatrix(transform.scale_, transform.rotation_, transform.translation_);
			transform.TransferMatrix();
		}
	}
	if (t >= kIntroPoseDuration) 
	{ 
		EndIntroPose(); return true; 
	}
	return false;
}

void Boss::EndIntroPose()
{
	if (introPoseActive_)
	{
		worldTransform_.translation_ = introBasePosition_;
		worldTransform_.rotation_ = introBaseRotation_;
		worldTransform_.scale_ = introBaseScale_;
		UpdateIntroMatrix();
	}
	introPoseActive_ = false;
	introShockVisible_.fill(false);
}

void Boss::DrawIntroShockwaves()
{
	if (!introPoseActive_) 
	{ 
		return; 
	}
	Model::PreDraw(Model::CullingMode::kBack, Model::BlendMode::kNormal, Model::DepthTestMode::kReadOnly);
	for (int wave = 0; wave < 2; ++wave)
	{
		if (!introShockVisible_[wave]) 
		{ 
			continue; 
		}
		for (int i = 0; i < kShockSegments; ++i)
		{ 
			bulletModel_->Draw(introShockTransforms_[wave * kShockSegments + i], *camera_, &introShockColors_[wave]); 
		}
	}
	Model::PostDraw();
}

//後隙の判定
bool Boss::IsVulnerable() const
{
	return !IsDead() &&
		!introPoseActive_ &&
		action_ == Action::kRecovery;
}

bool Boss::IsAttack()
{
	return !IsDead() &&
		!introPoseActive_ &&
		action_ == Action::kDash;
}

/////////////////////////////////////////////ボスの動き////////////////////////////////////////////////////

void Boss::BeginWarp(WarpArt art){
    warpArt_=art; volley_=0;
    rightPad_=!rightPad_;
    worldTransform_.translation_=movePositions_[rightPad_?3:0];

}
void Boss::AimWarp(){
    auto b=worldTransform_.translation_;
    auto p=player_->GetWorldPosition();
    float dir=p.x>=b.x?1.f:-1.f;
    worldTransform_.rotation_.y=dir*std::numbers::pi_v<float>*.5f;
    float left=mapChipField_->GetRectByIndex(0,0).left;
    float right=mapChipField_->GetRectByIndex(mapChipField_->GetNumBlockHorizontal()-1,0).right;
    if(warpArt_==WarpArt::Lane){
        float end=dir>0?right:left;
        warpArea_={{(std::min)(end,b.x),p.y-.65f,b.z-.6f},{(std::max)(end,b.x),p.y+.65f,b.z+.6f}};
    }else{
        float x=p.x;
        warpArea_={{x-1.65f,mapChipField_->GetRectByIndex(0,mapChipField_->GetNumBlockVirtical()-1).bottom,b.z-.6f},
                   {x+1.65f,mapChipField_->GetRectByIndex(0,0).top,b.z+.6f}};
    }

}


//プレイヤーへ接近する


void Boss::LockTarget() 
{
    start_ = worldTransform_.translation_;
    target_ = player_->GetWorldPosition();
    const auto col = mapChipField_->GetMapChipIndexSetByPosition(target_).xIndex;
    float floor = -1.e5f;
    if(col < mapChipField_->GetNumBlockHorizontal())
    for(unsigned y=0;y<mapChipField_->GetNumBlockVirtical();++y)
	{
        if(mapChipField_->GetMapChipTypeByIndex(col,y)!=MapChipType::kBlock) continue;
        const float top=mapChipField_->GetRectByIndex(col,y).top;
        if(top<=target_.y+.05f) floor=(std::max)(floor,top);
    }
    target_.y = floor > -1.e4f ? floor + .42f : start_.y;
    comboDirection_=target_.x>=start_.x?1.f:-1.f;
    worldTransform_.rotation_.y=comboDirection_*std::numbers::pi_v<float>*.5f;
}

AABB Boss::BurstBox() const 
{
	float w = secondForm_ ? 2.6f : 1.6f;
	return
	{
		{target_.x - w,target_.y - .45f,target_.z - .5f},{target_.x + w,target_.y + 2.f,target_.z + .5f} 
	};
}
bool Boss::ShowRange() const 
{
    return action_==Action::kWarpAim || action_==Action::kWarpFire || action_==Action::kAim || action_==Action::kBurst || action_==Action::kComboReady ||
        action_==Action::kComboGap || action_==Action::kComboStrike || action_==Action::kDive;
}
void Boss::UpdateWarning()
{
    AABB box=BurstBox();
    if(action_==Action::kWarpAim || action_==Action::kWarpFire) box=warpArea_;
    else if(action_==Action::kComboStrike) box=GetComboAttackAABB();
    else if(action_==Action::kDive){box.min.x=target_.x-.55f;box.max.x=target_.x+.55f;box.max.y=target_.y+.4f;}
    else if(action_==Action::kComboReady || action_==Action::kComboGap){
        float end=start_.x+comboDirection_*((std::max)(0.f,std::abs(target_.x-start_.x)-.65f)+2.2f);
        box.min.x=(std::min)(start_.x,end);box.max.x=(std::max)(start_.x,end);
        box.min.y=(std::min)(start_.y,target_.y)-.7f;box.max.y=(std::max)(start_.y,target_.y)+.7f;
    }
    float x=(box.max.x+box.min.x)*.5f,y=(box.max.y+box.min.y)*.5f;
    if(action_==Action::kWarpFire)
	{
		auto& e = warpCore_;
		e.translation_ =
		{
			x,y,box.min.z
		};
		e.scale_ =
		{
			(box.max.x - box.min.x) * .5f,(box.max.y - box.min.y) * .5f,.12f
		};
		e.matWorld_ = MakeAffineMatrix(e.scale_, e.rotation_, e.translation_);
		e.TransferMatrix();
    }
	warningColor_.SetColor(IsComboAttacking() ? Vector4{ 1,.05f,.12f,1 } : Vector4{ 1,.58f,.08f,1 });

    for(int i=0;i<4;++i)
	{
		auto& e = outline_[i]; 
		bool horiz = i < 2;
		e.translation_ =
		{
			horiz ? x : (i == 2 ? box.min.x : box.max.x),horiz ? (i == 0 ? box.min.y : box.max.y) : y,box.min.z - .05f
		};
		e.scale_ =
		{
			horiz ? (box.max.x - box.min.x) * .5f : .04f,horiz ? .04f : (box.max.y - box.min.y) * .5f,.04f
		};
		e.matWorld_ = MakeAffineMatrix(e.scale_, e.rotation_, e.translation_);
		e.TransferMatrix();
	}
}


bool Boss::IsComboAttacking() const
{
	return !IsDead() && !introPoseActive_ && (action_ == Action::kComboStrike || action_ == Action::kBurst || action_ == Action::kWarpFire);
}

AABB Boss::GetComboAttackAABB() const
{
	if(action_==Action::kWarpFire) return warpArea_;
    if(action_==Action::kBurst) return BurstBox();
	const Vector3 b = worldTransform_.translation_;

	const float reach = comboIndex_ == 2 ? 2.6f : 2.2f;
	const float halfHeight = 0.7f;

	// ボスの中心から、向いている側へ伸びる箱
	const float endX = b.x + comboDirection_ * reach;

	AABB box{};

	box.min = 
	{
		(std::min)(previousX_, endX),
		b.y - halfHeight,
		b.z - 0.5f
	};
	box.max = 
	{
		(std::max)(previousX_, endX),
		b.y + halfHeight,
		b.z + 0.5f
	};

	return box;
}


void Boss::BeginDefeat()
{
	defeatVisible_ = true;
	bullets_.ReleaseAll();
	UpdateDefeat(0.0f);
}
void Boss::UpdateDefeat(float elapsed)
{
	constexpr float holdTime = 0.1f;
	constexpr float endTime = 0.7f;

	if (elapsed >= endTime)
	{
		defeatVisible_ = false;
		return;
	}

	float t = (elapsed - holdTime) / (endTime - holdTime);
	t = (std::clamp)(t, 0.0f, 1.0f);

	// 元の姿勢を基準に計算する
	renderTransform_.translation_ = worldTransform_.translation_;
	renderTransform_.rotation_ = worldTransform_.rotation_;

	// 最初はゆっくり、最後に急激に縮める
	const float scale = 1.0f - 0.95f * t * t;

	renderTransform_.scale_ = 
	{
		worldTransform_.scale_.x * scale,
		worldTransform_.scale_.y * scale,
		worldTransform_.scale_.z * scale
	};

	renderTransform_.translation_.x += std::sin(t * 60.0f) * 0.18f * t;

	renderTransform_.rotation_.z += t * 0.45f;

	// 静止後、白と金色に点滅
	const bool flash =
		elapsed > holdTime &&
		static_cast<int>((elapsed - holdTime) / 0.05f) % 2 == 0;

	bodyColor_.SetColor(
		flash
		? Vector4{ 1.0f, 0.75f, 0.2f, 1.0f }
	: Vector4{ 1.0f, 1.0f, 1.0f, 1.0f });

	renderTransform_.matWorld_ = MakeAffineMatrix(
		renderTransform_.scale_,
		renderTransform_.rotation_,
		renderTransform_.translation_);

	renderTransform_.TransferMatrix();
}

// 状態クラスが呼ぶ共通の開始処理。経過時間は各状態自身が管理する。
void Boss::ActivateAction(Action action)
{
    action_ = action;
    velocity_ = {};
}

// 離脱中の位置を、選択済みの退避地点へ補間する。
void Boss::MoveRetreat(float elapsed)
{
    const float t = (std::min)(1.0f, elapsed / 0.23f);
    auto& p = worldTransform_.translation_;
    p.x = start_.x + (retreat_.x - start_.x) * t;
	p.y = start_.y + (retreat_.y - start_.y) * t + std::sin(t * 3.14159f);
}

// 狙いを現在位置に固定し直す。次の状態の判断は呼び出し側で行う。
void Boss::LockStateTarget() 
{ 
	LockTarget(); 
}

// 同じ一撃を再び判定できるよう、命中済みフラグを解除する。
void Boss::ResetAttackContact() 
{ 
	comboContactResolved_ = false; 
}

// 現在のプレイヤー位置を使って、ワープ攻撃の予告範囲を固定する。
void Boss::PrepareWarpAim() 
{ 
	AimWarp(); 
}

// ワープ攻撃の初回・連射時それぞれの予告時間を返す。
float Boss::GetWarpAimDuration() const 
{ 
	return volley_ == 0 ? 0.65f : 0.46f; 
}

// 現在のワープ攻撃で、さらに次の一射が残っているかを返す。
bool Boss::HasMoreWarpShots() const 
{ 
	return volley_ + 1 < (warpArt_ == WarpArt::Lane ? 2 : 3); 
}

// 連射の番号を次へ進める。照準の再取得は次の予告状態で行う。
void Boss::AdvanceWarpShot() 
{ 
	++volley_; 
}

// 形態移行演出が終わった後、第二形態のHPと攻撃順を設定する。
void Boss::CompletePhaseShift()
{
    secondForm_ = true;
    hp_ = kMaxHp;
    if (phaseFx_) 
	{ 
		phaseFx_->Emit(DeathParticles::Effect::Release, worldTransform_.translation_); 
	}
    overdrive_ = true;
    pattern_ = 0;
}

// 落下攻撃の上昇・下降位置を、既存の時間配分で計算する。
void Boss::MoveDive(float elapsed)
{
    auto& p = worldTransform_.translation_;
    const float t = (std::min)(1.0f, elapsed / 0.55f);
    p.x = start_.x + (target_.x - start_.x) * t;
    const float peak = (std::max)(start_.y, target_.y) + 3.0f;
    p.y = start_.y + (peak - start_.y) * t;
    if (elapsed > 0.75f)
    {
        const float v = (std::min)(1.0f, (elapsed - 0.75f) / 0.2f);
        p.y = peak + (target_.y - peak) * v * v;
    }
}

// 着地時、左右へ進む弾を一度だけ生成する。
void Boss::EmitDiveBullets()
{
    for (int sign : {-1, 1})
    {
        // 待機中の弾を取得する。初期化済みの描画リソースを使い回す。
        Bullet& bullet = bullets_.Acquire();
        bullet.worldTransform.translation_ = worldTransform_.translation_;
        bullet.worldTransform.scale_ = {0.45f, 0.24f, 0.25f};
        bullet.velocity.x = sign * 0.18f;
    }
}

// 指定地点へ1フレーム分移動し、到着したかを返す。
bool Boss::MoveToSelectedPosition()
{
    const Vector3 target = movePositions_[movePositionIndex_];
    const Vector3 p = worldTransform_.translation_;
    const Vector3 d = 
	{
		target.x - p.x, target.y - p.y, target.z - p.z
	};
    const float length = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
    if (length <= kWalkSpeed)
    {
        worldTransform_.translation_ = target;
        return true;
    }
    velocity_ = 
	{
		d.x / length * kWalkSpeed, d.y / length * kWalkSpeed, d.z / length * kWalkSpeed
	};
    worldTransform_.translation_ += velocity_;
    if (std::abs(d.x) > 0.001f)
    {
        isFacingRight_ = d.x > 0.0f;
        worldTransform_.rotation_.y = isFacingRight_ ? std::numbers::pi_v<float> / 2.0f : std::numbers::pi_v<float> * 1.5f;
    }
    return false;
}

// 選択済みの弾幕パターンで弾を生成する。
void Boss::FireSelectedPattern() 
{ 
	Attack(); 
}

// 突進の構え開始時に、方向と向きを固定する。
void Boss::PrepareDash()
{
    const Vector3 p = player_->GetWorldPosition();
    dashDirectionX_ = p.x >= worldTransform_.translation_.x ? 1.0f : -1.0f;
    worldTransform_.rotation_.y = dashDirectionX_ > 0.0f ? std::numbers::pi_v<float> / 2.0f : std::numbers::pi_v<float> * 1.5f;
}

// 固定した方向へ、突進の1フレーム分だけ移動する。
void Boss::MoveDash() 
{ 
	worldTransform_.translation_.x += dashDirectionX_ * kDashSpeed * kDeltaTime; 
}
