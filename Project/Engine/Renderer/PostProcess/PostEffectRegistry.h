#pragma once
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "Renderer/PostProcess/IPostEffect.h"
#include "Graphics/PSO/PSOManager.h"
#include "Graphics/DirectX/FrameContext.h"

namespace GameEngine {

    // 重複しない名前を作る
    template <class T>
    std::string MakeUniqueName(const std::string& base, const T& existing) {
        // 同じ名前があれば、空いている番号を後ろに付ける
        if (!existing.contains(base)) { return base; }
        for (int i = 1;; ++i) {
            std::string s = base + "_" + std::to_string(i);
            if (!existing.contains(s)) { return s; }
        }
    }

    /// <summary>
    /// ポストエフェクトの種類の登録と、インスタンスの生成、破棄を管理するクラス
    /// </summary>
    class PostEffectRegistry {
    public:
        // 種類
        template <class T>
        void RegisterType(const std::string& typeName, PSOManager* psoManager) {
            psoList_[typeName] = psoManager->GetDrawPsoData(typeName);
            // 種類の名前から作成できるよう、作成する処理を登録しておく
            factories_[typeName] = [typeName]() {
                auto e = std::make_unique<T>();
                e->Register(typeName);
                return e;
                };
        }

        /// <summary>
        /// 指定した種類が登録されているか
        /// </summary>
        /// <param name="typeName">エフェクトの種類の名前</param>
        /// <returns>登録されていればtrue</returns>
        bool HasType(const std::string& typeName) const { return factories_.contains(typeName); }

        /// <summary>
        /// 登録されている種類の名前の一覧を取得
        /// </summary>
        std::vector<std::string> GetTypeNames() const;

        // インスタンスを作るだけ (登録はしない)。未登録の種類ならnullptr
        std::unique_ptr<IPostEffect> CreateInstance(const std::string& typeName) const;

        /// <summary>
        /// 名前からPSOを探す。見つからない場合はnullptr
        /// </summary>
        /// <param name="psoName">PSOの名前</param>
        const DrawPsoData* FindPso(const std::string& psoName) const;

        // 作成
        IPostEffect* Create(const std::string& typeName, const std::string& baseName, std::string& outName);

        /// <summary>
        /// 名前から登録済みのエフェクトを探す。見つからない場合はnullptr
        /// </summary>
        /// <param name="name">エフェクトの名前</param>
        IPostEffect* Find(const std::string& name) const;

        // このノードのエフェクトが登録済みか
        bool Owns(const std::string& name, const IPostEffect* fx) const;

        /// <summary>
        /// 登録済みの全てのエフェクトを取得
        /// </summary>
        const std::unordered_map<std::string, std::unique_ptr<IPostEffect>>& GetAll() const { return effects_; }

        // 遅延破棄へ送る
        void Destroy(const std::string& name);

        /// <summary>
        /// 登録済みの全てのエフェクトを遅延破棄へ送る
        /// </summary>
        void RetireAll();

        // ロード結果で丸ごと入れ替える
        void Replace(std::unordered_map<std::string, std::unique_ptr<IPostEffect>>&& newEffects);
        // 毎フレーム呼ぶ。遅延破棄のカウントを進める
        void Tick();

    private:
        // GPUが使い終わるまで待つフレーム数。同時に処理するフレーム数より1つ多くする
        static constexpr int kRetireFrames = static_cast<int>(kFrameCount) + 1;
        /// <summary>
        /// 遅延破棄を待っているエフェクト
        /// </summary>
        struct Retired { std::unique_ptr<IPostEffect> fx; int framesLeft; };

        std::unordered_map<std::string, std::function<std::unique_ptr<IPostEffect>()>> factories_;
        std::unordered_map<std::string, DrawPsoData> psoList_;
        std::unordered_map<std::string, std::unique_ptr<IPostEffect>> effects_;
        std::vector<Retired> retired_;
    };
}