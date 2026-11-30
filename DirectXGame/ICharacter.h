#pragma once
#include "KamataEngine.h"
#include "Math.h"

// キャラクター共通の操作
class ICharacter 
{
public:
    virtual ~ICharacter() = default;

    virtual void Update() = 0;
    virtual void Draw() = 0;

    virtual AABB GetAABB() = 0;
    virtual KamataEngine::Vector3 GetWorldPosition() = 0;
    virtual bool IsDead() const = 0;
};