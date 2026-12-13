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

        void Update() override {}
        void Finalize() override {}

        // コンテキストを設定
        void SetContext(const EngineContext& context) { context_ = context; }

    protected:
        EngineSubsystemBase() = default;

        const EngineContext& GetContext() const { return context_; }

    private:
        EngineContext context_;
    };
}
