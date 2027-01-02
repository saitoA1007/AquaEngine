#pragma once
#include"Scene/SceneChangeRequest.h"
#include <string>

namespace GameEngine {

	/// <summary>
	/// 実行するシーンを切り替えるメニューバー
	/// </summary>
	class SceneMenuBar {
	public:

		SceneMenuBar(SceneChangeRequest* request);

		void Run();

	private:
		SceneChangeRequest* sceneChangeRequest_ = nullptr;
	};
}

