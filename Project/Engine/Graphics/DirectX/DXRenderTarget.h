#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include<cstdint>

namespace GameEngine {

	/// <summary>
	/// スワップチェーン用のレンダーターゲットとディスクリプタヒープを管理するクラス
	/// </summary>
	class DXRenderTarget final {
	public:

		DXRenderTarget() = default;
		~DXRenderTarget() = default;

		/// <summary>
		/// RTV、DSVのヒープと、スワップチェーンのRTVを作成する
		/// </summary>
		/// <param name="device">デバイス</param>
		/// <param name="swapChain">スワップチェーン</param>
		void Initialize(ID3D12Device* device,IDXGISwapChain4* swapChain);

		/// <summary>
		/// 指定したバックバッファのRTVハンドルを取得
		/// </summary>
		/// <param name="index">バックバッファの番号</param>
		D3D12_CPU_DESCRIPTOR_HANDLE GetSwapChainRTVHandle(const uint32_t& index) const { return rtvHandles_[index]; }

		/// <summary>
		/// 指定したバックバッファのリソースを取得
		/// </summary>
		/// <param name="index">バックバッファの番号</param>
		ID3D12Resource* GetSwapChainResource(const uint32_t& index) const { return swapChainResources_[index].Get(); }

		/// <summary>
		/// RTV、DSVのディスクリプタヒープを取得
		/// </summary>
		ID3D12DescriptorHeap* GetRTVHeap() const { return rtvHeap_.Get(); }
		ID3D12DescriptorHeap* GetDSVHeap() const { return dsvHeap_.Get(); }

		/// <summary>
		/// RTV、DSVのディスクリプタのサイズを取得
		/// </summary>
		uint32_t GetRTVDescriptorSize() const { return descriptorSizeRTV_; }
		uint32_t GetDSVDescriptorSize() const { return descriptorSizeDSV_; }

	private:

		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvHeap_;
		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvHeap_;

		uint32_t descriptorSizeRTV_ = 0;
		uint32_t descriptorSizeDSV_ = 0;

		static const uint32_t kSwapChainBufferCount = 2;
		D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles_[kSwapChainBufferCount] = {};
		Microsoft::WRL::ComPtr<ID3D12Resource> swapChainResources_[kSwapChainBufferCount];
	};
}

