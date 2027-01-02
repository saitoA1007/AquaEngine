#pragma once
#include <functional>
#include <filesystem>
#include "Editor/Windows/IEditorWindow.h"
#include "Editor/NodeSystem/MaterialGraph.h"
#include "Editor/NodeSystem/NodeBuilder.h" 
#include "Graphics/ImGui/ImGuiManager.h"
namespace ned = ax::NodeEditor;

namespace GameEngine {

	// 前方宣言
	class PSOManager;
	class TextureManager;

	/// <summary>
	/// ノードを繋いでマテリアルを編集するエディタウィンドウ
	/// </summary>
	class MaterialNodeWindow : public IEditorWindow {
	public:
		/// <summary>
		/// エディタの設定と、追加できるノードの登録をおこなう
		/// </summary>
		/// <param name="psoManager">PSOの管理機能</param>
		/// <param name="textureManager">テクスチャの管理機能</param>
		MaterialNodeWindow(PSOManager* psoManager, TextureManager* textureManager);

		~MaterialNodeWindow() = default;

		/// <summary>
		/// マテリアルを編集するウィンドウを描画する
		/// </summary>
		/// <param name="isOpen">ウィンドウの表示状態。閉じるボタンが押されるとfalseになる</param>
		void Draw(bool& isOpen) override;

		/// <summary>
		/// ウィンドウ名を取得する
		/// </summary>
		std::string GetName() const override { return "MaterialNodeWindow"; }

		/// <summary>
		/// ノードパレットとノードエディタを描画する
		/// </summary>
		/// <param name="graph">対象のグラフ</param>
		void Render(MaterialGraph& graph);

	private:
		PSOManager* psoManager_ = nullptr;
		TextureManager* textureManager_ = nullptr;
		ned::EditorContext* context_ = nullptr;

		NodeUI::NodeStyle nodeStyle_;
		uint32_t headerBgHandle_ = 0;

		MaterialGraph* currentGraph_ = nullptr;
		std::string currentMaterialName_ = "";
		// ディレクトリ内のマテリアル名一覧
		std::vector<std::string> materialList_;

		// マテリアルノードデータが保存されている
		std::unordered_map<std::string, MaterialGraph> graphData_;

		// マテリアルノードデータが保存されているディレクトリ
		const std::string kDirectoryPath = "Engine/Resources/Json/";

		// 接続開始ピン
		int newLinkPin_ = -1;

		bool dirtyFlag_ = false;

		// 登録されているノード
		std::unordered_map<std::string, std::function<void(MaterialGraph&)>> registerNode_;

		// 左側の表示範囲
		float leftPanelWidth_ = 240.0f;
		// 最小幅
		const float kMinPanelWidth = 150.0f;  
		// 最大幅
		const float kMaxPanelWidth = 600.0f;  

	private:

		/// <summary>
		/// リンクの作成、削除の操作を処理する
		/// </summary>
		/// <param name="graph">対象のグラフ</param>
		void HandleLinkCreation(MaterialGraph& graph);
		void HandleLinkDeletion(MaterialGraph& graph);

		/// <summary>
		/// 右クリックのメニューからノードを追加する
		/// </summary>
		/// <param name="graph">対象のグラフ</param>
		void HandleContextMenu(MaterialGraph& graph);

		// ノードを描画
		void DrawNode(MaterialGraph& graph, MaterialNodeBase& node);

		// マテリアルノード用のツールバー
		void DrawMaterialToolbar();

		/// <summary>
		/// フォルダ内のマテリアルを一覧に登録する。現在はグラフの中身を復元しない
		/// </summary>
		void InitializeAndLoadAllMaterials();

		/// <summary>
		/// 表示用のマテリアル名の一覧を更新する
		/// </summary>
		void UpdateMaterialList();

		/// <summary>
		/// 新しいマテリアルを作成する。同じ名前がある場合は末尾に番号を付ける
		/// </summary>
		/// <param name="name">マテリアル名</param>
		void CreateNewMaterial(const std::string& name);

		/// <summary>
		/// 編集するマテリアルを切り替える
		/// </summary>
		/// <param name="name">マテリアル名</param>
		void SelectMaterial(const std::string& name);

		/// <summary>
		/// 編集中のマテリアルをjsonに保存する。現在はマテリアル名だけを書き出す
		/// </summary>
		void SaveCurrentMaterial();

		// ノードを登録
		template<typename T>
		void RegisterNode(const std::string& nodeName) {
			registerNode_[nodeName] = [](MaterialGraph& graph) {
				graph.nodes.push_back(std::make_unique<T>(graph));
			};
		}
	};
}

