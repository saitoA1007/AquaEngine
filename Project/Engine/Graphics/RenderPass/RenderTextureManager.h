#pragma once
#include <unordered_map>
#include "Graphics/DirectX/Memory/RtvManager.h"
#include "Graphics/DirectX/Memory/SrvManager.h"
#include "Graphics/DirectX/Memory/DsvManager.h"
#include "Graphics/RenderPass/RenderTexture.h"

namespace GameEngine {

	/// <summary>
	/// レンダーテクスチャの作成と解放を管理するクラス
	/// </summary>
	class RenderTextureManager {
	public:
		RenderTextureManager() = default;
		~RenderTextureManager() = default;

		/// <summary>
		/// レンダーテクスチャの作成に使う機能を受け取る
		/// </summary>
		/// <param name="rtvMasnager">RTVの管理機能</param>
		/// <param name="dsvmanager">DSVの管理機能</param>
		/// <param name="device">デバイス</param>
		void Initialize(RtvManager* rtvMasnager,DsvManager* dsvmanager, ID3D12Device5* device);

		/// <summary>
		/// レンダーテクスチャを作成して登録する
		/// </summary>
		void Create(
			const std::string& name,
			uint32_t width,uint32_t height,
			RenderTextureMode  mode = RenderTextureMode::kRtvAndDsv,
			DXGI_FORMAT colorFormat = kSceneColorFormat,
			const Vector4& clearColor = { 0.2f,0.2f,0.2f,1.0f }
		);

		/// <summary>
		/// 登録済みのレンダーテクスチャを取得する
		/// </summary>
		/// <param name="name"></param>
		/// <returns></returns>
		[[nodiscard]]
		RenderTexture* GetRenderTexture(const std::string& name) const;

		/// <summary>
		/// 登録済みのレンダーテクスチャを解放する
		/// </summary>
		/// <param name="name"></param>
		void Release(const std::string& name);

		/// <summary>
		/// 全てのレンダーテクスチャを解放する
		/// </summary>
		void ReleaseAll();

	private:
		RenderTextureManager(const RenderTextureManager&) = delete;
		RenderTextureManager& operator=(const RenderTextureManager&) = delete;

		ID3D12Device5* device_ = nullptr;
		std::unordered_map<std::string, std::unique_ptr<RenderTexture>> renderTextures_;
	};
}