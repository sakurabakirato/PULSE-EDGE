#include "ResultSceneBase.h"
#include "IResultSceneState.h"
#include "Math.h"
#include <numbers>
#include <cmath>
#include <utility>
#include "ResultSceneStates.h"

using namespace KamataEngine;

// 共通の初期値で構築する。初期化はInitializeで行う。
ResultSceneBase::ResultSceneBase() = default;

// 所有している文字モデルとフェードを解放する。
ResultSceneBase::~ResultSceneBase() 
{
    delete modelResult_;
    delete fade_;

}

// Template Method: 共通の手順を固定し、モデル名だけ派生クラスへ問い合わせる。
void ResultSceneBase::Initialize() 
{
    camera_.Initialize();

    // 仮想関数を通じてGameClear / GameOver固有のモデル名を取得する。
    modelResult_ = Model::CreateFromOBJ(GetResultModelName(), true);

    skydome_ = new Skydome();
    modelSkydome_ = Model::CreateFromOBJ("skyDome", true);
    skydome_->Initialize(modelSkydome_, &camera_);

    // サウンドデータの読み込み
    BGMHandle = Audio::GetInstance()->LoadWave("sound/1123.mp3");
    voiceHandle = Audio::GetInstance()->PlayWave(BGMHandle, true, 0.1f);

    const float kResultScale = 2.0f;

    worldTransformResult_.Initialize();
    worldTransformResult_.scale_ = {kResultScale, kResultScale, kResultScale};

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
    RequestState(std::make_unique<ResultFadeInState>());
    ApplyRequestedState();
}

// 現在の状態を更新してから、予約された状態と共通演出を適用する。
void ResultSceneBase::Update() 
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
void ResultSceneBase::UpdatePresentation()
{
    counter_ += 1.0f / 60.0f;
    counter_ = std::fmod(counter_, kTimeResultMove);

    float angle = counter_ / kTimeResultMove * 2.0f * std::numbers::pi_v<float>;

    worldTransformResult_.translation_.y = std::sin(angle) + 10.0f;

    camera_.TransferMatrix();

    worldTransformResult_.matWorld_ = MakeAffineMatrix(worldTransformResult_.scale_, worldTransformResult_.rotation_, worldTransformResult_.translation_);
    worldTransformResult_.TransferMatrix();

    // 既存コードと同じ変換データを更新する。
    worldTransformSpace_.matWorld_ = MakeAffineMatrix(worldTransformSpace_.scale_, worldTransformSpace_.rotation_, worldTransformSpace_.translation_);
    worldTransformSpace_.TransferMatrix();

    // 背景も全状態で更新する。
    skydome_->Update();
}

// 天球と文字を描画し、最前面にフェードを重ねる。
void ResultSceneBase::Draw() 
{
    Model::PreDraw();

    // 天球描画
    skydome_->Draw();

    modelResult_->Draw(worldTransformResult_, camera_);

    Model::PostDraw();

    fade_->Draw();
}

// 更新中の状態を破棄せず、次の状態を予約する。
void ResultSceneBase::RequestState(std::unique_ptr<IResultSceneState> nextState)
{
    nextState_ = std::move(nextState);
}

// Updateから戻った後に状態を交換する。
void ResultSceneBase::ApplyRequestedState()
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
void ResultSceneBase::StartFadeIn()
{
    fade_->Start(Fade::Status::FadeIn, 0.35f);
}

// 戻る操作を受け付けたらBGMを止め、退出フェードを開始する。
void ResultSceneBase::StartFadeOut()
{
    Audio::GetInstance()->StopWave(voiceHandle);
    fade_->Start(Fade::Status::FadeOut, 0.25f);
}

// フェードを1フレーム進める。
void ResultSceneBase::UpdateFade()
{
    fade_->Update();
}

// フェード演出が完了したか調べる。
bool ResultSceneBase::IsFadeFinished() const
{
    return fade_->IsFinished();
}

// SPACEを押した瞬間だけ戻る操作として扱う。
bool ResultSceneBase::IsReturnPressed() const
{
    return Input::GetInstance()->TriggerKey(DIK_SPACE);
}

// 画面が覆われたことをシーン管理側に通知する。
void ResultSceneBase::MarkFinished()
{
    finished_ = true;
}

// フェードによって画面が覆われた後にtrueを返す。
bool ResultSceneBase::IsFinished() const
{
    return finished_;
}
