#include "pch.h"
#include "IceDemoScene.h"
#include "ImguiManager.h"
#include "PostProcess/PostEffectData.h"
#include "FPSCounter.h"
#include "ParticleBehavior.h"
#include "Application/Demo/IceDemo.h"
#include "Application/Demo/FructureDemo.h"
#include "Application/Demo/Test.h"
#include "Application/Demo/TestFructure.h"
#include <algorithm>
#include <cmath>
using namespace GameEngine;

namespace {
	// 比較サンプルの配置
	constexpr float kSlabHalfSize = 0.4f;   // 板の正面の半分の大きさ
	constexpr float kPairOffset = 0.475f;   // 1組の中で、中心から左右の板までの距離
	constexpr float kPairSpacing = 2.2f;    // 組同士の間隔
	constexpr float kSampleHeight = 1.5f;   // 板の高さ
	constexpr float kCameraDistance = 14.5f; // 板の手前の面からカメラまでの距離
	constexpr float kWallDistance = 14.0f;  // 板の手前の面から奥の壁までの距離

	// コースティクスの負荷の計測
	constexpr float kCausticIceSpacing = 1.5f;  // 氷の間隔
	constexpr float kCausticIceHeight = 1.6f;   // 氷の中心の高さ
	constexpr float kCausticIceRadius = 0.45f;  // 球の半径
	constexpr float kCausticCubeHalf = 0.35f;   // 立方体の半分の大きさ
	constexpr float kCausticFloorHalf = 10.0f;  // 床の半分の大きさ
	const Vector3 kCausticCameraOffset = { 0.0f,10.0f,-12.0f }; // 原点からカメラまで
	constexpr float kCausticCameraPitch = 0.7f; // カメラの見下ろす角度

	// 表示するデモの名前。DemoViewの順
	const char* const kViewNames[] = { "Fracture demo", "Absorption sample", "Caustics load" };
}

IceDemoScene::~IceDemoScene() {}

IceDemoScene::IceDemoScene() {

	// 操作方法を登録
	inputCommand_->RegisterCommand("MoveLeft", { KeyBinding{ DIK_A },PadStickBinding{ PadSide::kLeft, {-1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_LEFT } });
	inputCommand_->RegisterCommand("MoveRight", { KeyBinding{ DIK_D },PadStickBinding{ PadSide::kLeft, {1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_RIGHT } });
	inputCommand_->RegisterCommand("MoveForward", { KeyBinding{ DIK_W },PadStickBinding{ PadSide::kLeft, {0.0f,1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP } });
	inputCommand_->RegisterCommand("MoveBack", { KeyBinding{ DIK_S },PadStickBinding{ PadSide::kLeft, {0.0f,-1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN } });
	inputCommand_->RegisterCommand("Reassemble", { KeyBinding{ DIK_R, PressType::kTrigger } });

	// メインカメラの初期化
	mainCamera_ = std::make_unique<Camera>();
	mainCamera_->Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,1.0f,-15.0f} }, 1280, 720);
	mainCamera_->Update();

	debugParame_.Register("EaseCurve", easeCurve_);
	debugParame_.Register("MaxTime", maxTime_, 1);
	debugParame_.Apply();

	// 背景画像を設定
	uint32_t skyboxGH = textureManager_->GetHandleByName("grasslands_sunset_1k.dds");
	renderQueue_->SetSkyboxTexture(skyboxGH);

	// 破片のテスト
	auto* testModel_ = modelManager_->GetNameByModel("test.gltf");
	// 破片のデモ
	gameObjectManager_->AddObject<FructureDemo>("FructureDemo", inputCommand_, testModel_);

	// 吸収の計算方法を比べるサンプル
	BuildAbsorptionSample();

	// コースティクスの負荷を測るサンプル
	BuildCausticLoadSample();
}

void IceDemoScene::BuildAbsorptionSample() {
	Model* cubeModel = modelManager_->GetNameByModel("cube.obj");

	// 奥の壁。ライティングせず一様な白にして、氷を通った光の色だけが分かるようにする
	{
		auto wall = std::make_unique<ModelComponent>(cubeModel);
		wall->worldTransform_.Initialize({ {16.0f,7.0f,0.1f},{0.0f,0.0f,0.0f},
			{kSampleOrigin_.x, kSampleOrigin_.y + kSampleHeight, kSampleOrigin_.z + kWallDistance} });
		wall->materialData_->color = { 1.0f,1.0f,1.0f,1.0f };
		wall->materialData_->enableLighting = 0;
		wall->Update();
		sampleObjects_.push_back(std::move(wall));
	}

	// 厚さごとに、左にスペクトル、右に旧RGBの板を並べる
	const float firstX = -kPairSpacing * 0.5f * static_cast<float>(kSampleThicknesses_.size() - 1);
	for (size_t i = 0; i < kSampleThicknesses_.size(); ++i) {
		const float pairX = kSampleOrigin_.x + firstX + kPairSpacing * static_cast<float>(i);
		const float y = kSampleOrigin_.y + kSampleHeight;
		AddSampleSlab({ pairX - kPairOffset, y, kSampleOrigin_.z }, kSampleThicknesses_[i], false);
		AddSampleSlab({ pairX + kPairOffset, y, kSampleOrigin_.z }, kSampleThicknesses_[i], true);
	}
	ApplySampleAbsorptionMode();
}

void IceDemoScene::AddSampleSlab(const Vector3& frontCenter, float thickness, bool legacyRgb) {
	Model* cubeModel = modelManager_->GetNameByModel("cube.obj");

	// 色を付けず、吸収による色だけが見えるようにする。
	auto iceMaterial = std::make_unique<IceMaterial>();
	auto* data = iceMaterial->materialData_;
	data->color = { 1.0f,1.0f,1.0f,1.0f };
	data->roughness = 0.0f;
	data->dissolveThreshold = 0.0f;
	data->bubbleMaxDepth = 0.0f;
	data->rimIntensity = 0.0f;

	// カメラから見て真っすぐ奥へ伸ばし、視線が側面から抜けずに厚さの分だけ氷の中を通るようにする
	const Vector3 camera = GetSampleCameraPosition();
	float dx = frontCenter.x - camera.x;
	float dz = frontCenter.z - camera.z;
	const float length = std::sqrt(dx * dx + dz * dz);
	dx /= length;
	dz /= length;
	const float yaw = std::atan2(dx, dz);
	const float half = thickness * 0.5f;
	const Vector3 center = { frontCenter.x + dx * half, frontCenter.y, frontCenter.z + dz * half };

	auto slab = std::make_unique<ModelComponent>(cubeModel);
	slab->worldTransform_.Initialize({ {kSlabHalfSize,kSlabHalfSize,half},{0.0f,yaw,0.0f},center });

	// 氷のマテリアルとヒットグループを使い、影レイでも氷として扱う
	const size_t meshCount = cubeModel->GetMeshes().size();
	for (size_t m = 0; m < meshCount; ++m) {
		const uint32_t index = static_cast<uint32_t>(m);
		slab->SetBufferMaterial(0, iceMaterial->GetMaterialSrvIndex(), index);
		slab->SetHitGroup(1, index);
		slab->SetInstanceMask(static_cast<uint32_t>(RayInstanceMask::kRayMaskIce), index);
	}
	slab->Update();

	sampleObjects_.push_back(std::move(slab));
	sampleIceMaterials_.push_back(std::move(iceMaterial));
	sampleIsLegacy_.push_back(legacyRgb);
}

void IceDemoScene::ApplySampleAbsorptionMode() {
	for (size_t i = 0; i < sampleIceMaterials_.size(); ++i) {
		const bool legacy = compareLegacy_ && sampleIsLegacy_[i];
		sampleIceMaterials_[i]->materialData_->legacyRgbAbsorption = legacy ? 1u : 0u;
	}
}

Vector3 IceDemoScene::GetSampleCameraPosition() const {
	return { kSampleOrigin_.x, kSampleOrigin_.y + kSampleHeight, kSampleOrigin_.z - kCameraDistance };
}

void IceDemoScene::BuildCausticLoadSample() {
	Model* cubeModel = modelManager_->GetNameByModel("cube.obj");
	Model* sphereModel = modelManager_->GetNameByModel("sphereShade.obj");

	// 光が集まる先の白い床
	causticFloor_ = std::make_unique<ModelComponent>(cubeModel);
	causticFloor_->worldTransform_.Initialize({ {kCausticFloorHalf,0.1f,kCausticFloorHalf},{0.0f,0.0f,0.0f},
		{kCausticOrigin_.x, kCausticOrigin_.y - 0.1f, kCausticOrigin_.z} });
	causticFloor_->materialData_->color = { 0.9f,0.9f,0.9f,1.0f };
	causticFloor_->Update();

	// 澄んだ氷にする。削れた凹凸と気泡は使わず、どの数でも同じ条件で比べられるようにする
	causticIceMaterial_ = std::make_unique<IceMaterial>();
	auto* data = causticIceMaterial_->materialData_;
	data->color = { 0.9f,0.96f,1.0f,1.0f };
	data->roughness = 0.05f;
	data->dissolveThreshold = 0.0f;
	data->bubbleMaxDepth = 0.0f;
	data->rimIntensity = 0.3f;

	// 氷のマテリアルとヒットグループを使い、影レイとフォトンで氷として扱う
	auto makeIce = [&](Model* model, const Vector3& scale, const Vector3& rotate, const Vector3& position) {
		auto ice = std::make_unique<ModelComponent>(model);
		ice->worldTransform_.Initialize({ scale, rotate, position });
		const size_t meshCount = model->GetMeshes().size();
		for (size_t m = 0; m < meshCount; ++m) {
			const uint32_t index = static_cast<uint32_t>(m);
			ice->SetBufferMaterial(0, causticIceMaterial_->GetMaterialSrvIndex(), index);
			ice->SetHitGroup(1, index);
			ice->SetInstanceMask(static_cast<uint32_t>(RayInstanceMask::kRayMaskIce), index);
		}
		ice->Update();
		return ice;
	};

	for (int i = 0; i < kMaxCausticIce; ++i) {
		const Vector3 position = GetCausticIcePosition(static_cast<size_t>(i));
		causticSpheres_.push_back(makeIce(sphereModel,
			{ kCausticIceRadius,kCausticIceRadius,kCausticIceRadius }, { 0.0f,0.0f,0.0f }, position));
		// 面ごとに光を曲げるよう、1つずつ向きを変えて傾ける
		const float yaw = 0.7f * static_cast<float>(i);
		causticCubes_.push_back(makeIce(cubeModel,
			{ kCausticCubeHalf,kCausticCubeHalf,kCausticCubeHalf }, { 0.6f,yaw,0.45f }, position));
	}
}

Vector3 IceDemoScene::GetCausticIcePosition(size_t index) const {
	// 格子の中心に近い順に並べた番号
	static const std::vector<int> order = [] {
		std::vector<int> cells(kMaxCausticIce);
		for (int i = 0; i < kMaxCausticIce; ++i) { cells[i] = i; }
		const float center = static_cast<float>(kCausticGridSize - 1) * 0.5f;
		auto distance = [center](int cell) {
			const float x = static_cast<float>(cell % kCausticGridSize) - center;
			const float z = static_cast<float>(cell / kCausticGridSize) - center;
			return x * x + z * z;
		};
		std::stable_sort(cells.begin(), cells.end(), [&](int a, int b) { return distance(a) < distance(b); });
		return cells;
	}();

	const int cell = order[index];
	const float center = static_cast<float>(kCausticGridSize - 1) * 0.5f;
	const float x = (static_cast<float>(cell % kCausticGridSize) - center) * kCausticIceSpacing;
	const float z = (static_cast<float>(cell / kCausticGridSize) - center) * kCausticIceSpacing;
	return { kCausticOrigin_.x + x, kCausticOrigin_.y + kCausticIceHeight, kCausticOrigin_.z + z };
}

void IceDemoScene::ApplyViewCameraAndLight() {
	auto* light = renderQueue_->GetLightManager();
	switch (view_) {
	case DemoView::kAbsorption:
		mainCamera_->transform_.translate = GetSampleCameraPosition();
		mainCamera_->transform_.rotate = { 0.0f,0.0f,0.0f };
		// 光が板の正面と平行になって影がちらつかないよう、カメラ側から照らす
		light->SetDirectionalDirction({ 0.0f,-0.6f,0.8f });
		break;
	case DemoView::kCausticLoad:
		mainCamera_->transform_.translate = kCausticOrigin_ + kCausticCameraOffset;
		mainCamera_->transform_.rotate = { kCausticCameraPitch,0.0f,0.0f };
		{
			// 少し斜めから照らし、影の中に集まった光が氷の真下から外れて見えるようにする
			Vector3 causticLightDir = { 0.25f,-1.0f,0.35f };
			causticLightDir.Normalize();
			light->SetDirectionalDirction(causticLightDir);
		}
		break;
	default:
		mainCamera_->transform_.translate = { 0.0f,1.0f,-15.0f };
		mainCamera_->transform_.rotate = { 0.0f,0.0f,0.0f };
		light->SetDirectionalDirction(dir_);
		break;
	}
	light->SetDirectionalIntensity(intensity_);
	light->SetDirectionalColor(lightColor_);
}

void IceDemoScene::Initialize() {

}

void IceDemoScene::Update() {
	debugParame_.ApplyIfDirty();

	timer_ += FpsCounter::GetDeltaTime() / maxTime_;

	//text_->color_.w = Lerp(0.0f, 1.0f, timer_, easeCurve_);

	if (timer_ >= 1.0f) {
		timer_ = 0.0f;
	}

	if (inputCommand_->IsCommandActive("Decision")) {
		//isFinished_ = true;
		//auto* colorGrading = postEffectManager_->GetPostEffect<ColorGrading>("ColorGradingPass");
		//colorGrading->SetEnableGrayscale(false);
	}

	// デモごとにカメラとライトを切り替える
	ApplyViewCameraAndLight();

	// CPUのフレーム時間を平均する
	cpuFrameSum_ += FpsCounter::GetDeltaTime() * 1000.0f;
	if (++cpuFrameCount_ >= kAverageFrames) {
		cpuFrameAverage_ = cpuFrameSum_ / static_cast<float>(cpuFrameCount_);
		cpuFrameSum_ = 0.0f;
		cpuFrameCount_ = 0;
	}

	// カメラの更新処理
	mainCamera_->Update();

	DebugUpdate();
}

void IceDemoScene::DebugUpdate() {
#ifdef USE_IMGUI
	ImGui::Begin("test");
	ImGui::DragFloat3("lightDir", &dir_.x, 0.1f);
	ImGui::DragFloat("lightIntensity", &intensity_, 0.1f);
	ImGui::ColorEdit4("lightColor", &lightColor_.x);

	dir_.Normalize();
	ImGui::End();

	// ImGuiのフォントに日本語が無いため英語で表示する
	ImGui::Begin("Ice demo view");
	int view = static_cast<int>(view_);
	if (ImGui::Combo("View", &view, kViewNames, static_cast<int>(DemoView::kCount))) {
		view_ = static_cast<DemoView>(view);
	}
	ImGui::End();

	if (view_ == DemoView::kCausticLoad) {
		DrawCausticLoadGui();
	}
	if (view_ != DemoView::kAbsorption) {
		return;
	}

	ImGui::Begin("Ice absorption sample");
	if (ImGui::Checkbox("Right slab uses old RGB", &compareLegacy_)) {
		ApplySampleAbsorptionMode();
	}
	if (ImGui::IsItemHovered()) {
		ImGui::SetTooltip("Off: both slabs use the spectral absorption");
	}
	ImGui::Separator();
	ImGui::TextWrapped("Each pair has the same thickness. Left: spectral, right: %s.",
		compareLegacy_ ? "old RGB" : "spectral");
	ImGui::Text("Thickness (left to right):");
	for (size_t i = 0; i < kSampleThicknesses_.size(); ++i) {
		ImGui::SameLine();
		ImGui::Text("%.1f", kSampleThicknesses_[i]);
	}
	ImGui::TextWrapped("Thin slabs look the same. In thick slabs the old RGB loses almost all red "
		"and turns deep blue, while the spectral one keeps some orange and stays brighter cyan.");
	ImGui::TextDisabled("Curves: PostEffect > Scene > Ice absorption");
	ImGui::End();
#endif
}

void IceDemoScene::DrawCausticLoadGui() {
#ifdef USE_IMGUI
	CausticSettings& caustic = postEffectManager_->GetGraph().sceneCaustic;

	ImGui::Begin("Caustics load");

	// 計測の条件
	ImGui::SeparatorText("Scene");
	ImGui::SliderInt("Ice count", &iceCount_, 0, kMaxCausticIce);
	ImGui::Checkbox("Sphere ice", &useSphereIce_);
	if (ImGui::IsItemHovered()) {
		ImGui::SetTooltip("Off: tilted cubes");
	}

	// コースティクスの設定。
	ImGui::SeparatorText("Caustic settings");
	ImGui::Checkbox("Enabled", &caustic.enabled);
	ImGui::SameLine();
	ImGui::Checkbox("Spectral", &caustic.spectral);
	ImGui::SameLine();
	ImGui::Checkbox("Debug view", &caustic.debugView);
	int photonResolution = static_cast<int>(caustic.photonResolution);
	if (ImGui::SliderInt("Photons", &photonResolution, 128, 4096)) {
		caustic.photonResolution = static_cast<uint32_t>(photonResolution);
	}
	ImGui::SameLine();
	ImGui::TextDisabled("(%.2fM)", static_cast<float>(caustic.photonResolution) * static_cast<float>(caustic.photonResolution) / 1.0e6f);
	int gatherRadius = static_cast<int>(caustic.gatherRadius);
	if (ImGui::SliderInt("Gather radius", &gatherRadius, 1, 16)) {
		caustic.gatherRadius = static_cast<uint32_t>(gatherRadius);
	}

	// フレーム時間
	ImGui::SeparatorText("Frame");
	ImGui::Text("CPU frame: %.2f ms (%.0f FPS)", cpuFrameAverage_,
		cpuFrameAverage_ > 0.0f ? 1000.0f / cpuFrameAverage_ : 0.0f);

	ImGui::End();
#endif
}

void IceDemoScene::Draw() {

	// 描画に使用するカメラを設定
	renderQueue_->SetCamera(mainCamera_.get());

	// 吸収の比較サンプル
	if (view_ == DemoView::kAbsorption) {
		for (auto& object : sampleObjects_) {
			object->DrawRaytracing(renderQueue_);
		}
	}

	// コースティクスの負荷の計測
	if (view_ == DemoView::kCausticLoad) {
		causticFloor_->DrawRaytracing(renderQueue_);
		auto& ices = useSphereIce_ ? causticSpheres_ : causticCubes_;
		const size_t count = (std::min)(static_cast<size_t>(iceCount_), ices.size());
		for (size_t i = 0; i < count; ++i) {
			ices[i]->DrawRaytracing(renderQueue_);
		}
	}

	// 破片を1つに集約していない
	//renderQueue_->SubmitModel(noFractureModel_, noFractureWorld_);

	// アニメーションモデル
	//renderQueue_->SubmitRaytracingModel(model_, world_);
}
