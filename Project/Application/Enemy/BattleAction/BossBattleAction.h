#pragma once
#include <numbers>
#include "BossBattleActionBase.h"

// 突進攻撃
class BossRushAttackAction : public BossBattleActionBase {
public:
    // 移動状態
    enum class State {
        kMove,
        kRush,

        kMaxCount
    };

public:
    /// <summary>
    /// 共通データを受け取り、突進の音を取得する
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    BossRushAttackAction(BossBattleStateCommonData& commonData);

    ~BossRushAttackAction() = default;

    /// <summary>
    /// 回り込む角度と移動時間を求め、突進を始める準備をする
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 突進の段階に応じて、回り込みと突進を進める
    /// </summary>
    void Update() override;

    /// <summary>
    /// 途中で中断された場合も含め、突進エフェクトを無効にする
    /// </summary>
    void Exit() override;

    /// <summary>
    /// 突進のパラメータを登録する
    /// </summary>
    /// <param name="param">パラメータの登録先</param>
    void RegisterParameter(GameEngine::DebugParameter* param) override;

private:
    // 回転移動の速度
    float rotateMoveSpeed_ = 30.0f;

    // 回転移動の最小時間
    float rotateMoveMinTime_ = 0.5f;

    // 突進する時間
    float rushMaxTime_ = 2.0f;

    // 突進の移動範囲の割合
    float rushDistanceRatio_ = 1.5f;

    // 回り込む時に外側へ膨らむ量
    float swellRadius_ = 2.0f;

    // 回り込んでいる時の体の傾き
    float rotateMoveTilt_ = 0.2f;

    // 突進エフェクトを体から前に出す距離
    float rushEffectOffset_ = 4.0f;

    // 突進の向きをステージの中心方向から変えられる角度の上限
    float rushLimitAngle_ = std::numbers::pi_v<float> / 6.0f;

    // 突進が終わる高さ
    float rushEndPosY_ = -1.0f;

private:

    State state_ = State::kMove;

    // 回転移動の角度
    float startAngle_ = 0.0f;
    float endAngle_ = 0.0f;
    float angle_ = 0.0f;

    // 回転移動時間
    float rotateMoveMaxTime_ = 1.0f;

    // 突進の位置
    Vector3 startRushPos_;
    Vector3 endRushPos_;

    float timer_ = 0.0f;

    // 突進音
    uint32_t rushSH_ = 0;

private:

    /// <summary>
    /// 突進を始める位置まで、円を描くように回り込む
    /// </summary>
    void RotateMove();

    /// <summary>
    /// 開始位置から終了位置まで、高さを変えながら突進する
    /// </summary>
    void RushAttack();

};

// 待機
class BossWaitAction : public BossBattleActionBase {
public:
    /// <summary>
    /// 共通データを受け取る
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    BossWaitAction(BossBattleStateCommonData& commonData);

    ~BossWaitAction() = default;

    /// <summary>
    /// 待機時間を初期化する
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 待機時間を計測し、経過したら完了にする
    /// </summary>
    void Update() override;

    /// <summary>
    /// 待機の終了処理
    /// </summary>
    void Exit() override;

    /// <summary>
    /// 待機のパラメータを登録する
    /// </summary>
    /// <param name="param">パラメータの登録先</param>
    void RegisterParameter(GameEngine::DebugParameter* param) override;

private:

    float timer_ = 0.0f;
    // 待機時間
    float maxTime_ = 1.0f;
};

// 横断する動き
class BossCrossMoveAction : public BossBattleActionBase {
public:

    // 横断の状態
    enum class State {
        kIn,
        kMain,
        kEnd,

        kMaxCount
    };

public:
    /// <summary>
    /// 共通データを受け取る
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    BossCrossMoveAction(BossBattleStateCommonData& commonData);

    ~BossCrossMoveAction() = default;

    /// <summary>
    /// 横断移動の開始位置と終了位置を決める
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 上下に揺れながら、ステージを横断する
    /// </summary>
    void Update() override;

    /// <summary>
    /// 横断移動の終了処理。現在は処理なし
    /// </summary>
    void Exit() override;

    /// <summary>
    /// 横断移動のパラメータを登録する
    /// </summary>
    /// <param name="param">パラメータの登録先</param>
    void RegisterParameter(GameEngine::DebugParameter* param) override;

private:

    // はみ出る割合
    float crossEndRatio_ = 1.0f;

    // 最大時間
    float maxTime_ = 4.0f;

    // 最大の振れ幅
    float maxMoveHeight_ = 2.0f;

    // 上下移動する回数
    float upDownCount_ = 3.0f;

    // 横断する方向のばらつき
    float crossAngleRange_ = std::numbers::pi_v<float> / 4.0f;

private:
    State state_ = State::kIn;

    Vector3 startPos_;
    Vector3 endPos_;

    Vector3 startCurrentRotDir_;
    Vector3 endRotDir_;
    Vector3 finalRotDir_;

    float timer_ = 0.0f;
};

// ステージに沿って移動
class RotateMoveAction : public BossBattleActionBase {
public:
    /// <summary>
    /// 共通データを受け取る
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    RotateMoveAction(BossBattleStateCommonData& commonData);

    ~RotateMoveAction() = default;

    /// <summary>
    /// 旋回する方向と終了角度を決める
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 上下に揺れながら、ステージの外周に沿って旋回する
    /// </summary>
    void Update() override;

    /// <summary>
    /// 旋回移動の終了処理
    /// </summary>
    void Exit() override;

    /// <summary>
    /// 旋回移動のパラメータを登録する
    /// </summary>
    /// <param name="param">パラメータの登録先</param>
    void RegisterParameter(GameEngine::DebugParameter* param) override;

private:
    // ステージ半径の割合
    float offsetStageRadius_ = 0.0f;

    // 最大の時間
    float maxTime_ = 1.0f;

    // 最大の振れ幅
    float maxMoveHeight_ = 2.0f;

    // 1回の移動で進む角度
    float rotateMoveAngle_ = std::numbers::pi_v<float> * 0.5f;

private:
    // 回転移動の角度
    float startAngle_ = 0.0f;
    float endAngle_ = 0.0f;
    float angle_ = 0.0f;

    // 上下する回数
    float cycleCount_ = 0.0f;

    Vector3 startCurrentRotDir_;
    Vector3 endRotDir_;
    Vector3 finalRotDir_;

    float timer_ = 0.0f;
};

// 氷柱攻撃
class IceFallAttackAction : public BossBattleActionBase {
public:
    /// <summary>
    /// 共通データを受け取り、叫び声の音を取得する
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    IceFallAttackAction(BossBattleStateCommonData& commonData);

    ~IceFallAttackAction() = default;

    /// <summary>
    /// 叫ぶアニメーションを再生し、氷柱攻撃を開始する
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 叫び終わるまでの時間を計測し、経過したら完了にする
    /// </summary>
    void Update() override;

    /// <summary>
    /// 氷柱攻撃の終了処理。現在は処理なし
    /// </summary>
    void Exit() override;

    /// <summary>
    /// 氷柱攻撃のパラメータを登録する
    /// </summary>
    /// <param name="param">パラメータの登録先</param>
    void RegisterParameter(GameEngine::DebugParameter* param) override;

private:
    // ステージの使用する範囲割合
    float rangeRadiusRatio_ = 0.8f;

    // 氷柱同士の最小距離
    float minDistance_ = 5.0f;

    // 発生させる数
    int32_t iceFallNum_ = 3;

    // ステージに存在させる最大の氷柱の数
    int32_t iceFallMaxNum_ = 5;

    // 試行回数
    int32_t maxIter_ = 100;

    float maxTime_ = 1.0f;

    // 叫ぶ音
    uint32_t screamSH_ = 0;

private:
    float timer_ = 0.0f;

};

// 風攻撃
class WindAttackAction : public BossBattleActionBase {
public:

    enum class State {
        kIn,
        kMain,
        kOut,
    };

public:
    /// <summary>
    /// 共通データを受け取り、氷の息の音を取得する
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    WindAttackAction(BossBattleStateCommonData& commonData);

    ~WindAttackAction() = default;

    /// <summary>
    /// 風を振る方向を求め、氷の息の準備アニメーションを再生する
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 段階に応じて、向きを変えながら風攻撃を進める
    /// </summary>
    void Update() override;

    /// <summary>
    /// 風攻撃の終了処理
    /// </summary>
    void Exit() override;

    /// <summary>
    /// 風攻撃のパラメータを登録する
    /// </summary>
    /// <param name="param">パラメータの登録先</param>
    void RegisterParameter(GameEngine::DebugParameter* param) override;

private:

    float inMaxTime_ = 1.0f;
    float mainMaxTime_ = 3.0f;
    float outMaxTime_ = 1.0f;

    float windDirY_ = -0.1f;

    // 正面から左右に首を振る角度
    float windSwingAngle_ = std::numbers::pi_v<float> / 4.0f;

private:

    float timer_ = 0.0f;

    Vector3 startCurrentRotDir_;
    
    Vector3 startRotDir_;
    Vector3 endRotDir_;

    State state_ = State::kIn;

    // ブレス音
    uint32_t iceBreathSH_ = 0;
};

// リセットアクション
class ResetAction : public BossBattleActionBase {
public:

    enum class State {
        kIn,
        kMain,
        kOut,

        kMaxCount
    };

public:
    /// <summary>
    /// 共通データを受け取る
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    ResetAction(BossBattleStateCommonData& commonData);

    ~ResetAction() = default;

    /// <summary>
    /// 戻る位置と移動時間を求める
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 段階に応じて向きを変え、元の位置へ移動する
    /// </summary>
    void Update() override;

    /// <summary>
    /// 元の位置に戻る動作の終了処理
    /// </summary>
    void Exit() override;

    /// <summary>
    /// 元の位置に戻る動作のパラメータを登録する
    /// </summary>
    /// <param name="param">パラメータの登録先</param>
    void RegisterParameter(GameEngine::DebugParameter* param) override;

private:

    // 移動速度。移動時間を求めるのに使用
    float moveSpeed_ = 20.0f;

    // 回転速度。回転する時間を求めるのに使用
    float rotateSpeed_ = 6.0f;

    // 戻る位置
    float resetRadiusRatio_ = 0.8f;

private:
    Vector3 inStartRotDir_;
    Vector3 inEndRotDir_;

    Vector3 outStartRotDir_;
    Vector3 outEndRotDir_;

    Vector3 startPos_;
    Vector3 endPos_;

    float timer_ = 0.0f;

    float moveMaxTime_ = 0.0f;
    float inRotateMaxTime_ = 1.0f;
    float outRotateMaxTime_ = 1.0f;

    State state_ = State::kIn;
};