#pragma once

//クラス共通の操作を管理
class IScene
{
public:

	virtual ~IScene() = default;

	virtual void Initialize() = 0;
	virtual void Update() = 0;
	virtual void Draw() = 0;

};

