#pragma once
#include <memory>
#include <unordered_map>
#include <string>
#include <vector>
#include "Graphics/RenderPass/RenderPass.h"
#include "Graphics/RenderPass/RenderTextureManager.h"
#include "Graphics/Debug/PixMarker.h"
#include "Common/ScreenSize.h"

namespace GameEngine {

	/// <summary>
	/// 名前で登録したレンダーパスの切り替えを管理するクラス
	/// </summary>
	class RenderPassController final {
	public:
		RenderPassController() = default;
		~RenderPassController() = default;

		// 初期化処理
		void Initialize(RenderTextureManager* renderTextureManager, ID3D12GraphicsCommandList* commandList);

		// パスを作成する
		void AddPass(const std::string& name, RenderTextureMode mode = RenderTextureMode::kRtvAndDsv,uint32_t wid = kRenderWidth, uint32_t hei = kRenderHeight,
			const Vector4& clearColor = { 0.2f,0.2f,0.2f,1.0f }, DXGI_FORMAT colorFormat = kSceneColorFormat);

		// 描画前に呼び出す
		void PrePass(const std::string& name);
		void PrePass(const std::vector<std::string>& names,const std::string& dsvName = "");

		/// <summary>
		/// 描画後に呼び出す。PrePassと必ずペアで使う
		/// </summary>
		/// <param name="name">パス名</param>
		void PostPass(const std::string& name);

		/// <summary>
		/// 指定したパスを、描画後にUAVとして書き込める状態へ遷移する
		/// </summary>
		/// <param name="name">パス名</param>
		void SwitchToUAV(const std::string& name);

		/// <summary>
		/// 指定したパスのUAVへの書き込みが終わるのを待つバリアを挿入する
		/// </summary>
		/// <param name="name">パス名</param>
		void InsertUavBarrier(const std::string& name);

		// 指定したパスの深度だけを描画先に設定する。深度をコピーする時に使う
		void SetOnlyDsvRenderTarget(const std::string& name);
		// レンダーパスのクリアをおこなう
		void ClearRenderPass(const std::string& name);

		// 描画の最終パスの設定
		void SetSceneFinalPass(const std::string& name);
		const std::string& GetSceneFinalPass() const { return sceneFinalPassName_; }

		// ポストエフェクトの最終パスの設定
		void SetPostProcessFinalPass(const std::string& name);
		const std::string& GetPostProcessFinalPass() const { return postProcessFinalPassName_; }

		// UIを描画するパスの設定。ポストエフェクトで合成する
		void SetUIPass(const std::string& name) { uiPassName_ = name; }
		const std::string& GetUIPass() const { return uiPassName_; }

		// 最終的に画面に出すためのパスの設定
		void SetPresentPass(const std::string& name);
		const std::string& GetPresentPass() const { return presentPassName_; }

		// 描画範囲を設定
		void SetDrawRange(const std::string& name, const uint32_t& width, const uint32_t& height, const uint32_t& left = 0, const uint32_t& top = 0);

		/// <summary>
		/// 指定したパスのカラーのGPU用SRVハンドルを取得
		/// </summary>
		/// <param name="name">パス名</param>
		CD3DX12_GPU_DESCRIPTOR_HANDLE GetSrvHandle(const std::string& name);

		/// <summary>
		/// 指定したパスのカラーのSRVインデックスを取得
		/// </summary>
		/// <param name="name">パス名</param>
		uint32_t GetSrvIndex(const std::string& name);

		/// <summary>
		/// 指定したパスのカラーのUAVインデックスを取得
		/// </summary>
		/// <param name="name">パス名</param>
		uint32_t GetUavIndex(const std::string& name);

		/// <summary>
		/// 指定したパスの深度のSRVインデックスを取得
		/// </summary>
		/// <param name="name">パス名</param>
		uint32_t GetDepthSrvIndex(const std::string& name);

		/// <summary>
		/// 指定したパスのカラーのリソースを取得
		/// </summary>
		/// <param name="name">パス名</param>
		ID3D12Resource* GetColorResource(const std::string& name);

		/// <summary>
		/// 開きっぱなしのPIXイベントを全て閉じる。コマンドリストをCloseする直前に必ず呼ぶこと。
		/// </summary>
		void CloseAllPixEvents();

	private:

		// PIXイベントを開いてスタックに積む
		void BeginPixEvent(const std::string& name);
		// 指定名のPIXイベントを閉じる
		void EndPixEvent(const std::string& name);

	private:
		RenderPassController(const RenderPassController&) = delete;
		RenderPassController& operator=(const RenderPassController&) = delete;

		RenderTextureManager* renderTextureManager_ = nullptr;
		ID3D12GraphicsCommandList* commandList_ = nullptr;

		std::unordered_map<std::string, std::unique_ptr<RenderPass>> renderPassList_;

		// 描画の最終パス
		std::string sceneFinalPassName_ = "";
		CD3DX12_GPU_DESCRIPTOR_HANDLE sceneFinalPassSrvHandle_;
		// ポストエフェクトの最終パス
		std::string postProcessFinalPassName_ = "";
		CD3DX12_GPU_DESCRIPTOR_HANDLE postProcessFinalPassSrvHandle_;
		// UIを描画するパス
		std::string uiPassName_ = "";
		// 最終的に画面に出すためのパス
		std::string presentPassName_ = "";
		CD3DX12_GPU_DESCRIPTOR_HANDLE presentPassSrvHandle_;

		// 現在開いているPIXイベント名のスタック
		std::vector<std::string> openPixEvents_;

		uint32_t width_ = 0;
		uint32_t height_ = 0;
	};
}

