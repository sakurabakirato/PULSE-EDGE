#pragma once

class GameScene;

// GameScene内部の状態に共通する操作。IScene（シーン全体の共通型）とは別の役割。
class IGameSceneState
{
public:
    // 基底ポインタから派生状態を安全に破棄する。
    virtual ~IGameSceneState() = default;

    // 状態開始時に一度だけ呼ぶ。
    virtual void Enter(GameScene&) {}

    // 現在の状態の処理と、次へ進む判断を行う。
    virtual void Update(GameScene& scene) = 0;

    // 状態終了時の後片付けが必要な場合に上書きする。
    virtual void Exit(GameScene&) {}
};
