#include "pch.h"
#include"Common/FpsCounter.h"
#include <algorithm>
using namespace GameEngine;

float FpsCounter::sDeltaTime = FpsCounter::kFixedDeltaTime;
float FpsCounter::sGameDeltaTime = FpsCounter::kFixedDeltaTime;
float FpsCounter::sTimeScale = 1.0f;
float FpsCounter::sFps = FpsCounter::kTargetFps;
float FpsCounter::sMeasuredDeltaTime = FpsCounter::kFixedDeltaTime;
int FpsCounter::sFrameCount = 0;

void FpsCounter::Initialize() {
	preTime_ = std::chrono::high_resolution_clock::now();
}

void FpsCounter::Update() {
	// デルタ時間は固定で1/60秒進める
	sDeltaTime = kFixedDeltaTime;

	// ゲーム用のデルタ時間はタイムスケールを反映して毎フレーム更新する
	sGameDeltaTime = sDeltaTime * sTimeScale;

	/// FPSの計測
	// 現在時刻を取得
	currentTime_ = std::chrono::high_resolution_clock::now();

	// 前のフレームとの経過時間を求める
	std::chrono::duration<float> delta = currentTime_ - preTime_;
	preTime_ = currentTime_;
	sMeasuredDeltaTime = delta.count();

	// 秒数を累積
	elapsedTime_ += sMeasuredDeltaTime;
	sFrameCount++;

	// 1秒ごとにFPSを更新
	if (elapsedTime_ >= 1.0f) {
		sFps = static_cast<float>(sFrameCount) / elapsedTime_;
		elapsedTime_ = 0.0f;
		sFrameCount = 0;
	}
}

void FpsCounter::SetTimeScale(float timeScale) {
	sTimeScale = std::max(timeScale, 0.0f);
	// このフレームの途中で設定された場合もすぐに反映する
	sGameDeltaTime = sDeltaTime * sTimeScale;
}
