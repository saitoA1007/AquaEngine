#pragma once
#include "Objects/StaticGameObjectManager.h"
#include "Graphics/ImGui/ImGuiManager.h"
#include "Editor/Command/EditorCommandHistory.h"

namespace GameEngine {

	class DebugCamera;
	class GameParamEditor;

	/// <summary>
	/// 静的オブジェクトの追加、選択、ギズモ操作をおこなうメニュー
	/// </summary>
	class AddObjectBar {
	public:
		/// <summary>
		/// オブジェクトの追加と選択に使う機能を受け取る
		/// </summary>
		/// <param name="staticObjectManager">静的オブジェクトの管理機能</param>
		/// <param name="renderQueue">描画の登録先</param>
		/// <param name="debugCamera">デバックカメラ</param>
		/// <param name="paramEditor">パラメータの管理機能</param>
		AddObjectBar(StaticGameObjectManager* staticObjectManager, RenderQueue* renderQueue, DebugCamera* debugCamera, GameParamEditor* paramEditor);

		/// <summary>
		/// デストラクタ
		/// </summary>
		~AddObjectBar();

		/// <summary>
		/// オブジェクトを追加するメニューを描画し、選択と操作の履歴を処理する
		/// </summary>
		void Run();

		/// <summary>
		/// 選択中のオブジェクトをギズモで操作する。シーン画像を描画した直後に呼ぶ
		/// </summary>
		void ApplyGuizmo();

		/// <summary>
		/// モデルファイルのパスからオブジェクトを追加する。.objと.gltf以外は無視する
		/// </summary>
		/// <param name="filePath">モデルファイルのパス</param>
		void AddObjectFromPath(const std::string& filePath);

		/// <summary>
		/// 操作の履歴をクリアする
		/// </summary>
		void Clear() {
			commandHistory_.Clear();
		}

	private:
		// 配置オブジェクト管理
		StaticGameObjectManager* staticObjectManager_ = nullptr;
		RenderQueue* renderQueue_ = nullptr;
		DebugCamera* debugCamera_ = nullptr;
		GameParamEditor* paramEditor_ = nullptr;

		// 選択中のオブジェクト
		StaticGameObject* selectObject_ = nullptr;
		int32_t selectedId_ = -1;

		// 現在の選択状態
		ImGuizmo::OPERATION currentOperation_ = ImGuizmo::TRANSLATE;

		// Undo,Redo履歴
		EditorCommandHistory commandHistory_;

		// ギズモのドラッグ開始、終了を検知するための状態
		bool wasUsingGizmo_ = false;
		Transform transformBeforeGizmo_;

		int addedObjectCount_ = 0;

	private:

		// 現在の選択状態をクリアする
		void ClearSelection();
	};
}
