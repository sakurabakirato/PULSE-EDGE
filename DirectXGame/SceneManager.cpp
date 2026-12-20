#include "SceneManager.h"
#include "IScene.h"
#include "TitleScene.h"
#include "GameScene.h"
#include "GameClear.h"
#include <utility>

namespace
{
    class TitleApplicationState;
    class GameApplicationState;
    class ClearApplicationState;

    // 画面の所有・初期化・更新・描画を共通化する。
    // 具体型は遷移条件の確認にだけ使用し、更新と描画はIScene経由で呼ぶ。
    template<class TScene>
    class ApplicationState : public IApplicationSceneState
    {
    public:
        // 旧シーンが破棄された後に新しいシーンを作る。
        void Enter() override
        {
            auto scene = std::make_unique<TScene>();
            scene->Initialize();
            scene_ = std::move(scene);
        }

        // 基底クラス経由でシーン固有のUpdateを実行する。
        void Update() override
        {
            scene_->Update();
        }

        // 基底クラス経由でシーン固有のDrawを実行する。
        void Draw() override
        {
            scene_->Draw();
        }

    protected:
        // この状態が生成した型に限って、固有の遷移条件を参照する。
        TScene& GetScene()
        {
            return static_cast<TScene&>(*scene_);
        }

    private:
        std::unique_ptr<IScene> scene_;
    };

    // タイトル終了時にゲームへ進む状態。
    class TitleApplicationState : public ApplicationState<TitleScene>
    {
    public:
        void CheckTransition(SceneManager& manager) override;
    };

    // ゲーム終了の理由に応じて、タイトルまたはクリアへ進む状態。
    class GameApplicationState : public ApplicationState<GameScene>
    {
    public:
        void CheckTransition(SceneManager& manager) override;
    };

    // クリア画面の終了時にタイトルへ戻る状態。
    class ClearApplicationState : public ApplicationState<GameClear>
    {
    public:
        void CheckTransition(SceneManager& manager) override;
    };

    // タイトルが開始操作と退出演出を完了したらゲームへ進む。
    void TitleApplicationState::CheckTransition(SceneManager& manager)
    {
        if (GetScene().IsFinished())
        {
            manager.RequestState(std::make_unique<GameApplicationState>());
        }
    }

    // 元コードと同じく、タイトルに戻る要求をクリア判定より優先する。
    void GameApplicationState::CheckTransition(SceneManager& manager)
    {
        if (GetScene().IsReturnToTitleRequested())
        {
            manager.RequestState(std::make_unique<TitleApplicationState>());
        }
        else if (GetScene().IsFinished())
        {
            manager.RequestState(std::make_unique<ClearApplicationState>());
        }
    }

    // クリア画面が退出演出を終えたらタイトルへ戻る。
    void ClearApplicationState::CheckTransition(SceneManager& manager)
    {
        if (GetScene().IsFinished())
        {
            manager.RequestState(std::make_unique<TitleApplicationState>());
        }
    }
}

// unique_ptrが所有する状態は自動的に破棄される。
SceneManager::SceneManager() = default;
SceneManager::~SceneManager() = default;

// エンジン初期化後に呼び、タイトルから開始する。
void SceneManager::Initialize()
{
    nextState_.reset();
    state_.reset();
    RequestState(std::make_unique<TitleApplicationState>());
    ApplyRequestedState();
}

// 遷移判定から戻った後で切り替え、新シーンをそのフレームから更新する。
void SceneManager::Update()
{
    if (!state_)
    {
        return;
    }
    state_->CheckTransition(*this);
    ApplyRequestedState();
    state_->Update();
}

// 現在の状態に描画を委譲する。
void SceneManager::Draw()
{
    if (state_)
    {
        state_->Draw();
    }
}

// 遷移元の関数を実行し終えるまで状態の交換を保留する。
void SceneManager::RequestState(std::unique_ptr<IApplicationSceneState> nextState)
{
    nextState_ = std::move(nextState);
}

// 旧シーンのリソースを解放してから、新シーンを初期化する。
void SceneManager::ApplyRequestedState()
{
    if (!nextState_)
    {
        return;
    }
    state_ = std::move(nextState_);
    state_->Enter();
}
