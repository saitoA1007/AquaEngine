#pragma once
#include<cstdint>

namespace GameEngine {

	// 使用するヒープのタイプ
	enum class SrvHeapType {
		kTexture,      // 画像データ
		kSystem,       // オフスクリーンなど
		kBuffer,       // インスタンシング、パーティクルのStructuredBuffer
		kAccessData,   // buffer1データにアクセスするためのデータ
		kOther,        // 他で使用する(現在はImGuiでのみ使用している)

		kCount         // 総数
	};

	// 使用するヒープの数
	enum class SrvHeapTypeCount : uint32_t {
		kTextureMaxCount = 256,
		kSystemMaxCount = 32,
		kAccessMaxCount = 2,
		kBufferMaxCount = 4096,
		kOtherMaxCount = 1
	};

	// 最大のsrvインデックス
	static inline const uint32_t kMaxSrvIndex = 8192;
}