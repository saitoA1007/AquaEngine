#pragma once
#include <memory>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>
#include "Common/JsonSerializer.h"
#include "Renderer/PostProcess/PostEffectGraph.h"
#include "Renderer/PostProcess/PostEffectRegistry.h"

namespace GameEngine {

    /// <summary>
    ///  PostEffectGraphのJsonで保存、読み込み
    /// </summary>
    class PostEffectGraphSerializer {
    public:
        // 読み込み結果。最後まで成功した時だけ呼び出し側が反映する
        struct Loaded {
            PostEffectGraph graph;
            std::unordered_map<std::string, std::unique_ptr<IPostEffect>> effects;
            std::vector<std::string> passesToCreate;
        };

        /// <summary>
        /// グラフをjsonファイルに保存する、読み込む。失敗した場合はfalse
        /// </summary>
        /// <param name="filePath">ファイルのパス</param>
        /// <param name="graph">保存するグラフ</param>
        /// <param name="registry">ポストエフェクトの登録先</param>
        /// <returns>成功した場合はtrue</returns>
        static bool Save(const std::string& filePath, const PostEffectGraph& graph, const PostEffectRegistry& registry);

        static bool Load(const std::string& filePath, const PostEffectRegistry& registry,
            std::span<const std::string> reservedPasses, Loaded& out);
    };
}
