#pragma once
#include <optional>
#include "Application/Utils/IState.h"

// 前方宣言
namespace GameEngine {
    class InputCommand;
}
class TimeController;

// 状態
enum class ScenePhase {
    kTitle,    // タイトル
    kTutorial, // チュートリアル
    kPlay,     // プレイ
    kGameOver, // ゲームオーバー
    kClear,    // クリア
    kPause,    // ポーズ
    kOption,   // オプション
    kClearMovie, // 撃破ムービー

    kMaxCount
};

// 各フェーズで共通データ
struct PhaseCommonData {

    // 現在のフェーズ
    ScenePhase currentPhase = ScenePhase::kTitle;

    // リクエスト
    std::optional<ScenePhase> requestPhase = std::nullopt;

    // プレイ時間
    float playTime = 0.0f;

    // 入力処理
    GameEngine::InputCommand* inputCommand = nullptr;

    // 時間の管理
    TimeController* timeController = nullptr;

    // シーンの状態をリセットする
    bool resetScene = false;

    // 前のフェーズを設定
    void SetPrePhase() {
        prePhase = currentPhase;
    }

    // 前のフェーズを取得
    ScenePhase GetPrePhase() const { return prePhase; }

private:
    // 前のフェーズ
    ScenePhase prePhase = ScenePhase::kTitle;
};

/// <summary>
/// シーンのフェーズの基底クラス
/// </summary>
class ScenePhaseBase : public IState<> {
public:
    /// <summary>
    /// フェーズで共有するデータを受け取る
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    explicit ScenePhaseBase(PhaseCommonData& commonData) : commonData_(commonData) {}

    ~ScenePhaseBase() override = default;

protected:
    /// <summary>
    /// フェーズで共有するデータを取得
    /// </summary>
    PhaseCommonData& GetCommonData() const { return commonData_; }

private:
    PhaseCommonData& commonData_;
};