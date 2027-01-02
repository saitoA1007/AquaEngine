#pragma once
#include <d3d12.h>
#include <wrl.h>

#include "Graphics/DirectX/Memory/SrvManager.h"
#include "2D/Sprite.h"
#include "2D/Text.h"

namespace GameEngine {

	
	/// <summary>
	/// スプライトとテキストの描画コマンドを発行するクラス
	/// </summary>
	class SpriteRenderer {
	public:
		SpriteRenderer() = default;
		~SpriteRenderer() = default;

		/// <summary>
		/// 静的初期化
		/// </summary>
		/// <param name="commandList"></param>
		static void StaticInitialize(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager);

		/// <summary>
		/// スプライトの描画処理
		/// </summary>
		/// <param name="sprite"></param>
		/// <param name="textureHandle"></param>
		static void Draw(const Sprite* sprite);

		/// <summary>
		/// テキストの描画処理
		/// </summary>
		/// <param name="text"></param>
		static void Draw(const Text* text);

	private:

		// コマンドリスト
		static ID3D12GraphicsCommandList* sCommandList;

		// テクスチャ
		static SrvManager* sSrvManager;
	};
}
