#include "GameClear.h"
#include "Math.h"
#include <numbers>
#include <cmath>
#include <utility>
#include "GameClearStates.h"

// 所有している文字モデルとフェードを解放する。
GameClear::~GameClear() 
{
	delete modelSpace_;
	delete modelClear_;
	delete fade_;

}

// モデル・音声・フェードを準備し、入場状態から開始する。
void GameClear::Initialize() 
{
	camera_.Initialize();

	modelClear_ = Model::CreateFromOBJ("GameClear", true);

	skydome_ = new Skydome();
	modelSkydome_ = Model::CreateFromOBJ("skyDome", true);
	skydome_->Initialize(modelSkydome_, &camera_);

	// サウンドデータの読み込み
	BGMHandle = Audio::GetInstance()->LoadWave("sound/1123.mp3");
	voiceHandle = Audio::GetInstance()->PlayWave(BGMHandle, true, 0.1f);

	// カメラ初期化
	camera_.Initialize();

	const float kPlayerClear = 2.0f;

	worldTransformClear_.Initialize();
	worldTransformClear_.scale_ = {kPlayerClear, kPlayerClear, kPlayerClear};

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
	RequestState(std::make_unique<GameClearFadeInState>());
	ApplyRequestedState();
}


// 現在の状態を更新してから、予約された状態と共通演出を適用する。
void GameClear::Update() 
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
void GameClear::UpdatePresentation()
{
	counter_ += 1.0f / 60.0f;
	counter_ = std::fmod(counter_, kTimeClearMove);

	float angle = counter_ / kTimeClearMove * 2.0f * std::numbers::pi_v<float>;

	worldTransformClear_.translation_.y = std::sin(angle) + 10.0f;

	camera_.TransferMatrix();

	worldTransformClear_.matWorld_ = MakeAffineMatrix(worldTransformClear_.scale_, worldTransformClear_.rotation_, worldTransformClear_.translation_);
	worldTransformClear_.TransferMatrix();

	// アフィン変換～DirectXに転送(タイトル座標)
	worldTransformSpace_.matWorld_ = MakeAffineMatrix(worldTransformSpace_.scale_, worldTransformSpace_.rotation_, worldTransformSpace_.translation_);
	worldTransformSpace_.TransferMatrix();

	//  skydome生成
	skydome_->Update();
}

// 天球と文字を描画し、最前面にフェードを重ねる。
void GameClear::Draw() 
{
	Model::PreDraw();

	// 天球描画
	skydome_->Draw();

	modelClear_->Draw(worldTransformClear_, camera_);
	/*modelSpace_->Draw(worldTransformSpace_, camera_);*/

	Model::PostDraw();

	fade_->Draw();
}

// 更新中の状態を破棄せず、次の状態を予約する。
void GameClear::RequestState(std::unique_ptr<IGameClearState> nextState)
{
    nextState_ = std::move(nextState);
}

// Updateから戻った後に状態を交換する。
void GameClear::ApplyRequestedState()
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
void GameClear::StartFadeIn()
{
    fade_->Start(Fade::Status::FadeIn, 0.35f);
}

// 戻る操作を受け付けたらBGMを止め、退出フェードを開始する。
void GameClear::StartFadeOut()
{
    Audio::GetInstance()->StopWave(voiceHandle);
    fade_->Start(Fade::Status::FadeOut, 0.25f);
}

// フェードを1フレーム進める。
void GameClear::UpdateFade()
{
    fade_->Update();
}

// フェード演出が完了したか調べる。
bool GameClear::IsFadeFinished() const
{
    return fade_->IsFinished();
}

// SPACEを押した瞬間だけ戻る操作として扱う。
bool GameClear::IsReturnPressed() const
{
    return Input::GetInstance()->TriggerKey(DIK_SPACE);
}

// 画面が覆われたことをシーン管理側に通知する。
void GameClear::MarkFinished()
{
    finished_ = true;
}
