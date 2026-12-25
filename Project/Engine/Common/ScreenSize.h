#pragma once
#include <cstdint>

namespace GameEngine {

	// 描画解像度
	inline constexpr uint32_t kRenderWidth = 1280;
	inline constexpr uint32_t kRenderHeight = 720;
	// 描画解像度のアスペクト比
	inline constexpr float kRenderAspect = static_cast<float>(kRenderWidth) / static_cast<float>(kRenderHeight);
}
