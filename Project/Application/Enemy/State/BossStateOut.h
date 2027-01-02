#pragma once
#include "Application/Enemy/BossStateCommon.h"

/// <summary>
/// ボスの撃破状態。撃破ムービー中の動きをおこなう
/// </summary>
class BossStateOut : public IState<> {
public:

	enum class Phase {
		kWait,
		kIn,
		kFade
	};

public:
	/// <summary>
	/// ボスの状態で共有するデータを受け取り、退場演出のパラメータを登録する
	/// </summary>
	/// <param name="commonData">共有するデータ</param>
	BossStateOut(BossStateCommonData& commonData);

	~BossStateOut() = default;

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

private:
	BossStateCommonData& stateCommonData_;

	float timer_ = 0.0f;
	float inMaxTime_ = 4.0f;
	float fadeMaxTime_ = 2.0f;

	// 高さ
	float startPosY_ = 0.0f;
	float endPosY_ = 1.0f;

	// 左右の触れば
	float swaySpeed_ = 0.0f;
	float swayPhase_ = 0.0f;
	float swayWeithX_ = 10.0f;
	float swayWeithZ_ = 5.0f;
	float cycleHeight_ = 2.0f;
	// 上下に動く回数
	float cycleCount_ = 3.0f;

	Phase phase_ = Phase::kWait;

	// 撃破音
	uint32_t bossDieSH_ = 0;

private:
	// 撃破ムービーを開始する
	void StartMovie();
};