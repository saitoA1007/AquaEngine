#pragma once
#include "Graphics/Resources/SrvResource.h"
#include "Graphics/DirectX/Memory/RtvManager.h"
#include "Graphics/DirectX/Memory/DsvManager.h"
#include "Math/Vector4.h"
#include "Graphics/Debug/DebugName.h"
#include "Graphics/RenderPass/RenderFormat.h"
#include <string>

namespace GameEngine {

	// 描画タイプ
	enum class RenderTextureMode {
		kRtvOnly,    // RTVのみ
		kDsvOnly,    // Dsvのみ
		kRtvAndDsv,  // RTVとDSV
		kUavOnly,    // ComputeShader/Raytracing用
		kRtvAndUav,  // 描画情報とUav両方

		kMaxCount
	};

	// リソースの現在の状態を追跡する列挙型
	enum class ColorResourceState {
		kShaderResource,   // D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE
		kRenderTarget,     // D3D12_RESOURCE_STATE_RENDER_TARGET
		kUnorderedAccess,  // D3D12_RESOURCE_STATE_UNORDERED_ACCESS
	};

	/// <summary>
	/// 描画先として使用し、シェーダーからも参照できるテクスチャ
	/// </summary>
	class RenderTexture : public SrvResource {
	public:
		RenderTexture() = default;

		/// <summary>
		/// 深度リソースの破棄と、RTV、SRV、DSV、UAVのインデックスの解放をおこなう
		/// </summary>
		~RenderTexture();

		/// <summary>
		/// RTVとDSVの管理機能を設定する
		/// </summary>
		/// <param name="rtvManager">RTVの管理機能</param>
		/// <param name="dsvManager">DSVの管理機能</param>
		static void StaticInitialize(RtvManager* rtvManager, DsvManager* dsvManager) {
			sRtvManager = rtvManager;
			sDsvManager = dsvManager;
		}

		/// <summary>
		/// モードに合わせて、カラー、深度、UAVのリソースを作成する
		/// </summary>
		/// <param name="width">幅</param>
		/// <param name="height">高さ</param>
		/// <param name="mode">作成するリソースの種類</param>
		/// <param name="colorFormat">カラーのフォーマット</param>
		/// <param name="clearColor">クリアする色</param>
		void Create(
			uint32_t width, uint32_t height,
			RenderTextureMode mode = RenderTextureMode::kRtvAndDsv,
			DXGI_FORMAT colorFormat = kSceneColorFormat,
			const Vector4& clearColor = {0.2f,0.2f,0.2f,1.0f}
		);

		// RTV状態へ遷移
		void TransitionToRenderTarget(ID3D12GraphicsCommandList* commandList);
		// SRV状態へ遷移
		void TransitionToShaderResource(ID3D12GraphicsCommandList* commandList);
		// UAV状態へ遷移
		void TransitionToUnorderedAccess(ID3D12GraphicsCommandList* commandList);

		// UAV書き込み後にGPU側の書き込みを完了させるバリアを挿入する
		void InsertUavBarrier(ID3D12GraphicsCommandList* commandList);

		/// <summary>
		/// RTVハンドルを取得
		/// </summary>
		D3D12_CPU_DESCRIPTOR_HANDLE& GetRtvHandle() { return rtvHandle_; }

		/// <summary>
		/// カラーのGPU用SRVハンドルを取得
		/// </summary>
		CD3DX12_GPU_DESCRIPTOR_HANDLE GetSrvGpuHandle() { return srvGpuHandle_; }

		/// <summary>
		/// DSVハンドルを取得
		/// </summary>
		D3D12_CPU_DESCRIPTOR_HANDLE& GetDsvHandle() { return dsvHandle_; }

		/// <summary>
		/// カラーの、GPU用とCPU用のUAVハンドルを取得
		/// </summary>
		CD3DX12_GPU_DESCRIPTOR_HANDLE GetUavGpuHandle() const { return uavGpuHandle_; }
		D3D12_CPU_DESCRIPTOR_HANDLE GetUavCpuHandle() const { return uavCpuHandle_; }

		/// <summary>
		/// RTVインデックスを取得
		/// </summary>
		uint32_t GetRtvIndex() const { return rtvIndex_; }

		/// <summary>
		/// カラーのSRVインデックスを取得
		/// </summary>
		uint32_t GetSrvIndex() { return srvIndex_; }

		/// <summary>
		/// カラーのUAVインデックスを取得
		/// </summary>
		uint32_t GetUavIndex() const { return uavIndex_; }

		/// <summary>
		/// 深度のSRVインデックスを取得
		/// </summary>
		uint32_t GetDepthSrvIndex() const { return depthSrvIndex_; }

		/// <summary>
		/// テクスチャの幅と高さを取得
		/// </summary>
		uint32_t GetWidth() const { return width_; }
		uint32_t GetHeight() const { return height_; }

		/// <summary>
		/// 作成したリソースの種類を表すモードを取得
		/// </summary>
		RenderTextureMode GetMode() const { return mode_; }

		/// <summary>
		/// カラーリソースの現在の状態を取得
		/// </summary>
		ColorResourceState GetColorState() const { return colorState_; }

		/// <summary>
		/// PIX、デバッグレイヤー上で識別できるように名前を設定する
		/// </summary>
		/// <param name="name">レンダーパス名</param>
		void SetDebugNames(const std::string& name);
	private:
		RenderTexture(const RenderTexture&) = delete;
		RenderTexture& operator=(const RenderTexture&) = delete;
		RenderTexture(RenderTexture&&) = delete;
		RenderTexture& operator=(RenderTexture&&) = delete;

		static RtvManager* sRtvManager;
		static DsvManager* sDsvManager;

		// カラーリソース
		uint32_t rtvIndex_ = 0;
		uint32_t srvIndex_ = 0;
		// rtvハンドル
		D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle_;
		// srvハンドル
		CD3DX12_GPU_DESCRIPTOR_HANDLE srvGpuHandle_;
		// クリアカラー
		Vector4 clearColor_ = { 0.2f,0.2f,0.2f,1.0f };

		// UAVリソース
		uint32_t uavIndex_ = 0;
		D3D12_CPU_DESCRIPTOR_HANDLE   uavCpuHandle_ = {};
		CD3DX12_GPU_DESCRIPTOR_HANDLE uavGpuHandle_ = {};

		// 深度リソース
		Microsoft::WRL::ComPtr<ID3D12Resource> depthResource_ = nullptr;
		uint32_t dsvIndex_ = 0;
		uint32_t depthSrvIndex_ = 0;
		// dsvハンドル
		D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle_;
		CD3DX12_GPU_DESCRIPTOR_HANDLE   depthSrvGpuHandle_ = {};

		uint32_t width_ = 0;
		uint32_t height_ = 0;
		// 通常描画
		RenderTextureMode mode_ = RenderTextureMode::kRtvAndDsv;
		ColorResourceState colorState_ = ColorResourceState::kShaderResource;
		// 深度リソース用の状態フラグ
		bool isDepthTarget_ = false;
	private:

		/// <summary>
		/// カラーリソースとそのRTV,SRVを作成する
		/// </summary>
		/// <param name="width"></param>
		/// <param name="height"></param>
		/// <param name="format"></param>
		void CreateColorTarget(uint32_t width, uint32_t height, DXGI_FORMAT format);

		/// <summary>
		/// UAV専用リソースとUAV,SRVを作成する
		/// </summary>
		void CreateUavTarget(uint32_t width, uint32_t height, DXGI_FORMAT format);

		/// <summary>
		/// 深度リソースとそのDSV,SRVを作成する
		/// </summary>
		/// <param name="width"></param>
		/// <param name="height"></param>
		void CreateDepthTarget(uint32_t width, uint32_t height);

		/// <summary>
		/// SRGBフォーマットをUAV互換のリニアフォーマットに変換する。
		/// </summary>
		static DXGI_FORMAT ToUavCompatibleFormat(DXGI_FORMAT format);
	};
}