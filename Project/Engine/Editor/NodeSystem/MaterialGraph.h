#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include "Math/Vector2.h"
#include "Common/NodeGraphTypes.h"

namespace GameEngine {

	// 前方宣言
	class TextureManager;

	// ノードの基底クラス
	class MaterialNodeBase {
	public:
		virtual ~MaterialNodeBase() = default;
		MaterialNodeBase(const MaterialNodeBase&) = delete;
		MaterialNodeBase& operator=(const MaterialNodeBase&) = delete;

		// hlsl生成
		virtual std::string GenerateHLSL(const std::unordered_map<int, std::string>& pinVars) const = 0;

		// リソース宣言のHLSL文字列を生成する
		virtual std::string GenerateResourceDeclaration(int /*textureSlot*/) const { return ""; }

		// ノード内に独自描画
		virtual void DrawNodeUI() {}

		// 型が自動で切り替わるノード
		virtual bool IsVariableType() const { return false; }

		// リンクが接続された時に、相手の型に合わせて自分のピンを書き換えるコールバック
		virtual void OnConnectTypePropagate(PinType /*newType*/) {}

		// ノードヘッダーの色
		virtual uint32_t GetHeaderColor() const { return 0; }

		// テクスチャ
		void SetTextureManager(TextureManager* textureManager) { textureManager_ = textureManager; }

	public:

		/// <summary>
		/// ノードのIDを取得
		/// </summary>
		int GetId() const { return id_; }

		/// <summary>
		/// ノードの表示名を取得
		/// </summary>
		const std::string& GetLabel() const { return label_; }

		/// <summary>
		/// 入力ピンの一覧を取得
		/// </summary>
		std::vector<Pin>& GetInputs() { return inputs_; }

		/// <summary>
		/// 出力ピンの一覧を取得
		/// </summary>
		std::vector<Pin>& GetOutputs() { return outputs_; }

		/// <summary>
		/// 入力ピンの一覧を読み取り専用で取得
		/// </summary>
		const std::vector<Pin>& GetInputs() const { return inputs_; }

		/// <summary>
		/// 出力ピンの一覧を読み取り専用で取得
		/// </summary>
		const std::vector<Pin>& GetOutputs() const { return outputs_; }

	protected:
		/// <summary>
		/// ノードのIDと表示名を設定する
		/// </summary>
		/// <param name="id">ノードのID</param>
		/// <param name="label">ノードの表示名</param>
		MaterialNodeBase(int id, std::string label) : id_(id), label_(std::move(label)) {}

		/// <summary>
		/// テクスチャ管理を取得
		/// </summary>
		TextureManager* GetTextureManager() const { return textureManager_; }

	private:
		TextureManager* textureManager_ = nullptr;
		int id_;
		std::string label_;
		std::vector<Pin> inputs_;
		std::vector<Pin> outputs_;
	};

	// マテリアルノードデータ
	struct MaterialGraph {
		std::vector<std::unique_ptr<MaterialNodeBase>> nodes;
		std::vector<Link> links;
		int nextId = 1;

		/// <summary>
		/// ノード、ピン、リンクに割り当てる新しいIDを発行する
		/// </summary>
		int GetNextId() { return nextId++; }

		// ピンIDからピン情報を検索
		const Pin* FindPin(int pinId) const;

		// ノードIDからノードを検索
		MaterialNodeBase* FindNode(int nodeId) const;

		/// <summary>
		/// 指定したピンにリンクが繋がっているか
		/// </summary>
		/// <param name="pinId">ピンのID</param>
		/// <returns>繋がっていればtrue</returns>
		bool IsPinLinked(int pinId) const;
	};
}

