#pragma once
#include "Graphics/Raytracing/RayLibShaderCompiler.h"
#include "Graphics/Raytracing/StateObjectBuilder.h"
#include "Graphics/Raytracing/ShaderTableBuilder.h"
#include "Graphics/DirectX/Memory/SrvManager.h"

namespace GameEngine {

	namespace AppHitGroups {
		static const std::wstring kDefaultModel = L"DefaultModel";
		static const std::wstring kIceModel = L"IceModel";
	}

	// レイトレで使用するリソースのヒープインデックス
	struct RaytracingGlobalIndices {
		uint32_t tlas;        // TLAS
		uint32_t bufferRefs;  // BufferRefのStructuredBuffer
		uint32_t output;      // 出力画像(UAV)
		uint32_t depthOutput; // 出力深度(UAV)
		uint32_t skybox;      // 背景のキューブマップ
	};

	// グローバルルートシグネチャのパラメータ番号
	enum class RaytracingRootParam : uint32_t {
		kIndices, // ヒープインデックス
		kCamera,  // カメラ
		kLight,   // ライト
	};

	/// <summary>
	/// DispatchRaysによるレイトレーシングの描画パイプライン
	/// </summary>
	class RaytracingPipeline {
	public:
		RaytracingPipeline() = default;
		~RaytracingPipeline() = default;

		// 初期化
		void Initialize(ID3D12Device5* device, SrvManager* srvManager, DXC* dxc);

		// シェーダーテーブルを作成
		void CreateShaderTable();

	public:

		/// <summary>
		/// DispatchRaysの設定を取得
		/// </summary>
		const D3D12_DISPATCH_RAYS_DESC& GetDispatchRayDesc() const { return dispatchRayDesc_; }

		/// <summary>
		/// ステートオブジェクトを取得
		/// </summary>
		ID3D12StateObject* GetStateObject() const { return stateObject_.Get(); }

		/// <summary>
		/// グローバルルートシグネチャを取得
		/// </summary>
		ID3D12RootSignature* GetGlobalRootSignature() const {return rootSignatureGlobal_.Get();}

	private:
		ID3D12Device5* device_ = nullptr;
		// srv管理機能
		SrvManager* srvManager_ = nullptr;

		// レイトレーシング用のhlslをコンパイルする機能
		RayLibShaderCompiler rayLibShaderCompiler_;

		// ステートオブジェクトの生成機能
		StateObjectBuilder stateObjectBuilder_;
		Microsoft::WRL::ComPtr<ID3D12StateObject> stateObject_;

		// シェーダーテーブル作成機能
		ShaderTableBuilder shaderTableBuilder_;

		// レイトレーシングを開始する時に衣装する構造体
		D3D12_DISPATCH_RAYS_DESC dispatchRayDesc_;

		// ルートシグネチャ
		Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignatureGlobal_;

	private:

		// グローバルルートシグネチャを作成
		void CreateGlobalRootsignature();

		// ステートオブジェクトを作成
		void CreateStateObject();
	};
}