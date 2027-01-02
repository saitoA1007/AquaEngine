#pragma once
#include "Application/GamePlay/ScenePhaseBase.h"
#include "Application/Utils/Timer.h"
#include "Application/GamePlay/OptionSettings.h"
#include "Application/Utils/MenuInput.h"

// 前方宣言
class Player;
class BossEnemy;
class CameraController;
class TitleUIManager;
class PlayUIManager;
class GameOverUIManager;
class ClearUIManager;
class PauseUIManager;
class EnterMovieUIManager;
class OptionUIManager;
class ScreenFadeUIManager;

// タイトル
class TitlePhase : public ScenePhaseBase {
public:
    /// <summary>
    /// タイトルで使う機能を受け取り、使用する音を取得する
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    /// <param name="cameraController">カメラの管理機能</param>
    /// <param name="titleUIManager">タイトルのUI</param>
    /// <param name="player">プレイヤー</param>
    TitlePhase(PhaseCommonData& commonData, CameraController* cameraController, TitleUIManager* titleUIManager, Player* player);

    ~TitlePhase() = default;

    /// <summary>
    /// ゲームのBGMを止めてタイトルのBGMを再生し、UIを表示する
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 決定入力でUIのフェードアウトを始め、終わればチュートリアルへ進む。オプション入力で設定画面を開く
    /// </summary>
    void Update() override;

    /// <summary>
    /// タイトルのUIを無効にし、オプション以外に進む場合はタイトルを終える
    /// </summary>
    void Exit() override;

private:
    CameraController* cameraController_ = nullptr;

    TitleUIManager* titleUIManager_ = nullptr;

    Player* player_ = nullptr;

    // タイトルBGM
    uint32_t titleBgmSH_ = 0;
};

// チュートリアル
class TutorialPhase : public ScenePhaseBase {
public:
    /// <summary>
    /// チュートリアルで使う機能を受け取る
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    /// <param name="cameraController">カメラの管理機能</param>
    /// <param name="player">プレイヤー</param>
    /// <param name="bossEnemy">ボス</param>
    /// <param name="playUIManager">プレイ中のUI</param>
    /// <param name="enterMovieUIManager">ボス登場ムービーのUI</param>
    TutorialPhase(PhaseCommonData& commonData, CameraController* cameraController, Player* player, BossEnemy* bossEnemy, PlayUIManager* playUIManager,
        EnterMovieUIManager* enterMovieUIManager);

    ~TutorialPhase() = default;

    /// <summary>
    /// プレイ用のUIを有効にし、チュートリアルの案内を表示する
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 卵が割れたらボスの登場ムービーを進める
    /// </summary>
    void Update() override;

    /// <summary>
    /// ポーズ以外に進む場合は、ゲーム用のUI表示に切り替える
    /// </summary>
    void Exit() override;

private:
    // ボス
    BossEnemy* bossEnemy_ = nullptr;

    // プレイヤー
    Player* player_ = nullptr;

    // UI
    PlayUIManager* playUIManager_ = nullptr;

    // カメラ管理処理
    CameraController* cameraController_ = nullptr;

    // 入りのムービーのUI
    EnterMovieUIManager* enterMovieUIManager_ = nullptr;
    // ボスの名前を表示したか
    bool isPlayBossName_ = false;

    // タイトルBGM(ムービーに入るまで鳴らす)
    uint32_t titleBgmSH_ = 0;
};

// プレイ
class PlayPhase : public ScenePhaseBase {
public:
    /// <summary>
    /// プレイ中に使う機能を受け取り、ゲームのBGMを取得する
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    /// <param name="player">プレイヤー</param>
    /// <param name="bossEnemy">ボス</param>
    /// <param name="playUIManager">プレイ中のUI</param>
    /// <param name="cameraController">カメラの管理機能</param>
    PlayPhase(PhaseCommonData& commonData, Player* player, BossEnemy* bossEnemy, PlayUIManager* playUIManager, CameraController* cameraController);

    ~PlayPhase() = default;

    /// <summary>
    /// ゲームのBGMを再生し、プレイ時間の計測を始める
    /// </summary>
    void Enter() override;

    /// <summary>
    /// UIにHpなどを反映し、ポーズの入力と勝敗を確認する
    /// </summary>
    void Update() override;

    /// <summary>
    /// ポーズ以外に進む場合は計測を止め、プレイ時間を保存する
    /// </summary>
    void Exit() override;

private:
    // プレイヤー
    Player* player_ = nullptr;

    // ボス
    BossEnemy* bossEnemy_ = nullptr;

    // UI
    PlayUIManager* playUIManager_ = nullptr;

    // カメラ管理処理
    CameraController* cameraController_ = nullptr;

    // プレイ時間を計測
    Timer playTimer_;

    // ゲームBGM
    uint32_t gameBgmSH_ = 0;
};

// ポーズシーン
class PausePhase : public ScenePhaseBase {
public:
    /// <summary>
    /// ポーズのUIを受け取り、非表示にしておく
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    /// <param name="pauseUIManager">ポーズ画面のUI</param>
    PausePhase(PhaseCommonData& commonData, PauseUIManager* pauseUIManager);

    ~PausePhase() = default;

    /// <summary>
    /// 戻り先のフェーズを保存し、ポーズ画面を開く
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 時間を止めたまま、項目の選択と決定を処理する
    /// </summary>
    void Update() override;

    /// <summary>
    /// オプション以外に進む場合は時間を元に戻し、UIを無効にする
    /// </summary>
    void Exit() override;

private:
    PauseUIManager* pauseUIManager_ = nullptr;

    int32_t selectNum_ = 0;

    // 上下の選択入力
    MenuInput menuInput_{ "SelectUp", "SelectDown" };

    // ポーズを閉じた時に戻るフェーズ
    ScenePhase returnPhase_ = ScenePhase::kPlay;
};

// ゲームオーバーシーン
class GameOverPhase : public ScenePhaseBase {
public:
    /// <summary>
    /// ゲームオーバーのUIを受け取り、非表示にしておく
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    /// <param name="gameOverUIManager">ゲームオーバーのUI</param>
    GameOverPhase(PhaseCommonData& commonData, GameOverUIManager* gameOverUIManager);

    ~GameOverPhase() = default;

    /// <summary>
    /// ゲームオーバーのUIを表示し、入りのアニメーションを始める
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 項目の選択と決定を処理する
    /// </summary>
    void Update() override;

    /// <summary>
    /// ゲームオーバーのUIを無効にする
    /// </summary>
    void Exit() override;

private:
    GameOverUIManager* gameOverUIManager_ = nullptr;

    // 上下の選択入力
    MenuInput menuInput_{ "SelectUp", "SelectDown" };
};

// 撃破ムービー
class ClearMoviePhase : public ScenePhaseBase {
public:
    // ムービーの段階
    enum class Step {
        kFadeIn,  // 白で画面を覆う
        kMovie,   // 撃破ムービーを流す
    };

public:
    /// <summary>
    /// 撃破ムービーで使う機能を受け取る
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    /// <param name="player">プレイヤー</param>
    /// <param name="bossEnemy">ボス</param>
    /// <param name="playUIManager">プレイ中のUI</param>
    /// <param name="cameraController">カメラの管理機能</param>
    /// <param name="screenFadeUIManager">画面を覆うフェードのUI</param>
    ClearMoviePhase(PhaseCommonData& commonData, Player* player, BossEnemy* bossEnemy, PlayUIManager* playUIManager,
        CameraController* cameraController, ScreenFadeUIManager* screenFadeUIManager);

    ~ClearMoviePhase() = default;

    /// <summary>
    /// プレイヤーを無敵にし、画面を白で覆い始める
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 画面を覆う、撃破ムービー、終了の段階を順に進める
    /// </summary>
    void Update() override;

    /// <summary>
    /// 黒帯を消す
    /// </summary>
    void Exit() override;

private:
    Player* player_ = nullptr;
    BossEnemy* bossEnemy_ = nullptr;
    PlayUIManager* playUIManager_ = nullptr;
    CameraController* cameraController_ = nullptr;

    // 画面遷移用の白いスプライト
    ScreenFadeUIManager* screenFadeUIManager_ = nullptr;

    Step step_ = Step::kFadeIn;

    // クリア時の音
    uint32_t fanfareSH_ = 0;
};

// クリア
class ClearPhase : public ScenePhaseBase {
public:
    /// <summary>
    /// クリア画面のUIを受け取り、使用する音を取得する
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    /// <param name="clearUIManager">クリア画面のUI</param>
    ClearPhase(PhaseCommonData& commonData, ClearUIManager* clearUIManager);

    ~ClearPhase() = default;

    /// <summary>
    /// クリア画面のUIを表示し、入りのアニメーションを始める
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 決定入力でタイトルに戻る
    /// </summary>
    void Update() override;

    /// <summary>
    /// クリア画面のUIを無効にする
    /// </summary>
    void Exit() override;

private:
    ClearUIManager* clearUIManager_ = nullptr;

    // 戻る時の音
    uint32_t backSH_ = 0;
};

// オプション
class OptionPhase : public ScenePhaseBase {
public:
    /// <summary>
    /// 設定画面のUIとカメラを受け取り、音量確認用の音を取得する
    /// </summary>
    /// <param name="commonData">共有するデータ</param>
    /// <param name="optionUIManager">設定画面のUI</param>
    /// <param name="cameraController">カメラの管理機能</param>
    OptionPhase(PhaseCommonData& commonData, OptionUIManager* optionUIManager, CameraController* cameraController);

    ~OptionPhase() = default;

    /// <summary>
    /// 戻り先のフェーズを保存し、設定画面を開く
    /// </summary>
    void Enter() override;

    /// <summary>
    /// 項目の選択と値の変更を処理する
    /// </summary>
    void Update() override;

    /// <summary>
    /// UIを無効にし、ポーズ以外に戻る場合は時間を元に戻す
    /// </summary>
    void Exit() override;

private:
    OptionUIManager* optionUIManager_ = nullptr;
    CameraController* cameraController_ = nullptr;

    // 設定
    OptionSettings settings_;

    // 戻り先のフェーズ
    ScenePhase returnPhase_ = ScenePhase::kTitle;

    // 選択中の項目
    int32_t selectNum_ = 0;

    // 上下左右の入力
    MenuInput menuInput_{ "OptionUp", "OptionDown", "OptionLeft", "OptionRight" };

    // SEの確認用の音
    uint32_t seCheckHandle_ = 0;

private:
    // 選択中の項目の値を変更する
    void ChangeValue(int32_t dir);

    // 設定を音量、カメラ、UIに反映する
    void ApplySettings();
};