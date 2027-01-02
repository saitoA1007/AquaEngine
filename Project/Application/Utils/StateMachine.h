#pragma once
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include "FatalError.h"

/// <summary>
/// 状態の登録と切り替えをおこなう
/// </summary>
/// <typeparam name="Key">状態を表す列挙型</typeparam>
/// <typeparam name="State">状態の基底クラス</typeparam>
template<class Key, class State>
class StateMachine final {
public:
    StateMachine() = default;
    StateMachine(const StateMachine&) = delete;
    StateMachine& operator=(const StateMachine&) = delete;

    /// <summary>
    /// 状態を登録する
    /// </summary>
    void Register(Key key, std::unique_ptr<State> state) {
        states_[key] = std::move(state);
    }

    /// <summary>
    /// 状態を切り替える
    /// </summary>
    void ChangeState(Key key) {
        ChangeState(key, [] {});
    }

    /// <summary>
    /// 状態を切り替える
    /// </summary>
    template<class T>
    void ChangeState(Key key, T&& onSwitch) {
        State* next = Get(key);
        if (!next) {
            GameEngine::FatalError("StateMachine : 登録されていない状態 (" + std::to_string(static_cast<long long>(key)) + ") に切り替えようとしました。");
        }
        // 終了処理、切り替え時の処理、開始処理の順に呼び出す
        if (current_) {
            current_->Exit();
        }
        onSwitch();
        currentKey_ = key;
        current_ = next;
        current_->Enter();
    }

    /// <summary>
    /// リクエストがあれば取り出して切り替える
    /// </summary>
    bool ApplyRequest(std::optional<Key>& request) {
        if (!request.has_value()) {
            return false;
        }
        // 切り替え先の処理で新しい要求を出せるよう、先に要求を消してから切り替える
        Key next = *request;
        request = std::nullopt;
        ChangeState(next);
        return true;
    }

    /// <summary>
    /// 今の状態のExitを呼び、状態が無い状態にする
    /// </summary>
    void Stop() {
        if (current_) {
            current_->Exit();
            current_ = nullptr;
        }
    }

    /// <summary>
    /// 今の状態のUpdateを呼ぶ
    /// </summary>
    template<class... Args>
    void Update(Args&&... args) {
        if (current_) {
            current_->Update(std::forward<Args>(args)...);
        }
    }

    /// <summary>
    /// 登録されている全ての状態に処理をおこなう
    /// </summary>
    template<class T>
    void ForEach(T&& func) {
        for (auto& [key, state] : states_) {
            func(*state);
        }
    }

    /// <summary>
    /// キーに対応する状態を取得。登録されていない場合はnullptr
    /// </summary>
    /// <param name="key">状態のキー</param>
    State* Get(Key key) const {
        auto it = states_.find(key);
        return (it != states_.end()) ? it->second.get() : nullptr;
    }

    /// <summary>
    /// 現在の状態を取得。状態が無い場合はnullptr
    /// </summary>
    State* GetCurrent() const { return current_; }

    /// <summary>
    /// 現在の状態のキーを取得
    /// </summary>
    Key GetCurrentKey() const { return currentKey_; }

    /// <summary>
    /// 状態が設定されているか
    /// </summary>
    /// <returns>設定されていればtrue</returns>
    bool IsRunning() const { return current_ != nullptr; }

private:
    std::unordered_map<Key, std::unique_ptr<State>> states_;
    State* current_ = nullptr;
    Key currentKey_{};
};
