#pragma once
#include "Skydome.h"
#include "KamataEngine.h"
#include <memory>
#include "IGameClearState.h"
#include "Fade.h"
#include "IScene.h"

using namespace KamataEngine;

class GameClear : public IScene
{
public:

	~GameClear() override;

	void Initialize() override;

	void Update() override;

	void Draw() override;

	// タイトルへ戻るための退出演出が完了したかを返す。
	bool IsFinished() const 
	{ 
		return finished_; 
	}
	

    // 状態クラスが使用する操作。内部データは直接公開しない。
    void RequestState(std::unique_ptr<IGameClearState> nextState);
    // 入場フェードを開始する。
    void StartFadeIn();
    // BGMを止め、退出フェードを開始する。
    void StartFadeOut();
    // フェードを1フレーム進める。
    void UpdateFade();
    // フェードの完了を確認する。
    bool IsFadeFinished() const;
    // SPACEを押した瞬間かを確認する。
    bool IsReturnPressed() const;
    // シーン管理側へ終了を通知する。
    void MarkFinished();

private:

    // 現在の状態と、更新完了後に適用する次の状態。
    std::unique_ptr<IGameClearState> state_;
    std::unique_ptr<IGameClearState> nextState_;

    // 予約した状態へ切り替え、開始処理を一度だけ実行する。
    void ApplyRequestedState();
    // 状態に関係なく、文字・カメラ・天球を更新する。
    void UpdatePresentation();

	Fade* fade_ = nullptr;

	static inline const float kTimeClearMove = 2.0f;

	// ビュープロジェクション
	Camera camera_;
	WorldTransform worldTransformClear_;
	WorldTransform worldTransformSpace_;

	// Model* modelPlayer_ = nullptr;
	Model* modelClear_ = nullptr;
	Model* modelSpace_ = nullptr;

	Skydome* skydome_ = nullptr;

	Model* modelSkydome_ = nullptr;

	// ワールド変換データ
	WorldTransform worldTransform_;

	float counter_ = 0.0f;
	// 退出フェードが完了するとtrueになる。
	bool finished_ = false;

	//BGM
	uint32_t BGMHandle = 0;
	uint32_t voiceHandle = 0;

};
