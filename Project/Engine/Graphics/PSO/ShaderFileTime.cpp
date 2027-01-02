#include "pch.h"
#include "Graphics/PSO/ShaderFileTime.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>

namespace fs = std::filesystem;

namespace {

	// HLSLと、そこからincludeしているファイルの中で最も新しい更新日時を取得
	fs::file_time_type GetLatestWriteTime(const fs::path& path, std::set<fs::path>& visited) {
		// 循環して読み込んでいても止まるよう、調べたファイルを記録しておく
		auto latest = fs::last_write_time(path);
		if (!visited.insert(fs::weakly_canonical(path)).second) {
			return latest;
		}

		std::ifstream file(path);
		std::string line;
		while (std::getline(file, line)) {
			// #include "..." の行だけを見る。BOMが付いていても見つかるよう、行頭とは限らない
			const size_t directive = line.find("#include");
			if (directive == std::string::npos) { continue; }
			const size_t begin = line.find('"', directive);
			if (begin == std::string::npos) { continue; }
			const size_t end = line.find('"', begin + 1);
			if (end == std::string::npos) { continue; }

			// 読み込んでいるファイルも再帰的に調べ、一番新しい更新時刻を返す
			const fs::path include = path.parent_path() / line.substr(begin + 1, end - begin - 1);
			if (fs::exists(include)) {
				latest = (std::max)(latest, GetLatestWriteTime(include, visited));
			}
		}
		return latest;
	}
}

bool GameEngine::IsHlslNewer(const std::wstring& hlslPath, const std::wstring& csoPath) {
	fs::path hlsl(hlslPath);
	fs::path cso(csoPath);

	if (!fs::exists(hlsl) || !fs::exists(cso)) {
		return true;
	}

	// 更新日時を比較。includeしているファイルの更新も見る
	std::set<fs::path> visited;
	auto hlslTime = GetLatestWriteTime(hlsl, visited);
	auto csoTime = fs::last_write_time(cso);

	return hlslTime > csoTime;
}
