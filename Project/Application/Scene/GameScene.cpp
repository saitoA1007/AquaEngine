#include "pch.h"
#include "GameScene.h"
#include "ImguiManager.h"
using namespace GameEngine;

#include "PostProcess/PostEffectData.h"

#include "Application/Player/Player.h"
#include "Application/Player/PlayerEffectManager.h"

#include "Application/Stage/StageManager.h"
#include "Application/Stage/BgIceRock.h"

#include "Application/Enemy/BossEnemy.h"
#include "Application/Enemy/BossRangedAttackManager.h"

#include "Application/GamePlay/GamePhaseManager.h"

#include "Application/UI/Managers/TitleUIManager.h"
#include "Application/UI/Managers/PlayUIManager.h"
#include "Application/UI/Managers/GameOverUIManager.h"
#include "Application/UI/Managers/ClearUIManager.h"
#include "Application/UI/Managers/PauseUIManager.h"
#include "Application/UI/Managers/EnterMovieUIManager.h"
#include "Application/UI/Managers/OptionUIManager.h"
#include "Application/UI/Managers/ScreenFadeUIManager.h"
#include "AudioManager.h"

GameScene::~GameScene() {
}

GameScene::GameScene(const SceneContext& context)
	: SceneBase(context) {
	// 入力コマンド設定s
	InputRegisterCommand();

	// 音量グループを登録
	AudioManager::GetInstance().RegisterGroup("BGM");
	AudioManager::GetInstance().RegisterGroup("SE");

	// 背景を設定
	uint32_t skyboxGH = GetTextureManager()->GetHandleByName("starrySky.dds");
	GetRenderQueue()->SetSkyboxTexture(skyboxGH);

	// メインカメラの初期化
	mainCamera_ = std::make_unique<Camera>();
	mainCamera_->Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-10.0f} }, 1280, 720);
	// 描画に使用するカメラを設定
	GetRenderQueue()->SetCamera(mainCamera_.get());

	// プレイヤーエフェクト管理
	auto* playerEffectManager = GetGameObjectManager()->AddObject<PlayerEffectManager>(GetGameObjectManager(), GetModelManager(), GetTextureManager(), GetEffectsManager());

	// プレイヤー
	auto* playerModel = GetModelManager()->GetNameByModel("PlayerRush.gltf");
	playerModel->SetDefaultIsEnableLight(true);
	auto player = GetGameObjectManager()->AddObject<Player>(GetInputCommand(), playerModel, GetAnimationManager(), playerEffectManager);

	// 敵の遠距離攻撃管理
	auto* iceFallModel = GetModelManager()->GetNameByModel("iceFall.obj");
	auto* iceFallFractureModel = GetModelManager()->GetNameByModel("iceFallFracture.gltf");
	auto* windModel = GetModelManager()->GetNameByModel("wind.obj");
	windModel->SetDefaultColor({ 1.0f,1.0f,1.0f,1.0f });
	auto* rushModel = GetModelManager()->GetNameByModel("rushWave.obj");
	rushModel->SetDefaultIsEnableLight(false);
	// 氷柱の中に入れる回復用のハート
	auto* heartModel = GetModelManager()->GetNameByModel("heart.gltf");
	heartModel->SetDefaultIsEnableLight(true);
	auto* bossRangedAttackManager = GetGameObjectManager()->AddObject<BossRangedAttackManager>(GetGameObjectManager(), iceFallModel, iceFallFractureModel,
		GetTextureManager(), windModel, rushModel, heartModel);
	// プレイヤーのHpが減っている時にハートを入れる
	bossRangedAttackManager->SetPlayer(player);

	// 敵
	auto* enemyModel = GetModelManager()->GetNameByModel("BossBird.gltf");
	enemyModel->SetDefaultIsEnableLight(true);
	auto* eggModel = GetModelManager()->GetNameByModel("BossEgg.obj");
	auto bossEnemy = GetGameObjectManager()->AddObject<BossEnemy>(enemyModel, eggModel, player->GetWorldTransform(), GetAnimationManager(), bossRangedAttackManager);
	bossEnemy->SetPlayer(player);

	// カメラ操作
	cameraController_ = GetGameObjectManager()->AddObject<CameraController>(GetInputCommand(), &bossEnemy->GetWorldTransform(), &player->GetWorldTransform());
	player->SetCamera(cameraController_);

	// ステージ
	auto* stageManager = GetGameObjectManager()->AddObject<StageManager>(GetGameObjectManager(), GetModelManager(), GetTextureManager(), cameraController_);

	// 仮の背景の氷オブジェクト。後でオブジェクト設置エディターでマテリアルを変更出来るようにしておく。
	auto* bgIceRockModel = GetModelManager()->GetNameByModel("BGIceRock.obj");
	GetGameObjectManager()->AddObject<BgIceRock>(bgIceRockModel);

	// ステージに降っている雪を描画
	auto* planeModel = GetModelManager()->GetNameByModel("plane.obj");
	planeModel->SetDefaultIsEnableLight(false);
	GetGameObjectManager()->AddObject<ParticleBehavior>("BgSnowParticle", 64, GetTextureManager(), planeModel);
	// 床の近くを流れる吹雪
	auto* crossPlaneModel = GetModelManager()->GetNameByModel("crossPlane.gltf");
	GetGameObjectManager()->AddObject<ParticleBehavior>("BgDriftSnowParticle", 160, GetTextureManager(), planeModel);

	// タイトル中のUI
	auto* titleUIManager = GetGameObjectManager()->AddObject<TitleUIManager>(GetTextureManager(), GetFontManager());
	// プレイ中のUI
	auto* playUIManager = GetGameObjectManager()->AddObject<PlayUIManager>(GetTextureManager(), planeModel);
	// ゲームオーバーのUI
	auto* gameOverUIManager = GetGameObjectManager()->AddObject<GameOverUIManager>(GetTextureManager());
	// クリアのUI
	auto* clearUIManager = GetGameObjectManager()->AddObject<ClearUIManager>(GetTextureManager());
	// ポーズのUI
	auto* pauseUIManager = GetGameObjectManager()->AddObject<PauseUIManager>(GetTextureManager(), GetFontManager());
	// 入りのムービーのUI
	auto* enterMovieUIManager = GetGameObjectManager()->AddObject<EnterMovieUIManager>(GetFontManager(), GetTextureManager());
	// オプションのUI
	auto* optionUIManager = GetGameObjectManager()->AddObject<OptionUIManager>(GetTextureManager(), GetFontManager());
	// 画面遷移用の白いスプライト
	auto* screenFadeUIManager = GetGameObjectManager()->AddObject<ScreenFadeUIManager>();

	// 遷移する用のテクスチャを設定
	Dissolve* dissolve = GetPostEffectManager()->GetPostEffect<Dissolve>("Dissolve");
	dissolve->SetNoiseTextureIndex(GetTextureManager()->GetHandleByName("noise0.png"));

	// シーンフェーズを管理
	GetGameObjectManager()->AddObject<GamePhaseManager>(GetInputCommand(), player, bossEnemy, titleUIManager, playUIManager, gameOverUIManager, clearUIManager,
		pauseUIManager, cameraController_, dissolve, stageManager, enterMovieUIManager, optionUIManager, screenFadeUIManager);

	// ライトを設定
	auto* light = GetRenderQueue()->GetLightManager();
	light->directionalLight_->directionalLightData_.intensity = 0.9f;
}

void GameScene::Initialize() {

	
}

void GameScene::Update() {

	// カメラの更新処理
	//mainCamera_->Update();

	mainCamera_->SetCamera(cameraController_->GetCamera());
#ifdef USE_IMGUI
	auto* light =  GetRenderQueue()->GetLightManager();

	ImGui::Begin("test");
	ImGui::DragFloat("LightIntensity", &light->directionalLight_->directionalLightData_.intensity, 0.01f);
	ImGui::ColorEdit3("LightIntensity", &light->directionalLight_->directionalLightData_.color.x);
	ImGui::DragFloat3("LightDir", &light->directionalLight_->directionalLightData_.direction.x,0.1f);
	light->directionalLight_->directionalLightData_.direction.Normalize();
	ImGui::End();
#endif
}

void GameScene::Draw() {
	
}

void GameScene::InputRegisterCommand() {

	// 決定ボタン
	GetInputCommand()->RegisterCommand("PauseAction", { KeyBinding{ DIK_M, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_START, PressType::kTrigger } });
	GetInputCommand()->RegisterCommand("Decision", { KeyBinding{ DIK_SPACE, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_A, PressType::kTrigger } });
	// 入りのムービーを飛ばす
	GetInputCommand()->RegisterCommand("SkipMovie", { KeyBinding{ DIK_SPACE, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_A, PressType::kTrigger } });
	GetInputCommand()->RegisterCommand("SelectUp", { KeyBinding{ DIK_W, PressType::kTrigger },PadStickBinding{ PadSide::kLeft, {0.0f,1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP, PressType::kTrigger } });
	GetInputCommand()->RegisterCommand("SelectDown", { KeyBinding{ DIK_S, PressType::kTrigger },PadStickBinding{ PadSide::kLeft, {0.0f,-1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN, PressType::kTrigger } });

	// オプション
	GetInputCommand()->RegisterCommand("OptionOpen", { KeyBinding{ DIK_TAB, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_BACK, PressType::kTrigger } });
	GetInputCommand()->RegisterCommand("Cancel", { KeyBinding{ DIK_BACK, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_B, PressType::kTrigger } });
	// オプションの項目操作
	GetInputCommand()->RegisterCommand("OptionUp", { KeyBinding{ DIK_W },KeyBinding{ DIK_UP },PadStickBinding{ PadSide::kLeft, {0.0f,1.0f}, 0.5f }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP } });
	GetInputCommand()->RegisterCommand("OptionDown", { KeyBinding{ DIK_S },KeyBinding{ DIK_DOWN },PadStickBinding{ PadSide::kLeft, {0.0f,-1.0f}, 0.5f }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN } });
	GetInputCommand()->RegisterCommand("OptionLeft", { KeyBinding{ DIK_A },KeyBinding{ DIK_LEFT },PadStickBinding{ PadSide::kLeft, {-1.0f,0.0f}, 0.5f }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_LEFT } });
	GetInputCommand()->RegisterCommand("OptionRight", { KeyBinding{ DIK_D },KeyBinding{ DIK_RIGHT },PadStickBinding{ PadSide::kLeft, {1.0f,0.0f}, 0.5f }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_RIGHT } });

	// 移動の入力コマンドを登録する
	GetInputCommand()->RegisterCommand("MoveUp", { KeyBinding{ DIK_W },PadStickBinding{ PadSide::kLeft, {0.0f,1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP } });
	GetInputCommand()->RegisterCommand("MoveDown", { KeyBinding{ DIK_S },PadStickBinding{ PadSide::kLeft, {0.0f,-1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN } });
	GetInputCommand()->RegisterCommand("MoveLeft", { KeyBinding{ DIK_A },PadStickBinding{ PadSide::kLeft, {-1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_LEFT } });
	GetInputCommand()->RegisterCommand("MoveRight", { KeyBinding{ DIK_D },PadStickBinding{ PadSide::kLeft, {1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_RIGHT } });
	// ジャンプコマンドを登録する
	GetInputCommand()->RegisterCommand("Jump", { KeyBinding{ DIK_SPACE, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_A, PressType::kTrigger } });

	// カメラ操作のコマンドを登録する
	GetInputCommand()->RegisterCommand("CameraMoveLeft", { KeyBinding{ DIK_LEFT },PadStickBinding{ PadSide::kRight, {-1.0f,0.0f} } });
	GetInputCommand()->RegisterCommand("CameraMoveRight", { KeyBinding{ DIK_RIGHT },PadStickBinding{ PadSide::kRight, {1.0f,0.0f} } });
	GetInputCommand()->RegisterCommand("CameraMoveUp", { KeyBinding{ DIK_UP },PadStickBinding{ PadSide::kRight, {0.0f,1.0f} } });
	GetInputCommand()->RegisterCommand("CameraMoveDown", { KeyBinding{ DIK_DOWN },PadStickBinding{ PadSide::kRight, {0.0f,-1.0f} } });
	// ロックオン
	GetInputCommand()->RegisterCommand("CameraLockOn", { KeyBinding{ DIK_L, PressType::kTrigger },PadTriggerBinding{ PadSide::kRight, PressType::kTrigger },PadTriggerBinding{ PadSide::kLeft, PressType::kTrigger } });

	// AttackDownコマンド
	GetInputCommand()->RegisterCommand("AttackDown", { MouseBinding{ 1, PressType::kTrigger }, PadButtonBinding{ XINPUT_GAMEPAD_X, PressType::kTrigger } });
	// RushChargeコマンド
	GetInputCommand()->RegisterCommand("RushCharge", { MouseBinding{ 1, PressType::kTrigger }, PadButtonBinding{ XINPUT_GAMEPAD_X, PressType::kTrigger } });
	// RushStartコマンド
	GetInputCommand()->RegisterCommand("RushStart", { MouseBinding{ 1, PressType::kRelease }, PadButtonBinding{ XINPUT_GAMEPAD_X, PressType::kRelease } });
}