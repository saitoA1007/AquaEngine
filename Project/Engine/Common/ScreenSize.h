#pragma once
#include <cstdint>

namespace GameEngine {

	// 描画解像度
	inline constexpr uint32_t kRenderWidth = 1280;
	inline constexpr uint32_t kRenderHeight = 720;
	// 描画解像度のアスペクト比
	inline constexpr float kRenderAspect = static_cast<float>(kRenderWidth) / static_cast<float>(kRenderHeight);

	// UIの配置に使う画面の大きさと中央
	inline constexpr float kScreenWidth = static_cast<float>(kRenderWidth);
	inline constexpr float kScreenHeight = static_cast<float>(kRenderHeight);
	inline constexpr float kScreenCenterX = kScreenWidth * 0.5f;
}
