#pragma once

namespace GameEngine {

    /// <summary>
    /// エンジンサブシステムのインターフェース
    /// </summary>
    class IEngineSubsystem {
    public:
        virtual ~IEngineSubsystem() = default;

        /// <summary>
        /// 初期化処理
        /// </summary>
        virtual void Initialize() = 0;

        /// <summary>
        /// 更新処理
        /// </summary>
        virtual void Update() = 0;

        /// <summary>
        /// 終了処理
        /// </summary>
        virtual void Finalize() = 0;

    protected:
        IEngineSubsystem() = default;
        IEngineSubsystem(const IEngineSubsystem&) = delete;
        IEngineSubsystem& operator=(const IEngineSubsystem&) = delete;
    };
}
