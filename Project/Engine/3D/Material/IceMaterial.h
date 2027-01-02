#pragma once
#pragma once
#include "Math/Vector4.h"
#include "Math/Vector3.h"
#include "Math/Matrix4x4.h"
#include "Math/Transform.h"
#include "Graphics/Buffers/StructuredBuffer.h"

namespace GameEngine {

	// 氷の屈折率
	inline constexpr float kIceIor = 1.31f;

	/// <summary>
	/// 氷の見た目を表現するマテリアル
	/// </summary>
	class IceMaterial {
	public:
		/// <summary>
		/// GPUに送る氷のマテリアルのデータ
		/// </summary>
		struct alignas(16) IceMaterialData {
			Vector4 color;

			int32_t enableLighting;
			float dissolveThreshold;
			float padding[2];

			Matrix4x4 uvTransform;

			Vector4 specularColor;

			float shininess;
			uint32_t textureHandle;
			float metallic;
			int32_t isActiveShadow;

			float ior; // 屈折率
			float roughness; // 粗さ
			uint32_t normalTextureHandle;
			uint32_t dissolveTextureHandle; // ディゾルブテクスチャ

			float chipScale;
			float chipStrength;
			float edgeWidth;
			float edgeStrength;

			float microScale;
			float microStrength;
			uint32_t heightTextureHandle; // ハイトテクスチャ
			float heightScale; // ハイトの高さ

			float bubbleScale; // 気泡セルのスケール
			float bubbleMaxDepth; // 探索する最大深度
			float bubbleDensity; // 気泡の出現確率
			float bubbleJitter; // 気泡位置のばらつき

			float bubbleHighlight; // ハイライト強度
			float rimIntensity; // リムライトの明るさ
			float rimPower; // リムライトの力
			uint32_t legacyRgbAbsorption; // 1なら吸収を以前のRGBで計算する(比較用)。0ならスペクトル

			Vector4 rimColor; // リムライトの色

			float meltAmount; // 溶けた割合。0で溶けていない、1で溶けきった
			float meltTime; // 水の流れを動かすための経過時間
			float meltFlowScale; // 流れ落ちる水の筋の大きさ
			float meltFlowSpeed; // 水が流れ落ちる速さ

			float meltFlowStrength; // 水の筋による法線の揺らぎの強さ
			float meltDropScale; // 水滴の大きさ
			float meltDropDensity; // 水滴の出現確率
			float meltWetSpecular; // 濡れた表面の鋭いハイライトの強さ
		};

	public:
		/// <summary>
		/// マテリアルのバッファを作成し、氷の見た目の初期値を設定する
		/// </summary>
		IceMaterial();

		/// <summary>
		/// デストラクタ
		/// </summary>
		~IceMaterial();

		/// <summary>
		/// GPUに送るマテリアルのデータを取得
		/// </summary>
		IceMaterialData* GetMaterialData() { return materialData_; }

		/// <summary>
		/// マテリアルのバッファのGPU仮想アドレスを取得
		/// </summary>
		D3D12_GPU_VIRTUAL_ADDRESS GetGpuVirtualAddress() const { return materialBuffer_.GetGpuVirtualAddress(); }

		/// <summary>
		/// マテリアルのバッファを取得
		/// </summary>
		StructuredBuffer<IceMaterialData>& GetMaterialBuffer() { return materialBuffer_; }

		/// <summary>
		/// マテリアルのバッファのSRVインデックスを取得
		/// </summary>
		uint32_t GetMaterialSrvIndex() const { return materialBuffer_.GetSrvIndex(); }

	public:

		// マテリアルにデータを書き込む
		IceMaterialData* materialData_ = nullptr;

	private:
		// マテリアルデータ
		StructuredBuffer<IceMaterialData> materialBuffer_;
	};
}