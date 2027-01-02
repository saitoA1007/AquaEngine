#pragma once
#include <d3d12.h>
#include <wrl.h>
#include"Externals/DirectXTex/d3dx12.h"
#include"Graphics/DirectX/Memory/SrvManager.h"

namespace GameEngine {

	/// <summary>
	/// 深度ステンシルのリソースとビューを作成するクラス
	/// </summary>
	class DXDepthStencil final {
	public:

		DXDepthStencil() = default;
		~DXDepthStencil() = default;

		/// <summary>
		/// 深度バッファと、そのDSVとSRVを作成する
		/// </summary>
		/// <param name="device">デバイス</param>
		/// <param name="dsvHeap">DSV用のディスクリプタヒープ</param>
		/// <param name="width">幅</param>
		/// <param name="height">高さ</param>
		/// <param name="srvManager">SRVの管理機能</param>
		void Initialize(ID3D12Device* device, ID3D12DescriptorHeap* dsvHeap, uint32_t width, uint32_t height, SrvManager* srvManager);

		/// <summary>
		/// 深度バッファのGPU用SRVハンドルを取得
		/// </summary>
		CD3DX12_GPU_DESCRIPTOR_HANDLE GetSRVHandle() const { return depthSRVHandle_; }

		/// <summary>
		/// 深度バッファのリソースを取得
		/// </summary>
		ID3D12Resource* GetResource() const { return depthStencilResource_.Get(); }

	private:
		Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;

		// 深度値を取得するためのSRVハンドル
		CD3DX12_GPU_DESCRIPTOR_HANDLE depthSRVHandle_;
	};
}

