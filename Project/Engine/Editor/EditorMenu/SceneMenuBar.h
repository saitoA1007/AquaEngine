#pragma once
#include"Scene/SceneChangeRequest.h"
#include <string>

namespace GameEngine {

	/// <summary>
	/// 実行するシーンを切り替えるメニューバー
	/// </summary>
	class SceneMenuBar {
	public:

		/// <summary>
		/// シーン切り替えのリクエスト先を受け取る
		/// </summary>
		/// <param name="request">シーン切り替えのリクエスト先</param>
		SceneMenuBar(SceneChangeRequest* request);

		/// <summary>
		/// シーンを切り替えるメニューを描画する
		/// </summary>
		void Run();

	private:
		SceneChangeRequest* sceneChangeRequest_ = nullptr;
	};
}

