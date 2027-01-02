#pragma once
#include <d3d12.h>
#include <wrl.h>

#include "Graphics/DirectX/Memory/SrvManager.h"

#include "3D/Model/Model.h"
#include "3D/Transform/WorldTransform.h"
#include "3D/Transform/WorldTransforms.h"
#include "3D/Fracture/FractureInstance.h"

namespace GameEngine {

	class FrameUploader;

	/// <summary>
	/// 3Dモデルの描画コマンドを発行するクラス
	/// </summary>
	class ModelRenderer {
	public:
		ModelRenderer() = default;
		~ModelRenderer() = default;

		/// <summary>
		/// 静的初期化
		/// </summary>
		/// <param name="commandList"></param>
		/// <param name="frameUploader">WorldTransformの行列を描画ごとに書き込むアップロード領域</param>
		static void StaticInitialize(ID3D12GraphicsCommandList* commandList,SrvManager* srvManager, FrameUploader* frameUploader);

		/// <summary>
		/// カメラを設定する
		/// </summary>
		/// <param name="cameraAddress">カメラ定数のGPUアドレス。このフレームの中でだけ有効なもの</param>
		static void SetCamera(D3D12_GPU_VIRTUAL_ADDRESS cameraAddress);

	public:

		/// <summary>
		/// 生成したモデルを描画
		/// </summary>
		/// <param name="worldMatrix">ワールド行列</param>
		/// <param name="directionalLightResource">光源</param>
		/// <param name="material">マテリアル : 何の書かなければデフォルトのマテリアルを適応</param>
		/// <param name="localMatrix">個体ごとのローカル行列 : nullptrならモデルが持つローカル行列を使う</param>
		static void Draw(const Model* model, WorldTransform& worldTransform, const GpuResource* material = nullptr, const Matrix4x4* localMatrix = nullptr);

		/// <summary>
		/// 生成したモデルの複数描画
		/// </summary>
		/// <param name="worldTransforms"></param>
		/// <param name="textureHandle"></param>
		/// <param name="VPMatrix"></param>
		/// <param name="material"></param>
		static void DrawInstancing(const Model* model, const uint32_t& numInstance, WorldTransforms& worldTransforms, const GpuResource* material = nullptr);

		/// <summary>
		/// WBOITを使って、複数の半透明モデルを描画
		/// </summary>
		/// <param name="model">描画するモデル</param>
		/// <param name="numInstance">描画する数</param>
		/// <param name="worldTransforms">描画する全てのワールド行列</param>
		/// <param name="wboit">WBOITの定数バッファ</param>
		/// <param name="material">使用するマテリアルのバッファ。nullptrの場合はモデルのマテリアルを使う</param>
		static void DrawWboitInstancing(const Model* model, const uint32_t& numInstance, WorldTransforms& worldTransforms, const GpuResource* wboit,const GpuResource* material = nullptr);

		/// <summary>
		/// コンピュートシェーダーで更新したパーティクルを描画
		/// </summary>
		/// <param name="model">描画するモデル</param>
		/// <param name="numInstance">描画する数</param>
		/// <param name="particle">パーティクルのデータ</param>
		/// <param name="camera">カメラの定数バッファ</param>
		static void DrawParticleCS(const Model* model, const uint32_t& numInstance, const SrvResource* particle, const GpuResource* camera);

		// 破片を描画
		static void DrawFracture(const Model* model, FractureInstance& fractureInstance, ID3D12CommandSignature* sig, GpuResource* lightGroupResource, const GpuResource* material = nullptr);

		/// <summary>
		/// ランタイムカットで作った破片をExecuteIndirectで描画
		/// </summary>
		/// <param name="fractureInstance">描画する破片</param>
		/// <param name="sig">ExecuteIndirectで使うコマンドシグネチャ</param>
		/// <param name="lightGroupResource">ライトの定数バッファ</param>
		/// <param name="material">使用するマテリアルのバッファ</param>
		static void DrawRuntimeCutFragments(FractureInstance& fractureInstance, ID3D12CommandSignature* sig, GpuResource* lightGroupResource, const GpuResource* material);

		/// <summary>
		/// グリッドを描画
		/// </summary>
		static void DrawGrid(const Model* model, WorldTransform& worldTransform);

		/// <summary>
		/// デバック用のライン描画
		/// </summary>
		/// <param name="vertexView"></param>
		static void DrawDebugLine(const D3D12_VERTEX_BUFFER_VIEW& vertexView,const uint32_t& totalVertices);

		/// <summary>
		/// アニメーションのあるモデルを描画
		/// </summary>
		/// <param name="worldTransform"></param>
		/// <param name="VPMatrix"></param>
		/// <param name="material"></param>
		/// <param name="skinCluster">個体ごとの骨行列パレット : nullptrならモデルが持つパレットを使う</param>
		static void DrawAnimation(const Model* model, WorldTransform& worldTransform, GpuResource* lightGroupResource,const GpuResource* material = nullptr, const SkinCluster* skinCluster = nullptr);

		/// <summary>
		/// モデルに光源を適応させる
		/// </summary>
		/// <param name="directionalLightResource"></param>
		static void DrawLight(GpuResource* lightGroupResource);

		/// <summary>
		/// スカイボックスの描画
		/// </summary>
		/// <param name="model"></param>
		/// <param name="worldTransform"></param>
		/// <param name="material"></param>
		static void DrawSkybox(const Model* model, WorldTransform& worldTransform, const GpuResource* material = nullptr);

		/// <summary>
		/// シャドウマップ用の描画処理
		/// </summary>
		/// <param name="model"></param>
		/// <param name="worldTransform"></param>
		static void DrawShadowMap(const Model* model, WorldTransform& worldTransform);

		/// <summary>
		/// レイトレーシングで描画
		/// </summary>
		/// <param name="model"></param>
		/// <param name="worldTransform"></param>
		static void DrawRaytracing(const Model* model, WorldTransform& worldTransform);

	private:

		// コマンドリスト
		static ID3D12GraphicsCommandList* sCommandList;

		// srv
		static SrvManager* sSrvManager;

		// カメラ定数のGPUアドレス
		static D3D12_GPU_VIRTUAL_ADDRESS sCameraAddress;

		// フレームごとのアップロード領域
		static FrameUploader* sFrameUploader;

	private:

		/// <summary>
		/// メッシュの頂点・インデックスバッファとトポロジーを設定
		/// </summary>
		/// <param name="mesh"></param>
		static void BindMesh(const Mesh& mesh);

		/// <summary>
		/// メッシュを描画。インデックスがなければ頂点だけで描画する
		/// </summary>
		/// <param name="mesh"></param>
		/// <param name="instanceCount">描画するインスタンス数</param>
		static void DrawMesh(const Mesh& mesh, uint32_t instanceCount);

		/// <summary>
		/// マテリアルを設定
		/// </summary>
		/// <param name="rootIndex">マテリアルを割り当てるルートパラメータの番号</param>
		/// <param name="model"></param>
		/// <param name="materialName">デフォルトのマテリアルの名前</param>
		/// <param name="material">nullptrならモデルが持つデフォルトのマテリアルを使う</param>
		static void BindMaterial(uint32_t rootIndex, const Model* model, const std::string& materialName, const GpuResource* material);
	};
}
