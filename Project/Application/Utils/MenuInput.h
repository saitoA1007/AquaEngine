#pragma once
#include <array>
#include <string>

namespace GameEngine {
	class InputCommand;
}

// メニュー画面の上下左右の入力
class MenuInput {
public:
	// 方向
	enum class Dir {
		kUp,
		kDown,
		kLeft,
		kRight,
		kMaxCount
	};

public:
	/// <summary>
	/// 方向ごとのコマンド名を設定する
	/// </summary>
	MenuInput(const std::string& upCommand, const std::string& downCommand,
		const std::string& leftCommand = "", const std::string& rightCommand = "");

	/// <summary>
	/// 入力状態をリセットする
	/// </summary>
	void Reset();

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update(GameEngine::InputCommand* inputCommand);

	/// <summary>
	/// このフレームで指定方向の入力があったか
	/// </summary>
	bool IsInput(Dir dir) const { return isInputs_[static_cast<size_t>(dir)]; }

private:
	// 押し続けた時に一定間隔で入力を受け付ける
	struct RepeatInput {
		bool isPrePush = false;
		float timer = 0.0f;
	};

private:
	static constexpr size_t kDirCount = static_cast<size_t>(Dir::kMaxCount);	

	// 方向ごとのコマンド名
	std::array<std::string, kDirCount> commandNames_;

	// 入力状態
	std::array<RepeatInput, kDirCount> buttonInputs_{};
	// 入力状態
	std::array<RepeatInput, kDirCount> stickInputs_{};

	// このフレームの入力結果
	std::array<bool, kDirCount> isInputs_{};

	// スティックが倒れている方向
	Dir stickDir_ = Dir::kMaxCount;

	// 押し続けてからリピートが始まるまでの時間
	static constexpr float kRepeatDelay = 0.4f;
	// リピートの間隔
	static constexpr float kRepeatInterval = 0.1f;

	// スティックは倒しっぱなしになりやすいので、リピートを遅くする
	static constexpr float kStickRepeatDelay = 0.5f;
	static constexpr float kStickRepeatInterval = 0.25f;

	// スティックを倒したと判定する量
	static constexpr float kStickPressThreshold = 0.5f;
	// スティックを戻したと判定する量
	static constexpr float kStickReleaseThreshold = 0.3f;

private:
	// 押した瞬間、または押し続けている間一定間隔でtrueを返す
	static bool UpdateRepeat(bool isPush, RepeatInput& state, float delay, float interval, float deltaTime);

	// 上下左右のどれか1方向のみにスティックの入力をまとめる
	void UpdateStickDir(GameEngine::InputCommand* inputCommand);
};
