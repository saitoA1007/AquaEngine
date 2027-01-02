#pragma once
#include "System/Base/IEngineSubsystem.h"
#include "System/Base/EngineContext.h"

namespace GameEngine {

    /// <summary>
    /// 他のサブシステムを参照するサブシステムの抽象基底クラス
    /// </summary>
    class EngineSubsystemBase : public IEngineSubsystem {
    public:
        ~EngineSubsystemBase() override = default;

        /// <summary>
        /// 更新処理。必要なサブシステムだけオーバーライドする
        /// </summary>
        void Update() override {}

        /// <summary>
        /// 終了処理。必要なサブシステムだけオーバーライドする
        /// </summary>
        void Finalize() override {}

        // コンテキストを設定
        void SetContext(const EngineContext& context) { context_ = context; }

    protected:
        EngineSubsystemBase() = default;

        /// <summary>
        /// エンジン機能をまとめたコンテキストを取得
        /// </summary>
        const EngineContext& GetContext() const { return context_; }

    private:
        EngineContext context_;
    };
}
