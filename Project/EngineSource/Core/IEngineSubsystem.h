#pragma once

namespace GameEngine {

    /// <summary>
    /// エンジンサブシステムのインターフェース
    /// </summary>
    class IEngineSubsystem {
    public:
        virtual ~IEngineSubsystem() = default;

        virtual void Initialize() = 0;
        virtual void Update() = 0;
        virtual void Finalize() = 0;

    protected:
        IEngineSubsystem() = default;
        IEngineSubsystem(const IEngineSubsystem&) = delete;
        IEngineSubsystem& operator=(const IEngineSubsystem&) = delete;
    };
}
