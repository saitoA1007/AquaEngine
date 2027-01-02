#pragma once
#include <vector>
#include <map>
#include <unordered_map>

#include "Graphics/PSO/DrawPsoData.h"
#include "Renderer/Queue/DrawRequest.h"
#include "Graphics/RenderPass/RenderPassController.h"
#include "Renderer/Queue/RenderQueue.h"
#include "Graphics/Raytracing/TLAS.h"
#include "Graphics/Raytracing/RtaoSettings.h"
#include "Graphics/Raytracing/TextureLodSettings.h"
#include "Graphics/Raytracing/CausticSettings.h"
#include "Graphics/Raytracing/IceAbsorptionSettings.h"

namespace GameEngine {

	// 前方宣言
	class PSOManager;
	class BufferRefManager;
	class RaytracingPipeline;
	class RayQueryPipeline;
	class FrameUploader;

	/// <summary>
	/// 溜めた描画コマンドを、レイトレ、ラスタライズ、半透明、2Dの順に実行してシーンを描画するクラス
	/// </summary>
	class SceneRenderManager {
	public:

		/// <summary>
		/// 描画に使う機能を受け取り、描画パス、PSO、TLASを用意する
		/// </summary>
		/// <param name="commandList">コマンドリスト</param>
		/// <param name="srvManager">SRVの管理機能</param>
		/// <param name="psoManager">PSOの管理機能</param>
		/// <param name="renderPassController">レンダーパスの管理機能</param>
		/// <param name="raytracingPipeline">DXRのレイトレーシングのパイプライン</param>
		/// <param name="rayQueryPipeline">RayQueryのレイトレーシングのパイプライン</param>
		/// <param name="bufferRefManager">参照用データの管理機能</param>
		/// <param name="renderQueue">描画の登録先</param>
		/// <param name="frameUploader">フレームごとのデータの転送機能</param>
		void Initialize(ID3D12GraphicsCommandList4* commandList, SrvManager* srvManager, PSOManager* psoManager, RenderPassController* renderPassController,
			RaytracingPipeline* raytracingPipeline, RayQueryPipeline* rayQueryPipeline, BufferRefManager* bufferRefManager, RenderQueue* renderQueue, FrameUploader* frameUploader);

		// フレーム開始前処理
		void Begin();

		// 描画コマンドを解放する
		void Execute();

		// レイトレーシングをRayQueryでおこなうか
		void SetUseRayQuery(bool useRayQuery);
		bool GetUseRayQuery() const { return useRayQuery_; }

		// RTAOの設定
		void SetRtaoSettings(const RtaoSettings& settings) { rtaoSettings_ = settings; }
		// テクスチャのLODの設定
		void SetTextureLodSettings(const TextureLodSettings& settings) { textureLodSettings_ = settings; }
		// コースティクスの設定
		void SetCausticSettings(const CausticSettings& settings) { causticSettings_ = settings; }
		// 氷の吸収の設定
		void SetIceAbsorptionSettings(const IceAbsorptionSettings& settings) { iceAbsorptionSettings_ = settings; }

	private:
		ID3D12GraphicsCommandList4* commandList_ = nullptr;
		RenderPassController* renderPassController_ = nullptr;
		RaytracingPipeline* raytracingPipeline_ = nullptr;
		RayQueryPipeline* rayQueryPipeline_ = nullptr;
		SrvManager* srvManager_ = nullptr;
		BufferRefManager* bufferRefManager_ = nullptr;
		RenderQueue* renderQueue_ = nullptr;
		// フレームごとのアップロード領域
		FrameUploader* frameUploader_ = nullptr;

		// 破片の描画に使用するコマンドルートシグネチャ。後で配置の変更をする
		ID3D12CommandSignature* fractureCommandSignature_ = nullptr;
		ID3D12CommandSignature* iceFractureCommandSignature_ = nullptr;

		// 描画パスの実行順
		std::vector<std::string> passExecuteOrder_;

		// psoのリスト
		std::unordered_map<std::string, DrawPsoData> psoList_;

		// レイトレーシング用の描画モデル管理
		TLAS tlas_;

		// レイトレーシングでの最大描画数
		uint32_t maxRayInstanceNum_ = 200;

		// 現在のpso
		std::string currentPsoName_;

		// 最終的に画面に描画させるパスの名前
		std::string finalPassName_ = "";
		// ラスタライズ描画で最終的に描画させるパス
		std::string rasterizeFinalPassName_ = "";
		// レイトレ描画で最終的に描画させるパス
		std::string raytracingFinalPassName_ = "";
		// UIを描画するパス
		const std::string uiPassName_ = "UIPass";
		// RayQueryの1次ヒットを求めるVisibility Bufferのパス
		static constexpr const char* kVisibilityPassName = "RQVisibilityPass";

		// 描画の有効状態
		bool enableDrawRaytracing_ = false;

		// このフレームで使うカメラ定数のGPUアドレス。Executeの最初にフレーム用の領域へ書き込む
		D3D12_GPU_VIRTUAL_ADDRESS cameraAddress_ = 0;
		bool enableDrawRasterize_ = false;
		bool enableDrawRasterizeTranslucent_ = false;

		// RayQueryで描画するか
		bool useRayQuery_ = false;
		// RTAOの設定
		RtaoSettings rtaoSettings_;
		// テクスチャのLODの設定
		TextureLodSettings textureLodSettings_;
		// コースティクスの設定
		CausticSettings causticSettings_;
		// 氷の吸収の設定
		IceAbsorptionSettings iceAbsorptionSettings_;

	private:

		// パスの実行順を登録
		void RegisterPassOrder(const std::vector<std::string>& order) {
			passExecuteOrder_ = order;
		}

		/// <summary>
		/// PSOManagerから名前を指定して動的に登録する。
		/// </summary>
		void RegisterPSO(const std::string& name, PSOManager* psoManager);

		/// <summary>
		/// 使用するPSOを登録する
		/// </summary>
		/// <param name="psoManager"></param>
		void RegisterPSOs(PSOManager* psoManager);

		/// <summary>
		/// 使用するレンダーパスを作成する
		/// </summary>
		void CreateRenderPasses();

		// 文字列キーでPSOをセット
		void PreDraw(const std::string& psoName);

		// 描画コマンドを解放
		void Execute3dRequest(const Draw3dRequest& request);
		void Execute2dRequest(const Draw2dRequest& request);

		// レイトレーシングの描画
		void DrawRaytracing();

		// RayQueryによるレイトレーシングの描画
		void DrawRayQuery();

		// ラスタライズの描画コマンドを解放
		void RasterizeExecute();

		// ラスタライズの半透明描画コマンドを解放
		void RasterizeTranslucentExecute();

		// レイトレの描画コマンドを解放
		void RaytracingExecute();

		// 2Dのスプライトを描画。UIパスに描いてポストエフェクトで合成する
		void Draw2dExecute();

		// レイトレとラスタライズの描画を合成する
		void LightingComposite();

		// 深度値をコピーする
		void CopyRaytracingDepth();

		/// <summary>
		/// WBOITで描画した半透明を合成する
		/// </summary>
		void Composite();

		// ヘルパー

		// 描画コマンドが無いパスをクリア
		void ClearPassOnly(const std::string& passName);
	};
}
