#pragma once
class GameClear;

// 画面内の各状態が実装する共通インターフェース。
class IGameClearState
{
public:
    virtual ~IGameClearState() = default;
    // 状態へ入ったときに一度だけ実行する。
    virtual void Enter(GameClear&) {}
    // 現在の状態の処理と、次の状態の判断を行う。
    virtual void Update(GameClear& scene) = 0;
    // 状態から出るときに一度だけ実行する。
    virtual void Exit(GameClear&) {}
};
