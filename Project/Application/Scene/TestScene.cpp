#include "pch.h"
#include "TestScene.h"
#include "ImguiManager.h"
#include "PostProcess/PostEffectData.h"
#include "RandomGenerator.h"
#include "FPSCounter.h"
#include "ScreenSize.h"
#include "Application/CollisionConfig.h"
#include "Application/Demo/IceDemo.h"
#include "Application/Demo/FructureDemo.h"
#include "Application/Demo/PBRDemo.h"
using namespace GameEngine;

TestScene::~TestScene() {}

TestScene::TestScene(const SceneContext& context)
	: SceneBase(context) {

    // 決定ボタンコマンドを追加
	GetInputCommand()->RegisterCommand("Decision", { KeyBinding{ DIK_SPACE, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_X, PressType::kTrigger } });
	GetInputCommand()->RegisterCommand("MoveUp", { KeyBinding{ DIK_F }});
	GetInputCommand()->RegisterCommand("MoveDown", { KeyBinding{ DIK_G }});
	GetInputCommand()->RegisterCommand("MoveLeft", { KeyBinding{ DIK_A },PadStickBinding{ PadSide::kLeft, {-1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_LEFT } });
	GetInputCommand()->RegisterCommand("MoveRight", { KeyBinding{ DIK_D },PadStickBinding{ PadSide::kLeft, {1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_RIGHT } });
	GetInputCommand()->RegisterCommand("MoveForward", { KeyBinding{ DIK_W },PadStickBinding{ PadSide::kLeft, {0.0f,1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP } });
	GetInputCommand()->RegisterCommand("MoveBack", { KeyBinding{ DIK_S },PadStickBinding{ PadSide::kLeft, {0.0f,-1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN } });
	// 破壊オブジェクトを元の姿へ戻す
	GetInputCommand()->RegisterCommand("Reassemble", { KeyBinding{ DIK_R, PressType::kTrigger } });

	// メインカメラの初期化
	mainCamera_ = std::make_unique<Camera>();
	mainCamera_->Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,1.0f,-15.0f} }, kRenderWidth, kRenderHeight);
	mainCamera_->Update();

	// 背景画像を設定
	uint32_t skyboxGH = GetTextureManager()->GetHandleByName("grasslands_sunset_1k.dds");
	GetRenderQueue()->SetSkyboxTexture(skyboxGH);

	// プレイヤーモデルを生成
	model_ = GetModelManager()->GetNameByModel("walk.gltf");
	model_->SetDefaultIsEnableLight(true);
	model_->SetDefaultColor({ 1.0f,1.0f,1.0f,1.0f });
	world_.Initialize({ {2.0f,2.0f,2.0f},{0.0f,0.0f,0.0f},{2.0f,-1.0f,0.0f} });

	// アニメーションデータを取得する
	walkAnimationData_ = GetAnimationManager()->GetNameByAnimations("Walk");
	// アニメーションの再生を管理する
	walkAnimator_ = std::make_unique<Animator>();
	walkAnimator_->Initialize(model_, &walkAnimationData_["Armature|mixamo.com|Layer0"]);

	// 地面
	terrainModel_ = GetModelManager()->GetNameByModel("terrain.obj");
	terrainModel_->SetDefaultIsEnableLight(true);
	terrainModel_->SetDefaultColor({ 1.0f,1.0f,1.0f,1.0f });
	uint32_t grassGH = GetTextureManager()->GetHandleByName("grass.png");
	terrainModel_->SetDefaultTextureHandle(grassGH);
	terrainWorld_.Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,-4.0f,0.0f} });

	uint32_t normalGH = GetTextureManager()->GetHandleByName("testNormal_nrm.png");
	terrainModel_->SetDefaultNormalTexture(normalGH);

	// エフェクト用モデル
	//auto* effectModel = GetModelManager()->GetNameByModel("plane.obj");
	//effectModel->SetDefaultIsEnableLight(false);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("DemoParticle", 64, GetTextureManager(), effectModel);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("Demo2Particle", 64, GetTextureManager(), effectModel);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("Demo3Particle", 64, GetTextureManager(), effectModel);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerHitRingParticle", 8, GetTextureManager(), effectModel);
	// オブジェクトのテスト
	//auto* testModel = GetModelManager()->GetNameByModel("sphereShade.obj");
	//GetGameObjectManager()->AddObject<Test>(testModel);

	// エフェクト用モデル
	effectModel_ = GetModelManager()->GetNameByModel("plane.obj");
	effectModel_->SetDefaultIsEnableLight(false);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("HitAfterEffect", 32, GetTextureManager(), effectModel_, &GetRenderQueue()->GetMainCamera());
	//gpuParticle_ = GetGameObjectManager()->AddObject<ParticleBehaviorGPU>("GpuParticle", 1024, effectModel_);

	//GetGameObjectManager()->AddObject<ParticleBehavior>("BossHitStarParticle", 8, GetTextureManager(), effectModel_);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("BossHitLineParticle", 32, GetTextureManager(), effectModel_);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("BossHitParticle", 32, GetTextureManager(), effectModel_);
	 
	GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerDownAttackParticle", 128, GetTextureManager(), effectModel_);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerDownTrailParticle", 128, GetTextureManager(), effectModel_);
	 
	//GetGameObjectManager()->AddObject<ParticleBehavior>("tParticle", 128, GetTextureManager(), effectModel_);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerHitLineParticle", 32, GetTextureManager(), effectModel_);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerHitBoxParticle", 32, GetTextureManager(), effectModel_);

	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerMoveParticle", 32, GetTextureManager(), effectModel_);
	
	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerHitParticle", 32, GetTextureManager(), effectModel_);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerHitRingParticle", 32, GetTextureManager(), effectModel_);

	// ボスのラッシュ演出
	auto* waModel = GetModelManager()->GetNameByModel("rushWave.obj");
	waModel->SetDefaultIsEnableLight(false);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerLandingEffect", 32, GetTextureManager(), waModel);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerChargeParticle", 32, GetTextureManager(), waModel);

	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerRushWaveParticle", 32, GetTextureManager(), waModel);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerRushTipWaveParticle", 32, GetTextureManager(), waModel);
	//GetGameObjectManager()->AddObject<ParticleBehavior>("PlayerRushTrailParticle", 32, GetTextureManager(), effectModel_);

	// 中ポリゴン氷
	iceMiddleModel_ = GetModelManager()->GetNameByModel("ice_middlePolygon.gltf");
	iceMiddleModel_->SetDefaultIsEnableLight(true);
	iceMiddleModel_->SetDefaultColor({ 1.0f,1.0f,1.0f,0.9f });
	iceMiddleModel_->SetDefaultIOR(kIceIor);
	iceMiddleWorld_.Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,2.0f,0.0f} });

	// キューブ氷
	iceCubeModel_ = GetModelManager()->GetNameByModel("cube.obj");
	iceCubeModel_->SetDefaultIsEnableLight(true);
	iceCubeModel_->SetDefaultColor({ 1.0f,1.0f,1.0f,0.9f });
	iceCubeModel_->SetDefaultIOR(kIceIor);
	iceCubeWorld_.Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{8.0f,2.0f,0.0f} });

	// 破片のテスト
	testModel_ = GetModelManager()->GetNameByModel("test.gltf");

	// 1つに集約していない破片
	noFractureModel_ = GetModelManager()->GetNameByModel("NoCellTestFracture.gltf");
	noFractureWorld_.transform_.translate.x = 3.0f;
	noFractureWorld_.UpdateTransformMatrix();

	// 色調補正
	//auto* colorGrading = GetPostEffectManager()->GetPostEffect<ColorGrading>("ColorGradingPass");
	//colorGrading->SetEnableGrayscale(true);

	// 氷のデモ
	GetGameObjectManager()->AddObject<IceDemo>("IceDemo", iceMiddleModel_);

	// 破片のデモ
	//GetGameObjectManager()->AddObject<FructureDemo>("FructureDemo", GetInputCommand(), testModel_);

	// PBRのデモ
	auto* sphereModel = GetModelManager()->GetNameByModel("sphereShade.obj");
	GetGameObjectManager()->AddObject<PBRDemo>(sphereModel);

	text_ = std::make_unique<Text>(GetFontManager()->GetFont("Gisshiri"), "馬力強い馬にマタガーリ");
}

void TestScene::Initialize() {

}

void TestScene::Update() {

	if (GetInputCommand()->IsCommandActive("Decision")) { 
		//Finish();
		//auto* colorGrading = GetPostEffectManager()->GetPostEffect<ColorGrading>("ColorGradingPass");
		//colorGrading->SetEnableGrayscale(false);
	}

	// カメラの更新処理
	mainCamera_->Update();

	world_.UpdateTransformMatrix();

	// アニメーションの更新処理
	walkAnimator_->ComputeUpdate();

	text_->Update();

	DebugUpdate();
}

void TestScene::DebugUpdate() {
#ifdef USE_IMGUI
	auto* light = GetRenderQueue()->GetLightManager();

	ImGui::Begin("test");

	ImGui::DragFloat3("PlayerPos", &world_.transform_.translate.x, 0.1f);
	ImGui::DragFloat3("PlayerScale", &world_.transform_.scale.x, 0.1f);
	ImGui::ColorEdit4("PlayerColor", &playerColor_.x);

	ImGui::DragFloat3("lightDir", &dir_.x, 0.1f);
	ImGui::DragFloat("lightIntensity", &intensity_, 0.1f);
	ImGui::ColorEdit4("lightColor", &lightColor_.x);

	ImGui::DragFloat2("tPos", &text_->position_.x, 0.1f);
	ImGui::DragFloat2("tScale", &text_->scale_.x, 0.1f);
	ImGui::DragFloat("tRot", &text_->rotate_, 0.1f);
	ImGui::DragFloat2("tAnchor", &text_->anchorPoint_.x, 0.1f);
	ImGui::ColorEdit4("tColor", &text_->color_.x);

	dir_.Normalize();

	light->SetDirectionalDirction(dir_);
	light->SetDirectionalIntensity(intensity_);
	light->SetDirectionalColor(lightColor_);
	world_.UpdateTransformMatrix();
	model_->SetDefaultColor(playerColor_);
	ImGui::End();


	//ImGui::Begin("IceMaterial");
	//ImGui::ColorEdit4("IceColor", &iceMaterial_.materialData_->color.x);
	//ImGui::DragFloat("IceRoughness", &iceMaterial_.materialData_->roughness, 0.01f, 0.0f, 1.0f);
	//ImGui::DragFloat("IceIor", &iceMaterial_.materialData_->ior, 0.01f);
	//
	//ImGui::Separator();
	//
	//ImGui::DragFloat("IceChipScale", &iceMaterial_.materialData_->chipScale, 0.01f);
	//ImGui::DragFloat("IceChipStrength", &iceMaterial_.materialData_->chipStrength, 0.01f, 0.0f, 1.0f);
	//ImGui::DragFloat("IceEdgeWidth", &iceMaterial_.materialData_->edgeWidth, 0.01f);
	//ImGui::DragFloat("IceEdgeStrength", &iceMaterial_.materialData_->edgeStrength, 0.01f, 0.0f, 1.0f);
	//ImGui::DragFloat("IceMicroScale", &iceMaterial_.materialData_->microScale, 0.01f);
	//ImGui::DragFloat("IceMicroStrength", &iceMaterial_.materialData_->microStrength, 0.01f);
	//ImGui::DragFloat("IceDissolveThreshold", &iceMaterial_.materialData_->dissolveThreshold, 0.01f,0.0f,1.0f);
	//
	//ImGui::Separator();
	//
	//ImGui::DragFloat("bubbleScale", &iceMaterial_.materialData_->bubbleScale, 0.01f, 0.0f, 1.0f);
	//ImGui::DragFloat("bubbleMaxDepth", &iceMaterial_.materialData_->bubbleMaxDepth, 0.01f, 0.0f,10.0f);
	//ImGui::DragFloat("bubbleDensity", &iceMaterial_.materialData_->bubbleDensity, 0.01f, 0.0f, 1.0f);
	//ImGui::DragFloat("bubbleJitter", &iceMaterial_.materialData_->bubbleJitter, 0.01f, 0.0f, 1.0f);
	//ImGui::DragFloat("bubbleHighlight", &iceMaterial_.materialData_->bubbleHighlight, 0.01f, 0.0f, 1.0f);
	//ImGui::End();
#endif
}

void TestScene::Draw() {

	// 描画に使用するカメラを設定
	GetRenderQueue()->SetCamera(mainCamera_.get());

	// 地面を描画
	GetRenderQueue()->SubmitRaytracingModel(terrainModel_, terrainWorld_);

	//GetRenderQueue()->SubmitText(text_.get());

	// 破片を1つに集約していない
	//GetRenderQueue()->SubmitModel(noFractureModel_, noFractureWorld_);

	// アニメーションモデル
	//GetRenderQueue()->SubmitRaytracingModel(model_, world_);
}
