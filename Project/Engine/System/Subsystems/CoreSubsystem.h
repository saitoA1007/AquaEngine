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
        /// <summary>
        /// ウィンドウのタイトルと大きさの設定を受け取る
        /// </summary>
        /// <param name="desc">ウィンドウのタイトルと大きさの設定</param>
        explicit CoreSubsystem(const CoreSubsystemDesc& desc);

        /// <summary>
        /// デストラクタ
        /// </summary>
        ~CoreSubsystem();

        /// <summary>
        /// ウィンドウを作成し、FPSの計測を初期化する
        /// </summary>
        void Initialize() override;

        /// <summary>
        /// FPSの計測を更新する
        /// </summary>
        void Update()     override;

        /// <summary>
        /// ウィンドウを破棄する
        /// </summary>
        void Finalize()   override;

        // ウィンドウが閉じられたか
        bool IsWindowCloseRequested() const;

        /// <summary>
        /// ウィンドウの管理機能を取得
        /// </summary>
        WindowsApp* GetWindowsApp() const { return windowsApp_.get(); }

        /// <summary>
        /// FPSの計測機能を取得
        /// </summary>
        FpsCounter* GetFpsCounter()  const { return fpsCounter_.get(); }

    private:
        CoreSubsystemDesc desc_;

        std::unique_ptr<WindowsApp> windowsApp_;
        std::unique_ptr<FpsCounter> fpsCounter_;
    };
}