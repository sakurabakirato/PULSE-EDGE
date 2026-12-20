#include "GameOver.h"
#include "Math.h"
#include <numbers>
#include <cmath>
#include <utility>
#include "GameOverStates.h"

// 所有している文字モデルとフェードを解放する。
GameOver::~GameOver() 
{
	delete modelSpace_;
	delete modelOver_;
	delete fade_;

}

// モデル・音声・フェードを準備し、入場状態から開始する。
void GameOver::Initialize() 
{

	modelOver_ = Model::CreateFromOBJ("GameOver", true);
	/*modelSpace_ = Model::CreateFromOBJ("space");*/

	skydome_ = new Skydome();
	modelSkydome_ = Model::CreateFromOBJ("skyDome", true);
	skydome_->Initialize(modelSkydome_, &camera_);

	// サウンドデータの読み込み
	BGMHandle = Audio::GetInstance()->LoadWave("sound/1123.mp3");
	voiceHandle = Audio::GetInstance()->PlayWave(BGMHandle, true, 0.1f);

	// カメラ初期化
	camera_.Initialize();

	const float kPlayerOver = 2.0f;

	worldTransformOver_.Initialize();
	worldTransformOver_.scale_ = { kPlayerOver, kPlayerOver, kPlayerOver };

	const float kSpaceScale = 3.0f;

	worldTransformSpace_.Initialize();
	worldTransformSpace_.scale_ = { kSpaceScale, kSpaceScale, kSpaceScale };

	finished_ = false;

	counter_ = 0.0f;
	state_.reset();
	nextState_.reset();

	fade_ = new Fade();
	fade_->Initialize();

	// 閉じたシャッターを開いて画面を見せる
	RequestState(std::make_unique<GameOverFadeInState>());
	ApplyRequestedState();
}

// 現在の状態を更新してから、予約された状態と共通演出を適用する。
void GameOver::Update() 
{
    ApplyRequestedState();
    if (state_)
    {
        state_->Update(*this);
    }
    ApplyRequestedState();
    UpdatePresentation();
}

// 全状態に共通する文字の上下移動と描画データの更新。
void GameOver::UpdatePresentation()
{
	counter_ += 1.0f / 60.0f;
	counter_ = std::fmod(counter_, kTimeOverMove);

	float angle = counter_ / kTimeOverMove * 2.0f * std::numbers::pi_v<float>;

	worldTransformOver_.translation_.y = std::sin(angle) + 10.0f;

	camera_.TransferMatrix();

	worldTransformOver_.matWorld_ = MakeAffineMatrix(worldTransformOver_.scale_, worldTransformOver_.rotation_, worldTransformOver_.translation_);
	worldTransformOver_.TransferMatrix();
	// アフィン変換～DirectXに転送(タイトル座標)
	worldTransformSpace_.matWorld_ = MakeAffineMatrix(worldTransformSpace_.scale_, worldTransformSpace_.rotation_, worldTransformSpace_.translation_);
	worldTransformSpace_.TransferMatrix();

	skydome_->Update();
}

// 天球と文字を描画し、最前面にフェードを重ねる。
void GameOver::Draw() 
{
	Model::PreDraw();

	// 天球描画
	skydome_->Draw();

	modelOver_->Draw(worldTransformOver_, camera_);
	
	/*modelSpace_->Draw(worldTransformSpace_, camera_);*/

	Model::PostDraw();

	fade_->Draw();

}
// 更新中の状態を破棄せず、次の状態を予約する。
void GameOver::RequestState(std::unique_ptr<IGameOverState> nextState)
{
    nextState_ = std::move(nextState);
}

// Updateから戻った後に状態を交換する。
void GameOver::ApplyRequestedState()
{
    if (!nextState_)
    {
        return;
    }
    if (state_)
    {
        state_->Exit(*this);
    }
    state_ = std::move(nextState_);
    state_->Enter(*this);
}

// 入場時のフェードを開始する。
void GameOver::StartFadeIn()
{
    fade_->Start(Fade::Status::FadeIn, 0.35f);
}

// 戻る操作を受け付けたらBGMを止め、退出フェードを開始する。
void GameOver::StartFadeOut()
{
    Audio::GetInstance()->StopWave(voiceHandle);
    fade_->Start(Fade::Status::FadeOut, 0.25f);
}

// フェードを1フレーム進める。
void GameOver::UpdateFade()
{
    fade_->Update();
}

// フェード演出が完了したか調べる。
bool GameOver::IsFadeFinished() const
{
    return fade_->IsFinished();
}

// SPACEを押した瞬間だけ戻る操作として扱う。
bool GameOver::IsReturnPressed() const
{
    return Input::GetInstance()->TriggerKey(DIK_SPACE);
}

// 画面が覆われたことをシーン管理側に通知する。
void GameOver::MarkFinished()
{
    finished_ = true;
}
