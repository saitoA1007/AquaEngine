#pragma once
#include<vector>
#include<memory>

#include"Editor/Windows/IEditorWindow.h"

namespace GameEngine {

	/// <summary>
	/// 登録したウィンドウと、その表示状態
	/// </summary>
	struct EditorWindowEntry {
		std::unique_ptr<IEditorWindow> window;
		bool isOpen = true;
	};

	/// <summary>
	/// エディタのウィンドウの登録と描画を管理するクラス
	/// </summary>
	class EditorWindowManager {
	public:

		/// <summary>
		/// ウィンドウを登録する
		/// </summary>
		/// <param name="window"></param>
		void RegisterWindow(std::unique_ptr<IEditorWindow> window);

		/// <summary>
		/// 登録したウィンドウをすべて描画する
		/// </summary>
		void DrawAllWindows();

		/// <summary>
		/// 登録しているウィンドウデータを取得する
		/// </summary>
		/// <returns></returns>
		std::vector<EditorWindowEntry>& GetWindows() { return windows_; }
		const std::vector<EditorWindowEntry>& GetWindows() const { return windows_; }

	private:
		std::vector<EditorWindowEntry> windows_;
	};
}
