#pragma once
#include <span>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "Renderer/PostProcess/PostEffectGraphSerializer.h"

namespace GameEngine {

    /// <summary>
    /// jsonからPostEffectGraphを読み込む1回分の作業。ノードを全部作ってからリンクを繋ぐ
    /// </summary>
    class PostEffectGraphLoader {
    public:
        // 成功が確定するまで反映を待つエフェクトの状態
        struct Pending {
            IPostEffect* fx;
            bool active;
            nlohmann::json params;
        };

    public:
        /// <summary>
        /// エフェクトの種類と使用できないパス名、読み込み結果の書き込み先を受け取る
        /// </summary>
        /// <param name="registry">ポストエフェクトの登録先</param>
        /// <param name="reservedPasses">エフェクトでは使用できないパス名</param>
        /// <param name="out">読み込み結果の書き込み先</param>
        PostEffectGraphLoader(const PostEffectRegistry& registry, std::span<const std::string> reservedPasses,
            PostEffectGraphSerializer::Loaded& out)
            : registry_(registry), reservedPasses_(reservedPasses), out_(out) {}

        /// <summary>
        /// jsonからノードとリンクを読み込む。SceneかOutputが無ければfalse
        /// </summary>
        /// <param name="root">読み込むjson</param>
        /// <returns>読み込みに成功した場合はtrue</returns>
        bool Run(const nlohmann::json& root);

    private:
        const PostEffectRegistry& registry_;

        std::span<const std::string> reservedPasses_;
        PostEffectGraphSerializer::Loaded& out_;
        std::unordered_map<int, PostEffectNode*> idMap_; // 保存時のID → 新しいノード
        std::unordered_set<std::string> usedPasses_;
        std::vector<Pending> pending_;

        bool hasScene_ = false;
        bool hasUI_ = false;
        bool hasOutput_ = false;

    private:
        /// <summary>
        /// 全てのノードを読み込み、保存時のIDとの対応を記録する
        /// </summary>
        /// <param name="nodes">ノードの配列のjson</param>
        void LoadNodes(const nlohmann::json& nodes);

        /// <summary>
        /// 種類に応じてノードを1つ読み込む。読み込めない場合はnullptr
        /// </summary>
        /// <param name="n">ノードのjson</param>
        PostEffectNode* LoadNode(const nlohmann::json& n);

        /// <summary>
        /// エフェクトのノードを読み込む。古い形式の名前にも対応する
        /// </summary>
        /// <param name="n">ノードのjson</param>
        PostEffectNode* LoadEffectNode(const nlohmann::json& n);

        /// <summary>
        /// 保存されたパス名を取得する。予約済み、または重複している場合は空の文字列
        /// </summary>
        /// <param name="n">ノードのjson</param>
        std::string ResolvePassName(const nlohmann::json& n);

        /// <summary>
        /// リンクを読み込み、対応するピンを接続する
        /// </summary>
        /// <param name="root">読み込むjson</param>
        void LoadLinks(const nlohmann::json& root);

        // 成功が確定したので、エフェクトの状態を反映する
        void Finish();
    };
}
