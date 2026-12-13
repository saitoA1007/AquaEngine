#pragma once
#include <initializer_list>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include "Animator.h"
#include "AnimationManager.h"
#include "FPSCounter.h"
#include "FatalError.h"
#include "LogManager.h"

/// <summary>
/// アニメーションの再生をおこなう機能
/// </summary>
/// <typeparam name="Type">アニメーションの種類を表す列挙型</typeparam>
template<class Type>
class AnimationPlayer final {
public:
    AnimationPlayer(const AnimationPlayer&) = delete;
    AnimationPlayer& operator=(const AnimationPlayer&) = delete;

    /// <summary>
    /// 種類ごとにAnimationManagerに登録されたアニメーション群を取得し、最初のアニメーションを設定する
    /// </summary>
    /// <param name="groups">種類と、AnimationManager に登録した名前の組</param>
    /// <param name="firstType">最初に設定するアニメーションの種類</param>
    /// <param name="firstName">最初に設定するアニメーションの名前</param>
    AnimationPlayer(GameEngine::Model* model, GameEngine::AnimationManager* animationManager,
        std::initializer_list<std::pair<Type, const char*>> groups, Type firstType, const std::string& firstName) {

        // アニメーションデータを取得
        for (const auto& [type, groupName] : groups) {
            animationData_[type] = animationManager->GetNameByAnimations(groupName);
        }

        // 最初のアニメーションが無いとアニメーターを作れないので続行しない
        const AnimationData* first = Find(firstType, firstName);
        if (!first) {
            GameEngine::FatalError("最初のアニメーション \"" + firstName + "\" が見つからないため続行できません。");
        }

        // アニメーターを初期化
        animator_.Initialize(model, first);
        currentType_ = firstType;
    }
   
    /// <summary>
    /// アニメーションを再生する。再生時間はアニメーションの長さを使う
    /// </summary>
    void Play(Type type, const std::string& animeName, bool isLoop = true) {
        const AnimationData* data = Find(type, animeName);
        if (!data) { return; }
        Begin(type, data, data->duration, isLoop);
    }

    /// <summary>
    /// アニメーションを再生する。再生時間を指定する
    /// </summary>
    void Play(Type type, const std::string& animeName, float maxTime, bool isLoop = true) {
        const AnimationData* data = Find(type, animeName);
        if (!data) { return; }
        Begin(type, data, maxTime, isLoop);
    }

    /// <summary>
    /// 再生を進めて姿勢を計算する
    /// </summary>
    void Update() {
        if (isStop_) { return; }

        // 再生時間が 0 以下のアニメーションは最後の姿勢にする
        if (maxTime_ > 0.0f) {
            timer_ += GameEngine::FpsCounter::GetGameDeltaTime() / maxTime_;
        } else {
            timer_ = 1.0f;
        }

        if (timer_ >= 1.0f) {
            timer_ = isLoop_ ? 0.0f : 1.0f;
        }

        animator_.ComputeUpdate(timer_);
    }

    // 一時停止
    void Stop() { isStop_ = true; }

    // 一時停止した位置から再開
    void Resume() { isStop_ = false; }

    // 現在のアニメーションの種類
    Type GetCurrentType() const { return currentType_; }

    // 描画で個体の姿勢を参照するためのアニメーターを取得
    GameEngine::Animator* GetAnimator() { return &animator_; }

private:
    // アニメーション再生クラス
    GameEngine::Animator animator_;

    // アニメーションのデータ
    std::unordered_map<Type, std::map<std::string, AnimationData>> animationData_;

    // 現在の種類
    Type currentType_{};

    bool isStop_ = false;
    bool isLoop_ = false;
    float maxTime_ = 1.0f;
    float timer_ = 0.0f;

private:
    // 種類と名前からアニメーションを探す
    const AnimationData* Find(Type type, const std::string& animeName) const {
        auto group = animationData_.find(type);
        if (group != animationData_.end()) {
            auto data = group->second.find(animeName);
            if (data != group->second.end()) {
                return &data->second;
            }
        }
        LogManager::GetInstance().Log("[Warning] Animation not found : " + animeName);
        return nullptr;
    }

    // アニメーションの再生を始める
    void Begin(Type type, const AnimationData* data, float maxTime, bool isLoop) {
        isLoop_ = isLoop;
        maxTime_ = maxTime;
        timer_ = 0.0f;
        currentType_ = type;
        // アニメーションデータをセット
        animator_.SetAnimationData(data);
    }
};
