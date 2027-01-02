#pragma once
#include "Editor/EditorMenu/EditorWindowManager.h"

namespace GameEngine {

	/// <summary>
	/// エディタの各ウィンドウの表示を切り替えるメニューバー
	/// </summary>
	class EditorMenuBar {
	public:

		/// <summary>
		/// 編集とウィンドウの表示切り替えのメニューを描画する
		/// </summary>
		/// <param name="windowManager">エディタウィンドウの管理機能</param>
		void Run(EditorWindowManager* windowManager);
	};
}
