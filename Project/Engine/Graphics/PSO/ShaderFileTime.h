#pragma once
#include <string>

namespace GameEngine {

	/// <summary>
	/// HLSLがCSOより新しいかチェックする。includeしているファイルの更新も見る
	/// </summary>
	/// <param name="hlslPath">HLSLのパス</param>
	/// <param name="csoPath">CSOのパス</param>
	/// <returns>コンパイルし直す必要があればtrue。どちらかのファイルがない場合もtrue</returns>
	bool IsHlslNewer(const std::wstring& hlslPath, const std::wstring& csoPath);
}
