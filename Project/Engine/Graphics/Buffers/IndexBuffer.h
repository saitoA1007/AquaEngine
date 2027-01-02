#pragma once
#include <vector>
#include "Graphics/Resources/SrvResource.h"
#include "Graphics/DirectX/CreateBufferResource.h"

namespace GameEngine {

	/// <summary>
	/// インデックスデータ用クラス
	/// </summary>
	class IndexBuffer : public SrvResource {
	public:
		/// <summary>
		/// SRVのインデックスを解放する
		/// </summary>
		~IndexBuffer() {
			if (isCreated_) {
				// SRV インデックス解放
				if (sSrvManager) {
					sSrvManager->ReleaseIndex(srvIndex_);
				}
				isCreated_ = false;
			}
		}

		/// <summary>
		/// インデックスのデータからインデックスバッファを作成する
		/// </summary>
		/// <param name="indices">インデックスのデータ</param>
		void Create(const std::vector<uint32_t>& indices) {
			// インデックス数を取得
			totalIndices_ = static_cast<uint32_t>(indices.size());

			// インデックスバッファを作成
			resource_ = CreateBufferResource(sDevice, sizeof(uint32_t) * totalIndices_);
			// リソースの先頭のアドレスから使う
			indexBufferView_.BufferLocation = resource_->GetGPUVirtualAddress();
			// 使用するリソースのサイズはインデックス6つ分のサイズ
			indexBufferView_.SizeInBytes = sizeof(uint32_t) * totalIndices_;
			// インデックスはuint32_tとする
			indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

			// インデックスデータを生成
			uint32_t* indexData = nullptr;
			resource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData));
			// インデックスデータをコピー
			std::memcpy(indexData, indices.data(), sizeof(uint32_t) * totalIndices_);

			// UnMapする
			resource_->Unmap(0, nullptr);
			indexData = nullptr;

			/// SRVの作成
			CreateStructuredSrv(totalIndices_, sizeof(uint32_t), SrvHeapType::kBuffer);

			isCreated_ = true;
		}

		// ビューを取得
		const D3D12_INDEX_BUFFER_VIEW& GetView() const { return indexBufferView_; }

		// インデックス数
		uint32_t GetTotalIndices() const { return totalIndices_; }

	private:
		// インデックスバッファビュー
		D3D12_INDEX_BUFFER_VIEW indexBufferView_{};
		// 頂点数
		uint32_t totalIndices_ = 0;

		bool isCreated_ = false;
	};
}