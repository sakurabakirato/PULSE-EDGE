#pragma once
#include "ResultSceneBase.h"

// 共通処理はResultSceneBaseから継承し、この画面固有の差分だけを定義する。
class GameClear : public ResultSceneBase
{
protected:
    // 共通の初期化手順で使用するモデル名を指定する。
    const char* GetResultModelName() const override;
};
