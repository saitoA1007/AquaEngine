#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>
#include<cstdint>

namespace GameEngine {

	/// <summary>
	/// スワップチェーンの作成と画面への提示をおこなうクラス
	/// </summary>
	class DXSwapChain final {
	public:

		DXSwapChain() = default;
		~DXSwapChain() = default;

		/// <summary>
		/// スワップチェーンを作成する
		/// </summary>
		/// <param name="hwnd">ウィンドウハンドル</param>
		/// <param name="width">幅</param>
		/// <param name="height">高さ</param>
		/// <param name="dxgiFactory">DXGIファクトリー</param>
		/// <param name="commandQueue">コマンドキュー</param>
		void Initialize(HWND hwnd, uint32_t width, uint32_t height, IDXGIFactory7* dxgiFactory, ID3D12CommandQueue* commandQueue);

		/// <summary>
		/// スワップチェーンの設定を取得
		/// </summary>
		DXGI_SWAP_CHAIN_DESC1 GetSwapChainDesc() const { return swapChainDesc_; }

		/// <summary>
		/// 垂直同期を待って、バックバッファを画面に表示する
		/// </summary>
		void Present();

		/// <summary>
		/// スワップチェーンを取得
		/// </summary>
		IDXGISwapChain4* GetSwapChain() const { return swapChain_.Get(); }

		/// <summary>
		/// 現在のバックバッファの番号を取得
		/// </summary>
		uint32_t GetBackBufferIndex() const { return static_cast<uint32_t>(swapChain_->GetCurrentBackBufferIndex()); }

	private:

		Microsoft::WRL::ComPtr<IDXGISwapChain4> swapChain_;

		DXGI_SWAP_CHAIN_DESC1 swapChainDesc_{};
	};
}

