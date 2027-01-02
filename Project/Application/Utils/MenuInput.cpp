#include "pch.h"
#include "MenuInput.h"
#include "InputCommand.h"
#include "FpsCounter.h"

using namespace GameEngine;

MenuInput::MenuInput(const std::string& upCommand, const std::string& downCommand,
	const std::string& leftCommand, const std::string& rightCommand) {
	commandNames_ = { upCommand, downCommand, leftCommand, rightCommand };
}

void MenuInput::Reset() {
	buttonInputs_ = {};
	stickInputs_ = {};
	isInputs_ = {};
	stickDir_ = Dir::kMaxCount;
}

void MenuInput::Update(InputCommand* inputCommand) {
	// スティックの方向を更新
	UpdateStickDir(inputCommand);

	// ポーズ中でも操作できるよう実時間を使う
	float deltaTime = FpsCounter::GetDeltaTime();

	for (size_t i = 0; i < kDirCount; ++i) {
		bool isButton = !commandNames_[i].empty() && inputCommand->IsCommandActive(commandNames_[i]);
		bool isStick = (static_cast<size_t>(stickDir_) == i);

		// キーボード、十字キーとスティックの入力をまとめる
		bool button = UpdateRepeat(isButton, buttonInputs_[i], kRepeatDelay, kRepeatInterval, deltaTime);
		bool stick = UpdateRepeat(isStick, stickInputs_[i], kStickRepeatDelay, kStickRepeatInterval, deltaTime);
		isInputs_[i] = button || stick;
	}
}

bool MenuInput::UpdateRepeat(bool isPush, RepeatInput& state, float delay, float interval, float deltaTime) {
	// 押した瞬間と、押し続けている間は一定の間隔で入力があったことにする
	bool result = false;
	if (isPush) {
		if (!state.isPrePush) {
			// 押した瞬間
			result = true;
			state.timer = delay;
		} else {
			// 押し続けている間は一定間隔で受け付ける
			state.timer -= deltaTime;
			if (state.timer <= 0.0f) {
				result = true;
				state.timer += interval;
			}
		}
	}
	state.isPrePush = isPush;
	return result;
}

void MenuInput::UpdateStickDir(InputCommand* inputCommand) {
	Vector2 stick = inputCommand->GetLeftStick();

	// 倒れている方向の成分が戻されるまでは、同じ方向を保つ
	switch (stickDir_) {
	case Dir::kUp:    if (stick.y > kStickReleaseThreshold) { return; } break;
	case Dir::kDown:  if (-stick.y > kStickReleaseThreshold) { return; } break;
	case Dir::kLeft:  if (-stick.x > kStickReleaseThreshold) { return; } break;
	case Dir::kRight: if (stick.x > kStickReleaseThreshold) { return; } break;
	default: break;
	}

	// 戻されたら一度入力なしにして、改めて方向を判定する
	stickDir_ = Dir::kMaxCount;

	// 斜めに倒した時は大きい方の軸だけを使い、上下と左右が同時に反応しないようにする
	if (std::abs(stick.y) >= std::abs(stick.x)) {
		if (stick.y > kStickPressThreshold) {
			stickDir_ = Dir::kUp;
		} else if (-stick.y > kStickPressThreshold) {
			stickDir_ = Dir::kDown;
		}
	} else {
		if (stick.x > kStickPressThreshold) {
			stickDir_ = Dir::kRight;
		} else if (-stick.x > kStickPressThreshold) {
			stickDir_ = Dir::kLeft;
		}
	}
}
