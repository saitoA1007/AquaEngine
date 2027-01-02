#pragma once
#include <d3d12.h>
#include <dxcapi.h>
#include <stdint.h>
#include <vector>

#include "Graphics/PSO/BlendMode.h"

namespace GameEngine {

	/// <summary>
	/// ブレンドモードごとのブレンド設定を作成するクラス
	/// </summary>
	class BlendBuilder {
	public:

		/// <summary>
		/// 各ブレンドモードを作成
		/// </summary>
		void Initialize();

		/// <summary>
		/// 指定したブレンドモードを返す
		/// </summary>
		/// <param name="blendMode"></param>
		/// <returns></returns>
		D3D12_BLEND_DESC GetBlendDesc(BlendMode blendMode);

		/// <summary>
		/// 描画先ごとに異なるブレンドモードを指定して、ブレンド設定を作成する
		/// </summary>
		/// <param name="blendModes">描画先ごとのブレンドモード</param>
		D3D12_BLEND_DESC CreateBlendDesc(const std::vector<BlendMode>& blendModes);

	private:

		D3D12_BLEND_DESC blendDesc_[BlendMode::kCountOfBlendMode];
	};
}