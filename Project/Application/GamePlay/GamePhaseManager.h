#pragma once
#include <unordered_map>
#include <memory>
#include "GameObject.h"
#include "ScenePhaseBase.h"
#include "Application/Utils/StateMachine.h"
#include "PostProcess/PostEffectData.h"
#include "Application/Utils/TimeController.h"

// 前方宣言
namespace GameEngine {
	class InputCommand;
}
class Player;
class BossEnemy;
class CameraController;
class TitleUIManager;
class PlayUIManager;
class GameOverUIManager;
class ClearUIManager;
class PauseUIManager;
class StageManager;
class EnterMovieUIManager;
class OptionUIManager;
class ScreenFadeUIManager;

/// <summary>
/// タイトルやプレイなど、ゲームのフェーズの切り替えを管理するクラス
/// </summary>
class GamePhaseManager : public GameEngine::GameObject {
public:
	/// <summary>
	/// ゲームで使う機能を受け取り、各フェーズを登録する
	/// </summary>
	/// <param name="inputCommand">入力コマンド</param>
	/// <param name="player">プレイヤー</param>
	/// <param name="bossEnemy">ボス</param>
	/// <param name="titleUIManager">タイトルのUI</param>
	/// <param name="playUIManager">プレイ中のUI</param>
	/// <param name="gameOverUIManager">ゲームオーバーのUI</param>
	/// <param name="clearUIManager">クリア画面のUI</param>
	/// <param name="pauseUIManager">ポーズ画面のUI</param>
	/// <param name="cameraController">カメラの管理機能</param>
	/// <param name="dissolve">画面遷移に使うディゾルブ</param>
	/// <param name="stageManager">ステージの管理機能</param>
	/// <param name="enterMovieUIManager">ボス登場ムービーのUI</param>
	/// <param name="optionUIManager">設定画面のUI</param>
	/// <param name="screenFadeUIManager">画面を覆うフェードのUI</param>
	GamePhaseManager(GameEngine::InputCommand* inputCommand, Player* player, BossEnemy* bossEnemy,
		TitleUIManager* titleUIManager, PlayUIManager* playUIManager, GameOverUIManager* gameOverUIManager, ClearUIManager* clearUIManager,
		PauseUIManager* pauseUIManager,CameraController* cameraController, GameEngine::Dissolve* dissolve, StageManager* stageManager,
		EnterMovieUIManager* enterMovieUIManager, OptionUIManager* optionUIManager, ScreenFadeUIManager* screenFadeUIManager);

	~GamePhaseManager() = default;

	/// <summary>
	/// タイトルのフェーズから開始する
	/// </summary>
	void Initialize() override;

	// 更新処理
	void Update() override;

private:

	// 各フェーズ
	StateMachine<ScenePhase, ScenePhaseBase> phases_;

	// シーン遷移に使用するポストエフェクトの変化
	GameEngine::Dissolve* dissolve_ = nullptr;
	float maxTime_ = 1.0f;
	float timer_ = 0.0f;
	bool isReset_ = false;
	bool isResetActive_ = false;

	// 共通データ
	PhaseCommonData commonData_;

	// 時間の管理
	TimeController timeController_;

	Player* player_ = nullptr;
	BossEnemy* bossEnemy_ = nullptr;
	PlayUIManager* playUIManager_ = nullptr;
	StageManager* stageManager_ = nullptr;
	ScreenFadeUIManager* screenFadeUIManager_ = nullptr;

private:

	/// <summary>
	/// リクエストされたフェーズに切り替える
	/// </summary>
	void ChangePhaseByRequest();

	/// <summary>
	/// シーンを正常な状態にリセットする
	/// </summary>
	void SceneReset();
};