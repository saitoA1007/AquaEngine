#pragma once
#include <string>
#include <vector>
#include <filesystem>
#include <memory>

#include "Editor/EditorMenu/EditorWindowManager.h"

#include <json.hpp>
using json = nlohmann::json;

namespace GameEngine {

	/// <summary>
	/// エディタのウィンドウの表示状態を保存、読み込みするクラス
	/// </summary>
	class EditorLayout {
	public:

		/// <summary>
		/// ウィンドウレイアウトをjsonファイルに保存する
		/// </summary>
		/// <param name="windows"></param>
		void SaveLayout(const std::vector<EditorWindowEntry>& windows) const;

		/// <summary>
		/// jsonファイルからウィンドウレイアウトを取得する
		/// </summary>
		/// <param name="windows"></param>
		void LoadLayout(std::vector<EditorWindowEntry>& windows);

	private:

		// ウィンドウレイアウトが保存してあるファイルパス名
		inline static const std::filesystem::path kFilePath = "Engine/Resources/Json/windowLayout.json";

	private:

		/// <summary>
		/// 保存先のフォルダが無ければ生成する
		/// </summary>
		/// <returns></returns>
		static bool EnsureDirectory();
	};
}
