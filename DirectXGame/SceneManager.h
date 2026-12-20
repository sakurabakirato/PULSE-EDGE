#pragma once
#include <memory>

class SceneManager;

// アプリ全体の現在シーンを表す状態の共通インターフェース。
class IApplicationSceneState
{
public:
    virtual ~IApplicationSceneState() = default;
    // シーンに入る際の初期化。
    virtual void Enter() = 0;
    // 現在シーンが終了したか確認し、次のシーンを予約する。
    virtual void CheckTransition(SceneManager& manager) = 0;
    // 現在シーンの更新。
    virtual void Update() = 0;
    // 現在シーンの描画。
    virtual void Draw() = 0;
};

// シーンの所有と切り替えを管理する。遷移条件は各状態が判断する。
class SceneManager
{
public:
    SceneManager();
    ~SceneManager();
    // 最初のタイトルシーンを作る。
    void Initialize();
    // 元のmain.cppと同じく、更新前にシーンの終了を確認する。
    void Update();
    // 現在シーンを描画する。
    void Draw();
    // 実行中のシーンを即座に破棄せず、切り替えを予約する。
    void RequestState(std::unique_ptr<IApplicationSceneState> nextState);

private:
    // 遷移判定から戻った後で旧シーンを破棄し、新シーンを初期化する。
    void ApplyRequestedState();
    std::unique_ptr<IApplicationSceneState> state_;
    std::unique_ptr<IApplicationSceneState> nextState_;
};
