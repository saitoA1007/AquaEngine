#pragma once
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>
#include "Common/NodeGraphTypes.h"
#include "Renderer/PostProcess/IPostEffect.h"
#include "Math/Vector2.h"
#include "Graphics/Raytracing/RtaoSettings.h"
#include "Graphics/Raytracing/TextureLodSettings.h"
#include "Graphics/Raytracing/CausticSettings.h"
#include "Graphics/Raytracing/IceAbsorptionSettings.h"

namespace GameEngine {

    enum class PostEffectNodeKind { kScene, kUI, kEffect, kOutput };

    /// <summary>
    /// ポストエフェクトのグラフを構成する1つのノード
    /// </summary>
    struct PostEffectNode {
        int id = 0;
        PostEffectNodeKind kind = PostEffectNodeKind::kEffect;
        std::string label;
        std::string typeName;          // エフェクトの種類
        std::string name;              // インスタンス名
        std::string passName;          // 保存する描画パスの名前。空だと使い回し用のパスを使用
        IPostEffect* effect = nullptr; // kEffectのみ
        std::vector<Pin> inputs;
        Pin output{};                  // kOutputでは未使用
        Vector2 pos{};
    };

    /// <summary>
    /// ポストエフェクトのノードと接続を持つグラフ
    /// </summary>
    struct PostEffectGraph {
        std::vector<std::unique_ptr<PostEffectNode>> nodes;
        std::vector<Link> links;
        int nextId = 1;
        bool dirty = true;             // 変更されたら実行順を再計算する

        // Sceneノードで調整するシーン描画の設定
        RtaoSettings sceneRtao;
        TextureLodSettings sceneTextureLod;
        CausticSettings sceneCaustic;
        IceAbsorptionSettings sceneIceAbsorption;

        /// <summary>
        /// ノード、ピン、リンクに割り当てる新しいIDを発行する
        /// </summary>
        int GetNextId() { return nextId++; }

        /// <summary>
        /// IDからノードを探す。見つからない場合はnullptr
        /// </summary>
        /// <param name="nodeId">ノードのID</param>
        PostEffectNode* FindNode(int nodeId) const;

        /// <summary>
        /// ピンのIDから、そのピンを持つノードを探す。見つからない場合はnullptr
        /// </summary>
        /// <param name="pinId">ピンのID</param>
        PostEffectNode* FindNodeByPin(int pinId) const;

        /// <summary>
        /// 出力ノードを探す。見つからない場合はnullptr
        /// </summary>
        PostEffectNode* FindOutputNode() const;

        /// <summary>
        /// IDからピンを探す。見つからない場合はnullptr
        /// </summary>
        /// <param name="pinId">ピンのID</param>
        const Pin* FindPin(int pinId) const;

        /// <summary>
        /// 入力ピンに繋がっているリンクを探す。未接続の場合はnullptr
        /// </summary>
        /// <param name="endPinId">入力ピンのID</param>
        const Link* FindLinkToPin(int endPinId) const;

        // ノード生成
        PostEffectNode* AddSceneNode();
        PostEffectNode* AddUINode();
        PostEffectNode* AddOutputNode();
        PostEffectNode* AddEffectNode(const std::string& typeName, const std::string& name,
            const std::string& passName, IPostEffect* effect);

        // start=出力ピン, end=入力ピン。入力ピンは1リンクのみなので既存を置き換える
        int AddLink(int startPinId, int endPinId);

        /// <summary>
        /// 指定したリンクを削除する
        /// </summary>
        /// <param name="linkId">リンクのID</param>
        void RemoveLink(int linkId);

        /// <summary>
        /// エフェクトのノードと、繋がっているリンクを削除する。Scene、UI、Outputは削除しない
        /// </summary>
        /// <param name="nodeId">ノードのID</param>
        void RemoveNode(int nodeId);

        // 接続可能か
        bool CanConnect(int startPinId, int endPinId) const;

        // Outputノードから辿れるノードの実行順。循環があればfalse
        bool BuildOrder(std::vector<int>& order) const;

        /// <summary>
        /// 指定したピンにリンクが繋がっているか
        /// </summary>
        /// <param name="pinId">ピンのID</param>
        /// <returns>繋がっていればtrue</returns>
        bool IsPinLinked(int pinId) const;

    private:
        /// <summary>
        /// ノードの上流を辿って、targetIdのノードに到達するか
        /// </summary>
        /// <param name="nodeId">辿り始めるノードのID</param>
        /// <param name="targetId">到達を確認するノードのID</param>
        /// <param name="visited">確認済みのノード</param>
        /// <returns>到達する場合はtrue</returns>
        bool DependsOn(int nodeId, int targetId, std::unordered_set<int>& visited) const;

        /// <summary>
        /// 深さ優先探索で実行順を求める。循環があればfalse
        /// </summary>
        /// <param name="nodeId">辿り始めるノードのID</param>
        /// <param name="visited">確認済みのノード</param>
        /// <param name="visiting">確認中のノード。循環の検出に使う</param>
        /// <param name="order">実行順の出力先</param>
        /// <returns>循環が無ければtrue</returns>
        bool TopoSort(int nodeId, std::unordered_set<int>& visited,
            std::unordered_set<int>& visiting, std::vector<int>& order) const;

        // ノードの共通初期化
        PostEffectNode& EmplaceNode(PostEffectNodeKind kind, std::string label);
        // ピン生成
        Pin MakePin(const char* name, PinKind kind, int parentNodeId);
        // 入力ピンにつながっている上流ノード。未接続ならnullptr
        const PostEffectNode* FindUpstreamNode(const Pin& inputPin) const;
    };
}