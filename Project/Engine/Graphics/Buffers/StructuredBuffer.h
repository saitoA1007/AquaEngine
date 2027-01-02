#pragma once
#include <memory>
#include "Graphics/Resources/SrvResource.h"
#include "Graphics/Buffers/DynamicBuffer.h"
#include "Graphics/DirectX/CreateBufferResource.h"
#include "Graphics/Resources/ResourceGarbageCollector.h"

namespace GameEngine {

	/// <summary>
	/// 構造化バッファ用
	/// </summary>
	template <typename T>
	class StructuredBuffer : public SrvResource {
	public:
		StructuredBuffer() = default;

		/// <summary>
		/// SRVとUAVのインデックスを解放する
		/// </summary>
		~StructuredBuffer() {
			if (isCreated_) {
				data_ = nullptr;
				// srvの解放
				if (sSrvManager) {
					sSrvManager->ReleaseIndex(srvIndex_);

					if (enableUAV_) {
						sSrvManager->ReleaseIndex(uavIndex_);
					}
				}
			}
		}

		/// <summary>
		/// 要素数を指定してバッファを作成
		/// </summary>
		void Create(uint32_t numElements = 1, SrvHeapType type = SrvHeapType::kBuffer) {
			if (isCreated_) { return; }

			numElements_ = numElements;

			// CPUが書き込み、フレーム末尾にGPUへ転送されるバッファを作成
			dynamic_ = CreateDynamicBuffer(sizeof(T) * numElements_);
			resource_ = dynamic_->GetResourcePtr();
			data_ = dynamic_->GetData<T>().data();

			// SRVの作成
			CreateStructuredSrv(numElements_, sizeof(T), type);

			isCreated_ = true;
		}

		/// <summary>
		/// ByteAddressBuffer用の型を持たないバッファを、要素数を指定して作成
		/// </summary>
		/// <param name="numElements">要素数</param>
		/// <param name="type">ヒープの種類</param>
		void CreateTypeless(uint32_t numElements = 1, SrvHeapType type = SrvHeapType::kBuffer) {
			if (isCreated_) { return; }

			numElements_ = numElements;

			// 4バイト境界に切り上げたサイズを計算
			uint32_t bufferSize = ((sizeof(T) * numElements) + 3) & ~3;

			// CPUが書き込み、フレーム末尾にGPUへ転送されるバッファを作成
			dynamic_ = CreateDynamicBuffer(bufferSize);
			resource_ = dynamic_->GetResourcePtr();
			data_ = dynamic_->GetData<T>().data();

			// SRVのインデックスを取得
			srvIndex_ = sSrvManager->AllocateSrvIndex(type);
			// SRVの作成
			D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
			srvDesc.Format = DXGI_FORMAT_R32_TYPELESS;
			srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
			srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
			srvDesc.Buffer.FirstElement = 0;
			srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_RAW;
			srvDesc.Buffer.NumElements = bufferSize / 4;
			srvCpuHandle_ = sSrvManager->GetCPUHandle(srvIndex_);
			srvGpuHandle_ = sSrvManager->GetGPUHandle(srvIndex_);
			sDevice->CreateShaderResourceView(resource_.Get(), &srvDesc, srvCpuHandle_);

			isCreated_ = true;
		}

		/// <summary>
		/// 初期データを転送して、GPU専用のバッファを作成
		/// </summary>
		/// <param name="cmdList">コマンドリスト</param>
		/// <param name="data">転送する初期データ</param>
		/// <param name="type">ヒープの種類</param>
		void Create(ID3D12GraphicsCommandList4* cmdList, const std::vector<T>& data, SrvHeapType type = SrvHeapType::kBuffer) {
			if (isCreated_) { return; }

			numElements_ = static_cast<uint32_t>(data.size());
			size_t sizeInBytes = sizeof(T) * numElements_;

			// DEFAULTヒープのリソースを作成し、データを転送
			UploadToDefaultHeap(cmdList, data.data(), sizeInBytes);

			/// SRVの作成
			CreateStructuredSrv(numElements_, sizeof(T), type);

			/// UAVの作成
			uavIndex_ = CreateStructuredUav(numElements_, sizeof(T), type);
			uavGpuHandle_ = sSrvManager->GetGPUHandle(uavIndex_);

			// 作成直後はSRVとして読み取れる状態になっている
			isCreated_ = true;
			enableUAV_ = true;
			isSrvState_ = true;
		}

		/// <summary>
		/// コンピュートシェーダーで書き込むためのバッファを作成
		/// </summary>
		/// <param name="numElements">要素数</param>
		/// <param name="type">ヒープの種類</param>
		void CreateForUAV(uint32_t numElements, SrvHeapType type = SrvHeapType::kBuffer) {
			if (isCreated_) { return; }

			numElements_ = numElements;
			size_t sizeInBytes = sizeof(T) * numElements_;

			// 最初からuavとして作成
			resource_ = CreateBufferResource(
				sDevice,
				sizeInBytes,
				D3D12_HEAP_TYPE_DEFAULT,
				D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
				D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS
			);

			/// SRVの作成
			CreateStructuredSrv(numElements_, sizeof(T), type);

			/// UAVの作成
			uavIndex_ = CreateStructuredUav(numElements_, sizeof(T), type);
			uavGpuHandle_ = sSrvManager->GetGPUHandle(uavIndex_);

			// 状態フラグの設定
			isCreated_ = true;
			enableUAV_ = true;
			isSrvState_ = false;
		}

		// 解放する。
		void Release() {
			if (!isCreated_) { return; }
			data_ = nullptr;
			// srvの解放
			if (sSrvManager) {
				sSrvManager->ReleaseIndex(srvIndex_);
				if (enableUAV_) {
					sSrvManager->ReleaseIndex(uavIndex_);
				}
			}
			// GPUが参照し終わってから破棄する
			ResourceGarbageCollector::GetInstance().Add(std::move(resource_));
			dynamic_.reset();
			numElements_ = 0;
			enableUAV_ = false;
			isSrvState_ = false;
			isCreated_ = false;
		}

		/// <summary>
		/// CPUから書き込むデータの先頭を取得
		/// </summary>
		T* GetData() const { return data_; }

		/// <summary>
		/// 要素数を取得
		/// </summary>
		uint32_t GetNumElements() const { return numElements_; }

		// uav
		uint32_t GetUAVIndex() const { return uavIndex_; }
		CD3DX12_GPU_DESCRIPTOR_HANDLE GetUAVGpuHandle() const { return uavGpuHandle_; }

		// uavにリソース状態を遷移
		void TransitionUAV(ID3D12GraphicsCommandList4* cmdList) {
			if (!enableUAV_ || !isSrvState_) { return; }
			// 遷移
			TransitionResource(cmdList, resource_.Get(), D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

			isSrvState_ = false;
		}

		// uavからuavへ
		void BarrierUAVForUAV(ID3D12GraphicsCommandList4* cmdList) {
			UavBarrier(cmdList, resource_.Get());
		}

		// srvにリソースを遷移
		void TransitionSRV(ID3D12GraphicsCommandList4* cmdList) {
			if (!enableUAV_ || isSrvState_) { return; }
			// 遷移
			TransitionResource(cmdList, resource_.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

			isSrvState_ = true;
		}

	private:
		bool isCreated_ = false;

		// CPUが書き込むバッファの実体
		std::shared_ptr<DynamicBuffer> dynamic_;

		T* data_ = nullptr;
		uint32_t numElements_ = 0;

		// uav
		uint32_t uavIndex_ = 0;
		CD3DX12_GPU_DESCRIPTOR_HANDLE uavGpuHandle_{};
		bool enableUAV_ = false;

		bool isSrvState_ = false;
	};
}