#pragma once
#include "Common/LogManager.h"
#include <chrono>

namespace GameEngine {

    /// <summary>
    /// 時間を計測してログを表示する
    /// </summary>
    class ScopedTimer {
    public:
        /// <summary>
        /// 計測する処理の名前を受け取り、時間の計測を開始する
        /// </summary>
        /// <param name="name">計測する処理の名前</param>
        explicit ScopedTimer(std::string name)
            : name_(std::move(name)), start_(Clock::now()) {}

        /// <summary>
        /// 生成からの経過時間をミリ秒単位でログに出力する
        /// </summary>
        ~ScopedTimer() {
            const double ms = std::chrono::duration<double, std::milli>(Clock::now() - start_).count();
            LogManager::GetInstance().Log("[LoadTime] " + name_ + " : " + std::to_string(ms) + " ms\n");
        }

        ScopedTimer(const ScopedTimer&) = delete;
        ScopedTimer& operator=(const ScopedTimer&) = delete;

    private:
        using Clock = std::chrono::steady_clock;
        std::string name_;
        Clock::time_point start_;
    };
}