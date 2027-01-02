#pragma once
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>

namespace GameEngine {

    /// <summary>
    /// 英字を小文字にそろえる
    /// </summary>
    inline std::string ToLower(std::string text) {
        // 負の値を渡すと動作が保証されないため、unsigned charとして変換する
        std::transform(text.begin(), text.end(), text.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return text;
    }

    /// <summary>
    /// 小文字にした拡張子を取得
    /// </summary>
    /// <returns>ドットを含む拡張子。例 : ".png"</returns>
    inline std::string GetLowerExtension(const std::filesystem::path& path) {
        return ToLower(path.extension().string());
    }

    /// <summary>
    /// エンジンで読み込める画像ファイルかを拡張子で判定する
    /// </summary>
    inline bool IsImageFile(const std::filesystem::path& path) {
        const std::string ext = GetLowerExtension(path);
        return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" || ext == ".dds";
    }
}
