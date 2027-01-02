#include "pch.h"
#include "GamePhaseManager.h"
#include "Application/Player/Player.h"
#include "Application/Enemy/BossEnemy.h"
#include "Application/UI/Managers/PlayUIManager.h"
#include "Application/Stage/StageManager.h"
#include "Application/UI/Managers/ScreenFadeUIManager.h"
#include "FpsCounter.h"
#include "EasingManager.h"
// 各フェーズ
#include "Phase/ScenePhase.h"

using namespace GameEngine;

GamePhaseManager::GamePhaseManager(GameEngine::InputCommand* inputCommand, Player* player, BossEnemy* bossEnemy,
	TitleUIManager* titleUIManager, PlayUIManager* playUIManager, GameOverUIManager* gameOverUIManager, ClearUIManager* clearUIManager,
	PauseUIManager* pauseUIManager,CameraController* cameraController, GameEngine::Dissolve* dissolve, StageManager* stageManager,
	EnterMovieUIManager* enterMovieUIManager, OptionUIManager* optionUIManager, ScreenFadeUIManager* screenFadeUIManager) {

	dissolve_ = dissolve;

	// 他のオブジェクトより先に更新されるよう、更新順を先頭にする
	SetUpdateOrder(0);

	commonData_.inputCommand = inputCommand;
	commonData_.timeController = &timeController_;

	// プレイヤーの攻撃時のヒットストップに使う
	player->SetTimeController(&timeController_);

	phases_.Register(ScenePhase::kTitle, std::make_unique<TitlePhase>(commonData_, cameraController, titleUIManager, player));
	phases_.Register(ScenePhase::kTutorial, std::make_unique<TutorialPhase>(commonData_, cameraController, player, bossEnemy, playUIManager, enterMovieUIManager));
	phases_.Register(ScenePhase::kPlay, std::make_unique<PlayPhase>(commonData_, player, bossEnemy, playUIManager, cameraController));
	phases_.Register(ScenePhase::kGameOver, std::make_unique<GameOverPhase>(commonData_, gameOverUIManager));
	phases_.Register(ScenePhase::kClearMovie, std::make_unique<ClearMoviePhase>(commonData_, player, bossEnemy, playUIManager, cameraController, screenFadeUIManager));
	phases_.Register(ScenePhase::kClear, std::make_unique<ClearPhase>(commonData_, clearUIManager));
	phases_.Register(ScenePhase::kPause, std::make_unique<PausePhase>(commonData_, pauseUIManager));
	phases_.Register(ScenePhase::kOption, std::make_unique<OptionPhase>(commonData_, optionUIManager, cameraController));

	player_ = player;
	bossEnemy_ = bossEnemy;
	playUIManager_ = playUIManager;
	stageManager_ = stageManager;
	screenFadeUIManager_ = screenFadeUIManager;
}

void GamePhaseManager::Initialize() {

	phases_.ChangeState(ScenePhase::kTitle, [this] {
		commonData_.currentPhase = ScenePhase::kTitle;
	});
}

void GamePhaseManager::Update() {

	// 時間の管理
	timeController_.Update();

	if (commonData_.requestPhase.has_value()) {

		// シーンの状態をリセット
		if (commonData_.resetScene) {
			isResetActive_ = true;
		} else {
			commonData_.resetScene = false;
			ChangePhaseByRequest();
		}

		// 画面が隠れている間にリセットが済んだら、フェーズを切り替える
		if (isReset_) {
			commonData_.resetScene = false;
			ChangePhaseByRequest();
		}
	}

	if (isResetActive_) {
		timer_ += FpsCounter::GetDeltaTime() / maxTime_;

		// 前半で画面を覆い、後半で晴らす
		float t = 0.0f;
		if (timer_ <= 0.5f) {
			float localT = timer_ / 0.5f;
			t = Lerp(0.0f, 1.0f, localT);
		} else {
			float localT = (timer_ - 0.5f) / 0.5f;
			t = Lerp(1.0f, 0.0f, localT);
		}

		dissolve_->SetThreshold(t);

		// 半分を超えたらリセット
		if (timer_ >= 0.5f) {
			if (!isReset_) {
				// リセット
				SceneReset();
				isReset_ = true;
			}
		}

		if (timer_ >= 1.0f) {
			isReset_ = false;
			isResetActive_ = false;
			timer_ = 0.0f;
			dissolve_->SetThreshold(0.0f);
		}
	}

	// 更新処理
	phases_.Update();
}

void GamePhaseManager::ChangePhaseByRequest() {
	if (!commonData_.requestPhase.has_value()) { return; }

	// 各フェーズのExitはリクエスト先を見て処理を変えるので、リクエストはExitの後に空にする
	const ScenePhase next = commonData_.requestPhase.value();
	phases_.ChangeState(next, [this, next] {
		// 現在のフェーズを前のフェーズとして保存
		commonData_.SetPrePhase();
		// 現在のフェーズを変更
		commonData_.currentPhase = next;
		commonData_.requestPhase = std::nullopt;
	});
}

void GamePhaseManager::SceneReset() {
	// 初期化
	player_->Initialize();
	bossEnemy_->Initialize();
	playUIManager_->Initialize();
	stageManager_->Reset();
	screenFadeUIManager_->Initialize();
}
