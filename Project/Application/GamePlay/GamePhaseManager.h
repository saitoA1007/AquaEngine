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
	GamePhaseManager(GameEngine::InputCommand* inputCommand, Player* player, BossEnemy* bossEnemy,
		TitleUIManager* titleUIManager, PlayUIManager* playUIManager, GameOverUIManager* gameOverUIManager, ClearUIManager* clearUIManager,
		PauseUIManager* pauseUIManager,CameraController* cameraController, GameEngine::Dissolve* dissolve, StageManager* stageManager,
		EnterMovieUIManager* enterMovieUIManager, OptionUIManager* optionUIManager, ScreenFadeUIManager* screenFadeUIManager);
	~GamePhaseManager() = default;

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