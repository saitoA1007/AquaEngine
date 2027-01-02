#pragma once
#include "Editor/Windows/IEditorWindow.h"
#include "Graphics/ImGui/ImGuiManager.h"
#include "Renderer/PostProcess/PostEffectGraph.h"
#include "Editor/NodeSystem/NodeBuilder.h"

namespace GameEngine {

	// 前方宣言
	class PostEffectManager;
	class TextureManager;
	class RenderPassController;

	/// <summary>
	/// ノードを繋いでポストエフェクトの構成を編集するエディタウィンドウ
	/// </summary>
	class PostEffectWindow : public IEditorWindow {
	public:
		/// <summary>
		/// 使用する機能とアイコンを受け取り、ノードエディタの設定をおこなう
		/// </summary>
		/// <param name="postEffectManager">ポストエフェクトの管理機能</param>
		/// <param name="textureManager">テクスチャの管理機能</param>
		/// <param name="renderPassController">レンダーパスの管理機能</param>
		PostEffectWindow(PostEffectManager* postEffectManager, TextureManager* textureManager, RenderPassController* renderPassController);

		/// <summary>
		/// ノードエディタのコンテキストを破棄する
		/// </summary>
		~PostEffectWindow();

		/// <summary>
		/// ポストエフェクトを編集するウィンドウを描画する
		/// </summary>
		/// <param name="isOpen">ウィンドウの表示状態。閉じるボタンが押されるとfalseになる</param>
		void Draw(bool& isOpen) override;

		/// <summary>
		/// ウィンドウ名を取得する
		/// </summary>
		std::string GetName() const override { return "PostEffect"; };

	private:
		// ポストエフェクト管理
		PostEffectManager* postEffectManager_ = nullptr;
		// テクスチャ管理
		TextureManager* textureManager_ = nullptr;
		// 描画のテクスチャ
		RenderPassController* renderPassController_ = nullptr;

		ax::NodeEditor::EditorContext* context_ = nullptr;

		// ノードの描画スタイル
		NodeUI::NodeStyle nodeStyle_;

		// 初回とリセット後にノード位置をエディタへ反映する
		bool applyPositions_ = true;
		// 右クリックしたキャンバス座標
		ImVec2 popupCanvasPos_{};

		bool showPreview_ = true;

		// 画像
		uint32_t headerBgHandle_ = 0;
		uint32_t iconRestoreHandle_ = 0;
		uint32_t iconSaveHandle_ = 0;
		uint32_t iconLoadHandle_ = 0;

		// 削除予約
		std::vector<int> pendingNodeDeletes_;
		std::vector<int> pendingLinkDeletes_;

		// 選択中のノード
		int selectedNodeId_ = -1;         
		// 左パネルの幅
		float inspectorWidth_ = 180.0f;   

	private:

		/// <summary>
		/// リセットや保存などの操作ボタンを描画する
		/// </summary>
		void DrawToolbar();

		/// <summary>
		/// 選択中のノードの設定を描画する
		/// </summary>
		/// <param name="graph">対象のグラフ</param>
		void DrawInspector(PostEffectGraph& graph);

		// Sceneノードのシーン描画の設定
		void DrawSceneSettings(RtaoSettings& rtao, TextureLodSettings& textureLod, CausticSettings& caustic, IceAbsorptionSettings& iceAbsorption);

		/// <summary>
		/// ノードエディタで選択中のノードを取得して保存する
		/// </summary>
		void UpdateSelection();

		/// <summary>
		/// 全てのノードを描画し、エディタとグラフの間で位置を同期する
		/// </summary>
		/// <param name="graph">対象のグラフ</param>
		void DrawNodes(PostEffectGraph& graph);

		/// <summary>
		/// ノードを1つ描画する
		/// </summary>
		/// <param name="graph">対象のグラフ</param>
		/// <param name="node">描画するノード</param>
		void DrawNode(PostEffectGraph& graph, PostEffectNode& node);

		/// <summary>
		/// ノード間のリンクを描画する。出力に繋がる経路かどうかで見た目を変える
		/// </summary>
		/// <param name="graph">対象のグラフ</param>
		void DrawLinks(const PostEffectGraph& graph);

		/// <summary>
		/// リンクの作成の操作を処理する
		/// </summary>
		/// <param name="graph">対象のグラフ</param>
		void HandleLinkCreation(PostEffectGraph& graph);

		/// <summary>
		/// ノードとリンクの削除の操作を受け取り、削除予約に積む
		/// </summary>
		/// <param name="graph">対象のグラフ</param>
		void HandleDeletion(PostEffectGraph& graph);

		/// <summary>
		/// 右クリックのメニューからエフェクトのノードを追加する
		/// </summary>
		void DrawContextMenu();

		/// <summary>
		/// 削除予約されたノードとリンクを実際に削除する
		/// </summary>
		/// <param name="graph">対象のグラフ</param>
		void ApplyPendingDeletes(PostEffectGraph& graph);

		/// <summary>
		/// リンクが削除予約されているか。削除予約のノードに繋がるリンクも含む
		/// </summary>
		/// <param name="graph">対象のグラフ</param>
		/// <param name="link">確認するリンク</param>
		/// <returns>削除予約されていればtrue</returns>
		bool IsDeletePending(const PostEffectGraph& graph, const Link& link) const;

		/// <summary>
		/// ノードのプレビューに表示する描画パスの名前を取得
		/// </summary>
		/// <param name="node">対象のノード</param>
		std::string GetPreviewPassName(const PostEffectNode& node) const;
	};
}