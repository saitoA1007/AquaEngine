#pragma once
#include <string>
#include <cstdint>
#include <json.hpp>

// 前方宣言
struct ID3D12GraphicsCommandList;

namespace GameEngine {

	// 前方宣言
	class SrvManager;

	/// <summary>
	/// ポストエフェクトのインターフェース
	/// PostEffectManagerやグラフエディタはこの型を通してエフェクトを扱う
	/// </summary>
	class IPostEffect {
	public:
		virtual ~IPostEffect() = default;

		// 更新処理
		virtual void Update() = 0;

		// 描画処理
		virtual void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) = 0;

		// 使用するPSOの名前
		virtual const std::string& GetPsoName() const = 0;

		// 有効状態
		virtual void SetIsActive(bool isActive) = 0;
		virtual bool IsActive() const = 0;

	public:
		// グラフ用

		// 入力ピンの数
		virtual uint32_t GetInputCount() const = 0;
		// 入力ピンの名前
		virtual const char* GetInputName(uint32_t slot) const = 0;
		// スロット指定で入力SRVを設定
		virtual void SetInputIndex(uint32_t slot, uint32_t srvIndex) = 0;
		// 無効時にどの入力スロットを素通しするか
		virtual uint32_t GetPassThroughSlot() const = 0;
		// ノードのタイトル
		virtual const char* GetDisplayName() const = 0;
		// ノード内に出すパラメータUI
		virtual void DrawParamUI() = 0;

		// パラメータの保存/読み込み
		virtual void SaveParams(nlohmann::json& j) = 0;
		virtual void LoadParams(const nlohmann::json& j) = 0;

	protected:
		IPostEffect() = default;
		IPostEffect(const IPostEffect&) = delete;
		IPostEffect& operator=(const IPostEffect&) = delete;
	};
}
