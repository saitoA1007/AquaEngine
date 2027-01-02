#pragma once
#include <algorithm>
#include <cstdint>

/// <summary>
/// 体力を管理する機能
/// </summary>
class Health final {
public:
    /// <summary>
    /// リセット
    /// </summary>
    void Reset(int32_t maxHp) {
        maxHp_ = std::max(maxHp, 1);
        currentHp_ = maxHp_;
        invincibleTimer_ = 0.0f;
    }

    /// <summary>
    /// 無敵時間を進める
    /// </summary>
    /// <param name="deltaTime">経過時間</param>
    void Update(float deltaTime) {
        if (invincibleTimer_ > 0.0f) {
            invincibleTimer_ = std::max(invincibleTimer_ - deltaTime, 0.0f);
        }
    }

    /// <summary>
    /// ダメージを受ける
    /// </summary>
    /// <param name="damage">ダメージ量</param>
    /// <param name="invincibleTime">ダメージを受けた後の無敵時間</param>
    bool TakeDamage(int32_t damage, float invincibleTime = 0.0f) {
        if (IsInvincible()) { return false; }
        currentHp_ = std::max(currentHp_ - damage, 0);
        invincibleTimer_ = invincibleTime;
        return true;
    }

    /// <summary>
    /// 回復する
    /// </summary>
    bool Heal(int32_t amount) {
        if (IsDead() || currentHp_ >= maxHp_) { return false; }
        currentHp_ = std::min(currentHp_ + amount, maxHp_);
        return true;
    }

    /// <summary>
    /// 現在のHpを取得
    /// </summary>
    int32_t GetCurrentHp() const { return currentHp_; }

    /// <summary>
    /// 最大Hpを取得
    /// </summary>
    int32_t GetMaxHp() const { return maxHp_; }

    /// <summary>
    /// Hpが0になったか
    /// </summary>
    /// <returns>Hpが0ならtrue</returns>
    bool IsDead() const { return currentHp_ <= 0; }

    // ダメージ後の無敵時間中か
    bool IsInvincible() const { return invincibleTimer_ > 0.0f; }
    // 無敵時間の残り（秒）
    float GetInvincibleTimer() const { return invincibleTimer_; }

private:
    int32_t maxHp_ = 1;
    int32_t currentHp_ = 1;
    float invincibleTimer_ = 0.0f;
};
