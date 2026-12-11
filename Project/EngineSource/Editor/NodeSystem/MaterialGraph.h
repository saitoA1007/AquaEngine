#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include "Vector2.h"

namespace GameEngine {

	// 前方宣言
	class TextureManager;

	enum class PinType {
		kFloat,
		kFloat2,
		kFloat3,
		kFloat4,
		kTexture2D,
		kBool,
	};

	enum class PinKind {
		kInput,
		kOutput,
	};

	struct Pin {
		int id;				// id
		std::string name;	// 名前
		PinType pinType;	// ピンの型
		PinKind pinKind;	// ピンの種類
		int parentNodeId;	// 親のid
		float defaultVal[4] = { 0,0,0,1 };
	};

	struct Link {
		int id;
		int startPinId;
		int endPinId;
	};

	// ノードの基底クラス
	class MaterialNodeBase {
	public:
		virtual ~MaterialNodeBase() = default;
		MaterialNodeBase(const MaterialNodeBase&) = delete;
		MaterialNodeBase& operator=(const MaterialNodeBase&) = delete;

		// hlsl生成
		virtual std::string GenerateHLSL(const std::unordered_map<int, std::string>& pinVars) const = 0;

		// リソース宣言のHLSL文字列を生成する
		virtual std::string GenerateResourceDeclaration(int textureSlot) const { return ""; }

		// ノード内に独自描画
		virtual void DrawNodeUI() {}

		// 型が自動で切り替わるノード
		virtual bool IsVariableType() const { return false; }

		// リンクが接続された時に、相手の型に合わせて自分のピンを書き換えるコールバック
		virtual void OnConnectTypePropagate(PinType newType) {}

		// ノードヘッダーの色
		virtual uint32_t GetHeaderColor() const { return 0; }

		// テクスチャ
		void SetTextureManager(TextureManager* textureManager) { textureManager_ = textureManager; }

	public:

		int GetId() const { return id_; }

		const std::string& GetLabel() const { return label_; }

		std::vector<Pin>& GetInputs() { return inputs_; }
		std::vector<Pin>& GetOutputs() { return outputs_; }
		const std::vector<Pin>& GetInputs() const { return inputs_; }
		const std::vector<Pin>& GetOutputs() const { return outputs_; }

	protected:
		MaterialNodeBase(int id, std::string label) : id_(id), label_(std::move(label)) {}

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

		int GetNextId() { return nextId++; }

		// ピンIDからピン情報を検索
		const Pin* FindPin(int pinId) const;

		// ノードIDからノードを検索
		MaterialNodeBase* FindNode(int nodeId) const;

		bool IsPinLinked(int pinId) const;
	};
}

