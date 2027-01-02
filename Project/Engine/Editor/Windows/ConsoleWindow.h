#pragma once
#include"Editor/Windows/IEditorWindow.h"
#include<vector>
#include<unordered_map>

namespace GameEngine {

	/// <summary>
	/// ログをグループごとに絞り込んで表示するエディタウィンドウ
	/// </summary>
	class ConsoleWindow : public IEditorWindow {
	public:
		/// <summary>
		/// ログを表示するウィンドウを描画する
		/// </summary>
		/// <param name="isOpen">ウィンドウの表示状態。閉じるボタンが押されるとfalseになる</param>
		void Draw(bool& isOpen) override;

		/// <summary>
		/// ウィンドウ名を取得する
		/// </summary>
		std::string GetName() const override { return "Console"; };

	private:

		// フィルターするグループを保存する
		std::unordered_map<std::string, bool> groupFilters_;
	};
}
