#pragma once
#include "Graphics/Resources/GpuResource.h"
#include <cstdint>

namespace GameEngine {

	/// <summary>
	/// レイトレで使用する、1つのメッシュ分の加速構造
	/// </summary>
	class BLAS : public GpuResource {
	public:
		BLAS() = default;

		/// <summary>
		/// 構築用のバッファを、GPUが参照し終わってから破棄する
		/// </summary>
		~BLAS() {
			// GPUが参照し終わってから破棄する
			if (scratchBuffer_) {
				ResourceGarbageCollector::GetInstance().Add(std::move(scratchBuffer_));
			}
		}

		/// <summary>
		/// BLASを作成する
		/// </summary>
		void Create(ID3D12GraphicsCommandList4* cmdList,
			const D3D12_VERTEX_BUFFER_VIEW& vertexBufView, const D3D12_INDEX_BUFFER_VIEW& indexBufView,
			const uint32_t& totalVertices, const uint32_t& totalIndices, const bool& isUpdate);

		/// <summary>
		/// 更新処理
		/// </summary>
		/// <param name="cmdList"></param>
		void Update(ID3D12GraphicsCommandList4* cmdList, const D3D12_VERTEX_BUFFER_VIEW& vertexBufView);

		// インデックス数。ラスタライズで同じ三角形を描くときに使う
		uint32_t GetIndexCount() const { return indexCount_; }

	private:
		// インデックス数
		uint32_t indexCount_ = 0;
		// ジオメトリ情報
		D3D12_RAYTRACING_GEOMETRY_DESC geometryDesc_{};
		// 入力設定
		D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS inputs_{};
		// 構築用バッファ
		Microsoft::WRL::ComPtr<ID3D12Resource> scratchBuffer_;
	};
}