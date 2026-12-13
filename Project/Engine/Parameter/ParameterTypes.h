#pragma once
#include "Math/Vector3.h"
#include <cstdint>
#include <string>

namespace GameEngine {

	// 形状
	enum class EmitShapeType {
		Point,       // 点
		Sphere,      // 球
		Hemisphere,  // 半球
		Box,         // 直方体
		Circle,      // XZ平面の円
	};
	inline constexpr const char* EmitShapeTypeNames[] = {
		"Point", "Sphere", "Hemisphere", "Box", "Circle"
	};
	inline constexpr int kEmitShapeTypeCount = 5;

	struct EmitterShape {
		EmitShapeType type = EmitShapeType::Point;

		// Sphere、Hemisphere、Circle
		float radius = 1.0f;
		bool  emitFromShell = false; // 表面からのみ発射

		// Box
		Vector3 boxSize = { 1.0f, 1.0f, 1.0f };
	};

	// テクスチャデータ
	struct TextureData {
		uint32_t handle = 0;
		std::string name = "None";
	};
}
