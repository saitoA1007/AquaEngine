#pragma once
#include "Application/Enemy/BossStateCommon.h"

/// <summary>
/// ボスの登場状態。卵が割れてから上昇して叫ぶまでの演出をおこなう
/// </summary>
class BossStateIn : public IState<> {

public:
	/// <summary>
	/// ボスの状態で共有するデータを受け取る
	/// </summary>
	/// <param name="commonData">共有するデータ</param>
	BossStateIn(BossStateCommonData& commonData);

	~BossStateIn() = default;

	/// <summary>
	/// 入りの処理
	/// </summary>
	void Enter() override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update() override;

	/// <summary>
	/// 終わりの処理
	/// </summary>
	void Exit() override;

public:

	/// <summary>
	/// 入りの演出を飛ばして、終わった状態にする
	/// </summary>
	void Skip();

private:
	BossStateCommonData& stateCommonData_;

	Vector3 startPos_ = {0.0f,0.0f,0.0f};
	float moveHeight_ = 12.0f;

	float timer_ = 0.0f;

	float delayMaxTime_ = 1.0f;
	float maxInTime_ = 2.0f;
	float maxWaitTime_ = 2.0f;

	bool delayBreakEgg_ = false;

	bool isMove_ = true;
};