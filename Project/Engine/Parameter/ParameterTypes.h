#pragma once
#include "Math/Vector3.h"
#include <cstdint>
#include <iterator>
#include <string>

namespace GameEngine {

	// 形状
	enum class EmitShapeType {
		kPoint,       // 点
		kSphere,      // 球
		kHemisphere,  // 半球
		kBox,         // 直方体
		kCircle,      // XZ平面の円
	};
	inline constexpr const char* kEmitShapeTypeNames[] = {
		"Point", "Sphere", "Hemisphere", "Box", "Circle"
	};
	inline constexpr int kEmitShapeTypeCount = static_cast<int>(std::size(kEmitShapeTypeNames));

	/// <summary>
	/// パーティクルの発射形状のデータ
	/// </summary>
	struct EmitterShape {
		EmitShapeType type = EmitShapeType::kPoint;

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
