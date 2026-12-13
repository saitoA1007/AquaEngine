#include "pch.h"
#include"Renderer/FrameRateController.h"

void FrameRateController::InitializeFixFPS() {
	// 現在の時間を記録する
	reference_ = std::chrono::steady_clock::now();
}

void FrameRateController::UpdateFixFPS() {
	// 1/60秒の時間
	const std::chrono::nanoseconds kFrameTime(1'000'000'000 / 60);
	const std::chrono::microseconds kSpinTime(2000);

	// 次のフレームを始める予定の時刻
	const std::chrono::steady_clock::time_point next = reference_ + kFrameTime;

	// 予定の時刻まで待つ
	std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
	while (now < next) {
		if (next - now > kSpinTime) {
			// 残り時間が長い間はsleepで待つ
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
		} else {
			// 残りわずかはCPUを譲りながら待つ
			std::this_thread::yield();
		}
		now = std::chrono::steady_clock::now();
	}

	// ロードなどで1フレーム以上遅れた場合は、取り戻そうとせず今の時刻から数え直す
	if (now - next > kFrameTime) {
		reference_ = now;
	} else {
		// 予定の時刻を基準にすることで、寝過ごした分が次のフレームで相殺される
		reference_ = next;
	}
}
