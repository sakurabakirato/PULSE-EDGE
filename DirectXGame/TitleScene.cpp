#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "TitleScene.h"
#include "TitleSceneStates.h"
#include <cmath>
#include <algorithm>
#include <numbers>

// 描画リソースより先に状態を破棄し、シーン全体を終了する。
TitleScene::~TitleScene()
{
    nextState_.reset();
    state_.reset();
	delete modelTitle_;
	delete sprite_;
	delete backgroundSprite_;
	delete fade_;
}

void TitleScene::Initialize() 
{
	Initialize(true); // 通常開始時の設定で、既存処理を呼ぶ
}

void TitleScene::Initialize(bool useTransition)
{
	finished_ = false;

	//3Dモデルの生成
	modelTitle_ = Model::CreateFromOBJ("title", true);

	//背景画像を読み込む
	backgroundTextureHandle_ = TextureManager::Load("titleBackground.png");

	//ファイル名を指定して2Dテクスチャを読み込む
	textureHandle_ = TextureManager::Load("PUSHSPACE.png");

	//スタートSEを読み込む
	startSEHandle_ = KamataEngine::Audio::GetInstance()->LoadWave("sound/accent.mp3");

	//画面左上に配置
	backgroundSprite_ = Sprite::Create(backgroundTextureHandle_, { 0.0f, 0.0f });

	backgroundSprite_->SetAnchorPoint({ 0.0f, 0.0f });

	//画面全体のサイズにする
	backgroundSprite_->SetSize({ 1280.0f, 720.0f });

	//元の左上位置(450, 500)とサイズ(400, 70)から求めた中心
	sprite_ = Sprite::Create(textureHandle_, { 650.0f, 535.0f });

	//中央を基準に拡大する
	sprite_->SetAnchorPoint({ 0.5f, 0.5f });

	//通常サイズ
	sprite_->SetSize(pushSpaceBaseSize_);

	//演出時間をリセット
	startElapsed_ = 0.0f;

	//カメラ初期化
	camera_.Initialize();
	//カメラを手前に近づけさせる
	camera_.translation_.z = -1.0f;

	const float kTitleSize = 2.0f;

	//ワールド変換の初期化
	worldTransformTitle_.Initialize();
	worldTransformTitle_.scale_ = { kTitleSize, kTitleSize, kTitleSize };


	//登場演出を最初から始める
	titleElapsed_ = 0.0f;

	//右の画面外に配置
	worldTransformTitle_.translation_.x = titleStartX_;
	

	fade_ = new Fade();
	fade_->Initialize();
	
    nextState_.reset();
    state_.reset();

    if (useTransition)
    {
        // 他シーンからの復帰時などは、フェードインを通す。
        RequestState(std::make_unique<TitleFadeInState>());
    }
    else
    {
        // falseは従来どおりフェードを省略。モデルの登場移動は継続する。
        fade_->Stop();
        RequestState(std::make_unique<TitleMainState>());
    }

    ApplyRequestedState();
}

// 現在の状態を1回更新し、その後で全状態共通のタイトルモデル演出を進める。
void TitleScene::Update()
{
    ApplyRequestedState();

    if (state_)
    {
        state_->Update(*this);
    }

    // 状態Updateが戻ってから切り替え、実行中の状態を途中で削除しない。
    ApplyRequestedState();
    UpdateTitleMotion();
}

// 登場移動と上下運動は、入力待ちや暗転中も元コードと同じタイミングで更新する。
void TitleScene::UpdateTitleMotion()
{
    constexpr float deltaTime = 1.0f / 60.0f;
	// ① 時間を進める
	// 今回は固定60fpsを前提とする
	titleElapsed_ += deltaTime;

	// ② 進行率を0～1で求める
	float t = std::clamp(titleElapsed_ / titleDuration_, 0.0f, 1.0f);

	// ③ 少し行き過ぎて戻る動きに変換する（EaseOutBack）
	const float overshoot = 1.70158f;
	float u = t - 1.0f;

	float ease = 1.0f + (overshoot + 1.0f) * u * u * u + overshoot * u * u;

	// ④ 開始位置から終了位置への移動に反映する
	worldTransformTitle_.translation_.x = titleStartX_ + (titleEndX_ - titleStartX_) * ease;


	counter_ += 1.0f / 60.0f;
	counter_ = std::fmod(counter_, kTimeTitleMove);

	float angle = counter_ / kTimeTitleMove * 2.0f * std::numbers::pi_v<float>;

	worldTransformTitle_.translation_.y = std::sin(angle) + 10.0f;

	// 行列を計算して、描画側へ転送する
	WorldTransformUpdate(worldTransformTitle_);


}

// 背景→3Dタイトル→PUSH SPACE→フェードの順で描画する。
void TitleScene::Draw()
{

	//背景
	Sprite::PreDraw();

	backgroundSprite_->Draw();

	Sprite::PostDraw();

	//深度バッファだけをクリアする
	DirectXCommon::GetInstance()->ClearDepthBuffer();

	// 3Dモデルの描画準備
	Model::PreDraw();

	modelTitle_->Draw(worldTransformTitle_, camera_);

	// 3Dモデルの描画終了
	Model::PostDraw();

	//スプライト描画前処理
	Sprite::PreDraw();

	sprite_->Draw();

	//スプライト描画後処理
	Sprite::PostDraw();

	fade_->Draw();
}

// 次の状態を予約する。現在の状態はその場で破棄しない。
void TitleScene::RequestState(std::unique_ptr<ITitleSceneState> nextState)
{
    nextState_ = std::move(nextState);
}

// 現在の状態に対応する識別値を同期する。
void TitleScene::ActivatePhase(Phase phase)
{
    phase_ = phase;
}

// タイトル画面を開くフェードを開始する。
void TitleScene::StartFadeIn()
{
    fade_->Start(Fade::Status::FadeIn, 0.35f);
}

// 押下演出後、ゲームへ進むために画面を閉じる。
void TitleScene::StartFadeOut()
{
    sprite_->SetSize(pushSpaceBaseSize_);
    fade_->Start(Fade::Status::FadeOut, 0.25f);
}

// 現在のフェードを1フレーム分進める。
void TitleScene::UpdateFade()
{
    fade_->Update();
}

// フェードが終了したか確認する。
bool TitleScene::IsFadeFinished()
{
    return fade_->IsFinished();
}

// SPACEを新しく押したか確認する。
bool TitleScene::IsStartPressed()
{
    return Input::GetInstance()->TriggerKey(DIK_SPACE);
}

// 押下演出の開始時に時間を戻し、スタートSEを一度再生する。
void TitleScene::BeginStartReaction()
{
    startElapsed_ = 0.0f;
    Audio::GetInstance()->PlayWave(startSEHandle_, false);
}

// PUSH SPACEの拡縮を更新し、0～1の進行率を返す。
float TitleScene::AdvanceStartReaction()
{
    startElapsed_ += 1.0f / 60.0f;
    const float t = (std::clamp)(startElapsed_ / startDuration_, 0.0f, 1.0f);
    const float scale = 1.0f + 0.15f * std::sin(t * std::numbers::pi_v<float>);
    sprite_->SetSize(
        {
            pushSpaceBaseSize_.x * scale,
            pushSpaceBaseSize_.y * scale
        });
    return t;
}

// シーン管理側がゲームへ切り替えられるよう、完了を通知する。
void TitleScene::MarkFinished()
{
    finished_ = true;
}

// 状態更新の外側で、旧状態のExit→新状態のEnterの順に遷移する。
void TitleScene::ApplyRequestedState()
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
