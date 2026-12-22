#pragma once
#include "IScene.h"
#include "KamataEngine.h"
#include "Skydome.h"
#include "Fade.h"
#include <memory>

class IResultSceneState;

// 結果画面の共通手順を定義する基底クラス。
// Template Method: 共通の初期化手順から、モデル名の取得だけを派生クラスへ任せる。
class ResultSceneBase : public IScene
{
public:
    // 状態型の定義が揃ったcpp側で構築する。
    ResultSceneBase();

    // 共通リソースを解放する。
    ~ResultSceneBase() override;

    // カメラ→画面固有モデル→背景・音声→入場状態の順で初期化する。
    void Initialize() final;
    // 状態更新→状態切り替え→共通演出の順で更新する。
    void Update() final;
    // 天球→結果文字→フェードの順で描画する。
    void Draw() final;
    // 退出フェードが終了したかをシーン管理へ返す。
    bool IsFinished() const;

    // 実行中の状態を破棄せずに次の状態を予約する。
    void RequestState(std::unique_ptr<IResultSceneState> nextState);
    // 入場フェードを開始する。
    void StartFadeIn();
    // BGMを止めて退出フェードを開始する。
    void StartFadeOut();
    // フェードを1フレーム進める。
    void UpdateFade();
    // フェードが完了したかを返す。
    bool IsFadeFinished() const;
    // SPACEを押した瞬間かを返す。
    bool IsReturnPressed() const;
    // シーン管理に退出完了を通知する。
    void MarkFinished();

protected:
    // Template Methodの差分。使用する文字モデル名を派生クラスが決める。
    // コンストラクタやデストラクタでは呼ばず、Initialize中に呼び出す。
    virtual const char* GetResultModelName() const = 0;

private:
    // 状態のUpdateから戻った後に、予約した状態へ交換する。
    void ApplyRequestedState();
    // 状態に関係なく、文字の移動と描画用データを更新する。
    void UpdatePresentation();

    std::unique_ptr<IResultSceneState> state_;
    std::unique_ptr<IResultSceneState> nextState_;
    Fade* fade_ = nullptr;

    // 文字は2秒周期で上下する。
    static inline const float kTimeResultMove = 2.0f;
    KamataEngine::Camera camera_;
    KamataEngine::WorldTransform worldTransformResult_;
    KamataEngine::WorldTransform worldTransformSpace_;
    KamataEngine::Model* modelResult_ = nullptr;
    Skydome* skydome_ = nullptr;
    KamataEngine::Model* modelSkydome_ = nullptr;
    float counter_ = 0.0f;
    bool finished_ = false;
    uint32_t BGMHandle = 0;
    uint32_t voiceHandle = 0;
};
