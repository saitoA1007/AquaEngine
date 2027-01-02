#pragma once
#include <cstdint>

// 攻撃の強さのレベル
enum class AttackLevel : uint32_t {
	kNone,
	kLevel1,
	kLevel2,
	kLevel3,
};

// 攻撃の強さのレベルの数
inline constexpr uint32_t kAttackLevelCount = 3;

// レベルごとの値を並べた配列の添え字に変換する
constexpr uint32_t ToAttackLevelIndex(AttackLevel level) {
	return (level == AttackLevel::kNone) ? 0 : static_cast<uint32_t>(level) - static_cast<uint32_t>(AttackLevel::kLevel1);
}
