#include "pch.h"
#include "Renderer/PostProcess/PostEffectGraphLoader.h"
#include "Renderer/PostProcess/PostEffectGraphFormat.h"
#include <algorithm>

using namespace GameEngine;
using namespace GameEngine::PostEffectGraphFormat;

namespace {
    // version1のエフェクト名の末尾に付いていた文字列
    constexpr std::string_view kLegacyPassSuffix = "Pass";

    // "pos": [x, y]
    void ReadPosition(const nlohmann::json& n, PostEffectNode& node) {
        if (!n.contains("pos")) { return; }
        const auto& p = n["pos"];
        if (p.is_array() && p.size() == 2 && p[0].is_number() && p[1].is_number()) {
            node.pos.x = p[0].get<float>();
            node.pos.y = p[1].get<float>();
        }
    }

    // Sceneノードのシーン描画の設定
    void ReadSceneSettings(const nlohmann::json& n, RtaoSettings& rtao) {
        if (!n.contains("rtao") || !n["rtao"].is_object()) { return; }
        const auto& r = n["rtao"];
        rtao.enabled = r.value("enabled", rtao.enabled);
        rtao.sampleCount = r.value("sampleCount", rtao.sampleCount);
        rtao.radius = r.value("radius", rtao.radius);
        rtao.strength = r.value("strength", rtao.strength);
        rtao.ambientIntensity = r.value("ambientIntensity", rtao.ambientIntensity);
        rtao.debugView = r.value("debugView", rtao.debugView);
        rtao.historyClamp = r.value("historyClamp", rtao.historyClamp);
        rtao.clampGamma = r.value("clampGamma", rtao.clampGamma);
    }

    // Sceneノードのテクスチャのミップレベルの設定
    void ReadTextureLodSettings(const nlohmann::json& n, TextureLodSettings& lod) {
        if (!n.contains("textureLod") || !n["textureLod"].is_object()) { return; }
        const auto& t = n["textureLod"];
        lod.enabled = t.value("enabled", lod.enabled);
        lod.bias = t.value("bias", lod.bias);
    }

    // Sceneノードのコースティクスの設定
    void ReadCausticSettings(const nlohmann::json& n, CausticSettings& caustic) {
        if (!n.contains("caustic") || !n["caustic"].is_object()) { return; }
        const auto& c = n["caustic"];
        caustic.enabled = c.value("enabled", caustic.enabled);
        caustic.photonResolution = c.value("photonResolution", caustic.photonResolution);
        caustic.emitRange = c.value("emitRange", caustic.emitRange);
        caustic.gatherRadius = c.value("gatherRadius", caustic.gatherRadius);
        caustic.intensity = c.value("intensity", caustic.intensity);
        caustic.iceShadowDensity = c.value("iceShadowDensity", caustic.iceShadowDensity);
        caustic.debugView = c.value("debugView", caustic.debugView);
        caustic.spectral = c.value("spectral", caustic.spectral);
        caustic.dispersion = c.value("dispersion", caustic.dispersion);
    }

    // Sceneノードの氷の吸収の設定
    void ReadIceAbsorptionSettings(const nlohmann::json& n, IceAbsorptionSettings& ice) {
        if (!n.contains("iceAbsorption") || !n["iceAbsorption"].is_object()) { return; }
        const auto& i = n["iceAbsorption"];
        ice.strength = i.value("strength", ice.strength);
    }
}

bool PostEffectGraphLoader::Run(const nlohmann::json& root) {
    LoadNodes(root["nodes"]);
    if (!hasScene_ || !hasOutput_) {
        LogGraph("Scene/Outputノードがありません");
        return false;
    }
    // UIノードは消せないので、古いjsonで無ければ追加しておく
    if (!hasUI_) { out_.graph.AddUINode(); }
    LoadLinks(root);
    Finish();
    return true;
}

void PostEffectGraphLoader::LoadNodes(const nlohmann::json& nodes) {
    for (const nlohmann::json& n : nodes) {
        try {
            const int oldId = n.at("id").get<int>();
            PostEffectNode* node = LoadNode(n);
            if (!node) { continue; }

            ReadPosition(n, *node);
            // 保存時のIDと新しいノードを対応付けて、リンクの復元に使う
            idMap_[oldId] = node;
        }
        catch (const nlohmann::json::exception&) {
            LogGraph("ノードの読み込みに失敗しました");
        }
    }
}

PostEffectNode* PostEffectGraphLoader::LoadNode(const nlohmann::json& n) {
    const std::string kind = n.at("kind").get<std::string>();

    // SceneとOutputは1つだけ
    if (kind == kKindScene) {
        if (hasScene_) { return nullptr; }
        hasScene_ = true;
        ReadSceneSettings(n, out_.graph.sceneRtao);
        ReadTextureLodSettings(n, out_.graph.sceneTextureLod);
        ReadCausticSettings(n, out_.graph.sceneCaustic);
        ReadIceAbsorptionSettings(n, out_.graph.sceneIceAbsorption);
        return out_.graph.AddSceneNode();
    }
    if (kind == kKindUI) {
        if (hasUI_) { return nullptr; }
        hasUI_ = true;
        return out_.graph.AddUINode();
    }
    if (kind == kKindOutput) {
        if (hasOutput_) { return nullptr; }
        hasOutput_ = true;
        return out_.graph.AddOutputNode();
    }
    if (kind == kKindEffect) { return LoadEffectNode(n); }
    return nullptr;
}

PostEffectNode* PostEffectGraphLoader::LoadEffectNode(const nlohmann::json& n) {
    std::string type = n.value("type", std::string());
    if (type.empty()) {
        // version1 互換: "effect": "BloomPass" → "Bloom"
        type = n.at("effect").get<std::string>();
        if (type.ends_with(kLegacyPassSuffix)) { type.resize(type.size() - kLegacyPassSuffix.size()); }
    }

    auto fx = registry_.CreateInstance(type);
    if (!fx) {
        LogGraph("未登録の種類をスキップ: " + type);
        return nullptr;
    }

    const std::string name = MakeUniqueName(n.value("name", type), out_.effects);
    const std::string passName = ResolvePassName(n);

    // パラメータは、全ての読み込みが終わってから反映するために貯めておく
    IPostEffect* raw = fx.get();
    out_.effects[name] = std::move(fx);
    pending_.push_back({ raw, n.value("active", raw->IsActive()),
        n.contains("params") ? n["params"] : nlohmann::json::object() });

    return out_.graph.AddEffectNode(type, name, passName, raw);
}

std::string PostEffectGraphLoader::ResolvePassName(const nlohmann::json& n) {
    std::string passName = n.value("passName", n.value("persistentPass", std::string()));
    if (passName.empty()) { return {}; }

    if (std::ranges::find(reservedPasses_, passName) != reservedPasses_.end()) { return {}; }
    if (!usedPasses_.insert(passName).second) { return {}; }

    out_.passesToCreate.push_back(passName);
    return passName;
}

void PostEffectGraphLoader::LoadLinks(const nlohmann::json& root) {
    if (!root.contains("links") || !root["links"].is_array()) { return; }

    int total = 0, loaded = 0;
    for (const nlohmann::json& l : root["links"]) {
        ++total;
        try {
            const int fromId = l.at("from").get<int>();
            const int toId = l.at("to").get<int>();
            const int slot = l.at("slot").get<int>();

            auto s = idMap_.find(fromId);
            auto e = idMap_.find(toId);
            if (s == idMap_.end() || e == idMap_.end()) {
                LogGraph("リンクのノードが見つかりません from=" + std::to_string(fromId) + " to=" + std::to_string(toId));
                continue;
            }

            const PostEffectNode* from = s->second;
            const PostEffectNode* to = e->second;
            if (from->kind == PostEffectNodeKind::kOutput || slot < 0 || slot >= static_cast<int>(to->inputs.size())) {
                LogGraph("リンクのスロットが不正です");
                continue;
            }
            if (!out_.graph.CanConnect(from->output.id, to->inputs[slot].id)) {
                LogGraph("CanConnectが拒否しました " + from->name + " -> " + to->name);
                continue;
            }
            out_.graph.AddLink(from->output.id, to->inputs[slot].id);
            ++loaded;
        }
        catch (const nlohmann::json::exception&) {
            LogGraph("リンクの読み込みに失敗しました");
        }
    }
    LogGraph("リンク " + std::to_string(loaded) + "/" + std::to_string(total) + " 本を読み込みました");
}

void PostEffectGraphLoader::Finish() {
    for (auto& p : pending_) {
        p.fx->SetIsActive(p.active);
        try {
            p.fx->LoadParams(p.params);
        }
        catch (const nlohmann::json::exception&) {
            LogGraph("パラメータの読み込みに失敗しました");
        }
    }
}
