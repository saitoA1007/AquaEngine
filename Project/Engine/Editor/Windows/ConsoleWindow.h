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
		void Draw(bool& isOpen) override;
		std::string GetName() const override { return "Console"; };

	private:

		// フィルターするグループを保存する
		std::unordered_map<std::string, bool> groupFilters_;
	};
}
