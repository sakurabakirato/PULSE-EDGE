#pragma once

class TitleScene;

// タイトル内部の状態に共通する型。シーン全体を表すISceneとは別に使用する。
class ITitleSceneState
{
public:
    // 基底ポインタから派生状態を安全に破棄する。
    virtual ~ITitleSceneState() = default;

    // 状態に入った際の準備。
    virtual void Enter(TitleScene& scene) = 0;

    // 状態中の処理と、次へ進む条件の判断。
    virtual void Update(TitleScene& scene) = 0;

    // 終了時の後片付けが必要な状態で上書きする。
    virtual void Exit(TitleScene&) {}
};
