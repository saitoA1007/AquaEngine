#pragma once
#include "System/Base/IEngineSubsystem.h"
#include "Window/WindowsApp.h"
#include "Common/FpsCounter.h"

namespace GameEngine {

    /// <summary>
    /// コアサブシステムの初期化に使用する設定
    /// </summary>
    struct CoreSubsystemDesc {
        std::wstring title = L"GameEngine";
        uint32_t     width = WindowsApp::kWindowWidth;
        uint32_t     height = WindowsApp::kWindowHeight;
        HINSTANCE    hInstance{};
    };

    /// <summary>
    /// コアサブシステム
    /// </summary>
    class CoreSubsystem : public IEngineSubsystem {
    public:
        explicit CoreSubsystem(const CoreSubsystemDesc& desc);
        ~CoreSubsystem();

        void Initialize() override;
        void Update()     override;
        void Finalize()   override;

        // ウィンドウが閉じられたか
        bool IsWindowCloseRequested() const;

        WindowsApp* GetWindowsApp() const { return windowsApp_.get(); }
        FpsCounter* GetFpsCounter()  const { return fpsCounter_.get(); }

    private:
        CoreSubsystemDesc desc_;

        std::unique_ptr<WindowsApp> windowsApp_;
        std::unique_ptr<FpsCounter> fpsCounter_;
    };
}