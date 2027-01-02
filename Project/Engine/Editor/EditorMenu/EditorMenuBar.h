#pragma once
#include "Editor/EditorMenu/EditorWindowManager.h"

namespace GameEngine {

	/// <summary>
	/// エディタの各ウィンドウの表示を切り替えるメニューバー
	/// </summary>
	class EditorMenuBar {
	public:

		void Run(EditorWindowManager* windowManager);
	};
}
