#pragma once
#include "Renderer/PostProcess/IPostEffect.h"
#include "Graphics/DirectX/Memory/SrvManager.h"
#include "Graphics/Buffers/ConstantBuffer.h"
#include "Common/JsonSerializer.h"

namespace GameEngine {

	/// <summary>
	/// ポストエフェクトの共通処理とデータを持つ基底クラス
	/// </summary>
	class PostEffectBase : public IPostEffect {
	public:
		// 使用するPSOを登録する
		void Register(const std::string& psoName) { psoName_ = psoName; }

		// 更新処理
		void Update() override {}

		// 使用するPSOの名前
		const std::string& GetPsoName() const override { return psoName_; }

		// 有効状態
		void SetIsActive(bool isActive) override { isActive_ = isActive; }
		bool IsActive() const override { return isActive_; }

	public:
		// グラフ用

		// 入力ピンの数
		uint32_t GetInputCount() const override { return 1; }
		// 入力ピンの名前
		const char* GetInputName([[maybe_unused]] uint32_t slot) const override { return "Input"; }
		// slot0はSetPassIndexに流す
		void SetInputIndex(uint32_t slot, uint32_t srvIndex) override {
			if (slot == 0) { SetPassIndex(srvIndex); }
		}
		// 無効時は入力0を素通しする
		uint32_t GetPassThroughSlot() const override { return 0; }
		// ノードのタイトル
		const char* GetDisplayName() const override { return psoName_.c_str(); }
		// ノード内に出すパラメータUI
		void DrawParamUI() override {}

		// パラメータの保存/読み込み
		void SaveParams([[maybe_unused]] nlohmann::json& j) override {}
		void LoadParams([[maybe_unused]] const nlohmann::json& j) override {}

	protected:
		// ポストエフェクトを掛ける入力SRVを設定する
		virtual void SetPassIndex(const uint32_t& index) = 0;

	private:
		// 使用するpso
		std::string psoName_;

		// 有効状態
		bool isActive_ = false;
	};
}
