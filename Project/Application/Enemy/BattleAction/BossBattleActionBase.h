#pragma once
#include <optional>
#include "Vector3.h"
#include "Matrix4x4.h"
#include "Transform.h"
#include "Application/Utils/IState.h"

namespace GameEngine {
    // 前方宣言
    class DebugParameter;
}
class BossRangedAttackManager;
class BossAnimator;

// ボスの戦い中の状態
enum class BossBattleState {
    kRushAttack,    // 突進攻撃
    kWindAttack,    // 風の発射
    kIceFallAttack, // 氷柱を落とす攻撃

    kWait,          // その場で留まる。攻撃と攻撃の小休憩
    kRotateMove,    // 回転して回る動き
    kCrossMove,     // 横断する動き

    kResetMove,     // 位置をリセットする時に使用

    kInMove,        // 最初の時に取る行動

    kMaxCount
};

// 戦いで使用する共通データ
struct BossBattleStateCommonData {
    Transform transform = { {2,2,2},{0,0,0},{0,0,0} };

    // プレイヤーの位置
    const Vector3* playerPos;

    // ステージの半径。戦闘の開始時に設定される
    float stageRadius = 0.0f;

    // 移動する時のY軸の基本位置
    float baseHeight = 5.0f;

    // 状態
    BossBattleState state = BossBattleState::kWait;
    // 状態遷移のリクエスト
    std::optional<BossBattleState> requestState = std::nullopt;

    // アニメーション
    BossAnimator* animator = nullptr;

    // 遠距離攻撃管理
    BossRangedAttackManager* rangedAttackManager = nullptr;
};

/// <summary>
/// ボスのバトル中の行動の基底クラス
/// </summary>
class BossBattleActionBase : public IState<> {
public:
    /// <summary>
    /// 戦闘中の行動で共有するデータを受け取る
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    explicit BossBattleActionBase(BossBattleStateCommonData& commonData) : commonData_(commonData) {}

    ~BossBattleActionBase() override = default;

    /// <summary>
    /// 値を登録する
    /// </summary>
    virtual void RegisterParameter([[maybe_unused]] GameEngine::DebugParameter* param) {};

    /// <summary>
    /// 攻撃が完了したかどうか
    /// </summary>
    bool IsFinished() const { return isFinished_; }

protected:
    // 共通データ
    BossBattleStateCommonData& GetCommonData() const { return commonData_; }

    // 完了状態を設定する
    void SetFinished(bool isFinished) { isFinished_ = isFinished; }

private:
    // 共通データ
    BossBattleStateCommonData& commonData_;

    bool isFinished_ = false;
};