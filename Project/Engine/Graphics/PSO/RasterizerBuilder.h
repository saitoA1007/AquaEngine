#pragma once
#include<d3d12.h>
#include<dxcapi.h>
#include<stdint.h>

#include"Graphics/PSO/BlendMode.h"

namespace GameEngine {

	/// <summary>
	/// 描画モードごとのラスタライザ設定を作成するクラス
	/// </summary>
	class RasterizerBuilder {
	public:

		/// <summary>
		/// 各描画モードを作成
		/// </summary>
		void Initialize();

		D3D12_RASTERIZER_DESC GetRasterizerDesc(DrawModel drawMode);

	private:

		D3D12_RASTERIZER_DESC rasterizerDesc_[DrawModel::kCountOfDrawMode]{};
	};
}

