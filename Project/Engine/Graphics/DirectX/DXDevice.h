#pragma once
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>

namespace GameEngine {

	/// <summary>
	/// DXGIファクトリーとD3D12デバイスを作成するクラス
	/// </summary>
	class DXDevice final {
	public:
		DXDevice() = default;
		~DXDevice() = default;

		/// <summary>
		/// ファクトリーとデバイスを作成する
		/// </summary>
		void Initialize();

		/// <summary>
		/// デバイスを取得
		/// </summary>
		ID3D12Device5* GetDevice() const { return device_.Get(); }

		/// <summary>
		/// DXGIファクトリーを取得
		/// </summary>
		IDXGIFactory7* GetFactory() const { return dxgiFactory_.Get(); }

		// RayQueryが使用出来るか
		bool IsRayQuerySupported() const { return raytracingTier_ >= D3D12_RAYTRACING_TIER_1_1; }

	private:

		Microsoft::WRL::ComPtr<IDXGIFactory7> dxgiFactory_;
		Microsoft::WRL::ComPtr<ID3D12Device5> device_;

		// 対応しているレイトレーシングのTier
		D3D12_RAYTRACING_TIER raytracingTier_ = D3D12_RAYTRACING_TIER_NOT_SUPPORTED;

	private:

		/// <summary>
		/// ファクトリーを作成
		/// </summary>
		void CreateFactory();

		/// <summary>
		/// デバイスを作成
		/// </summary>
		void CreateDevice();

		/// <summary>
		/// レイトレーシングが使用出来るか確認する
		/// </summary>
		void CheckRaytracingEnable();

#ifdef _DEBUG

		/// <summary>
		/// デバックレイヤーを作成
		/// </summary>
		void CreateDebugLayer();

		/// <summary>
		/// DREDを有効化する。
		/// </summary>
		void EnableDRED();
#endif
	};
}

