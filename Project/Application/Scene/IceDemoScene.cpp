#include "pch.h"
#include "IceDemoScene.h"
#include "ImGuiManager.h"
#include "PostProcess/PostEffectData.h"
#include "FpsCounter.h"
#include "ScreenSize.h"
#include "ParticleBehavior.h"
#include "Application/Demo/IceDemo.h"
#include "Application/Demo/FructureDemo.h"
#include "Application/Demo/Test.h"
#include "Application/Demo/TestFructure.h"
#include "Application/CollisionConfig.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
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
	const char* const kViewNames[] = { "Fracture demo", "Absorption sample", "Caustics load", "Melting ice" };

	// 操作説明に出すデモの名前。DemoViewの順
	const char* const kViewTitles[] = { "破壊表現", "吸光（光の吸収）", "コースティクス（集光）", "溶ける氷" };

	// 溶けるデモ
	constexpr float kMeltIceHeight = 2.5f;      // 氷の高さ
	constexpr float kMeltFloorHalf = 8.0f;      // 床の半分の大きさ
	constexpr float kMeltAmountStep = 0.1f;     // 左右キーで溶けた割合を変える量
	constexpr float kMeltDurationStep = 1.0f;   // 上下キーで溶ける時間を変える量
	constexpr float kMinMeltDuration = 1.0f;
	constexpr float kMaxMeltDuration = 60.0f;
	constexpr float kMeltLoopWait = 1.5f;       // 溶けきってから繰り返すまでの秒数
	const Vector4 kMeltFloorColor = { 0.35f,0.33f,0.3f,1.0f };
	constexpr uint32_t kMeltSdfResolution = 48; // SDFの格子の細かさ。一番長い辺を何セルに分けるか

	// 溶ける氷のモデル
	struct MeltModelInfo {
		const char* modelName;
		const char* displayName;
		float height; // 置く高さ
		float yaw;    // 角が見えるよう少し回す
	};
	const MeltModelInfo kMeltModels[] = {
		{ "cube.obj",    "立方体", 1.6f, 0.6f },
		{ "iceFall.obj", "つらら", 2.5f, 0.0f },
	};
	constexpr int kMeltModelCount = static_cast<int>(std::size(kMeltModels));

	// 操作説明の配置
	constexpr float kGuideMargin = 12.0f;      // 画面の端から背景まで
	constexpr float kGuidePadding = 12.0f;     // 背景の端から文字まで
	constexpr float kGuideTitleSize = 26.0f;   // デモの名前の大きさ
	constexpr float kGuideTextSize = 18.0f;    // 説明の文字の大きさ
	constexpr float kGuideGap = 10.0f;         // 段落の間隔
	const Vector4 kGuidePanelColor = { 0.0f,0.02f,0.05f,0.6f };
	const Vector4 kGuideTitleColor = { 0.75f,0.92f,1.0f,1.0f };
	const Vector4 kGuideTextColor = { 1.0f,1.0f,1.0f,1.0f };
	const Vector4 kGuideStatusColor = { 1.0f,0.9f,0.55f,1.0f };

	// 操作の変化量
	constexpr float kRoughnessStep = 0.05f;
	constexpr float kAbsorptionStep = 0.25f;
	constexpr float kMaxAbsorptionStrength = 4.0f;
	constexpr uint32_t kMinPhotonResolution = 128;
	constexpr uint32_t kMaxPhotonResolution = 4096;
	constexpr uint32_t kMaxGatherRadius = 16;
	constexpr float kFloorRoughnessStep = 0.05f;

	// マウスでのカメラ操作
	constexpr int32_t kMouseRight = 1;         // 右ボタンの番号
	constexpr int32_t kMouseMiddle = 2;        // 中ボタンの番号
	constexpr float kMouseRotateSpeed = 0.005f; // 1ピクセルで回る角度(ラジアン)
	constexpr float kMousePanSpeed = 0.0015f;   // 1ピクセルで動く量。距離に比例させる
	constexpr float kWheelZoomSpeed = 0.001f;   // ホイール1目盛り(120)で約12%近づく
	constexpr float kMinCameraDistance = 0.5f;
	constexpr float kMaxCameraDistance = 200.0f;
	constexpr float kMaxCameraPitch = 1.5f;     // 真上・真下を向いて反転しないよう制限する

	// 角度からカメラの前方向を求める。Cameraの回転(X→Y)と同じ向きになる
	Vector3 GetOrbitForward(float yaw, float pitch) {
		return { std::sin(yaw) * std::cos(pitch), -std::sin(pitch), std::cos(yaw) * std::cos(pitch) };
	}

	// コースティクスの床の色の候補。キーボードで順に切り替える
	struct FloorColorPreset {
		const char* name;
		Vector4 color;
	};
	const FloorColorPreset kFloorColorPresets[] = {
		{ "白",   { 0.9f,0.9f,0.9f,1.0f } },
		{ "灰色", { 0.45f,0.45f,0.45f,1.0f } },
		{ "黒",   { 0.08f,0.08f,0.08f,1.0f } },
		{ "砂",   { 0.85f,0.75f,0.55f,1.0f } },
		{ "青",   { 0.25f,0.45f,0.7f,1.0f } },
	};
	constexpr int kFloorColorPresetCount = static_cast<int>(std::size(kFloorColorPresets));

	/// <summary>
	/// 有効、無効を操作説明に表示する文字に変換する
	/// </summary>
	/// <param name="value">有効か</param>
	const char* OnOff(bool value) { return value ? "オン" : "オフ"; }
}

IceDemoScene::~IceDemoScene() {}

IceDemoScene::IceDemoScene(const SceneContext& context)
	: SceneBase(context) {

	// 操作方法を登録
	GetInputCommand()->RegisterCommand("MoveLeft", { KeyBinding{ DIK_A },PadStickBinding{ PadSide::kLeft, {-1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_LEFT } });
	GetInputCommand()->RegisterCommand("MoveRight", { KeyBinding{ DIK_D },PadStickBinding{ PadSide::kLeft, {1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_RIGHT } });
	GetInputCommand()->RegisterCommand("MoveForward", { KeyBinding{ DIK_W },PadStickBinding{ PadSide::kLeft, {0.0f,1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP } });
	GetInputCommand()->RegisterCommand("MoveBack", { KeyBinding{ DIK_S },PadStickBinding{ PadSide::kLeft, {0.0f,-1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN } });
	GetInputCommand()->RegisterCommand("Reassemble", { KeyBinding{ DIK_R, PressType::kTrigger } });

	// メインカメラの初期化
	mainCamera_ = std::make_unique<Camera>();
	mainCamera_->Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,1.0f,-15.0f} }, kRenderWidth, kRenderHeight);
	mainCamera_->Update();

	// デモごとのカメラの初期状態
	for (size_t i = 0; i < orbitCameras_.size(); ++i) {
		orbitCameras_[i] = GetDefaultOrbitCamera(static_cast<DemoView>(i));
	}
	preMousePosition_ = GetInput()->GetMousePosition();

	debugParame_.Register("EaseCurve", easeCurve_);
	debugParame_.Register("MaxTime", maxTime_, 1);
	debugParame_.Apply();

	// 背景画像を設定
	uint32_t skyboxGH = GetTextureManager()->GetHandleByName("grasslands_sunset_1k.dds");
	GetRenderQueue()->SetSkyboxTexture(skyboxGH);

	// 破片のテスト
	auto* testModel = GetModelManager()->GetNameByModel("test.gltf");
	// 破片のデモ
	fractureDemo_ = GetGameObjectManager()->AddObject<FructureDemo>("FructureDemo", GetInputCommand(), testModel);

	// 当たり判定の球は見えないので、同じ位置に球を描く
	fractureBall_ = std::make_unique<ModelComponent>(GetModelManager()->GetNameByModel("sphereShade.obj"));
	fractureBall_->materialData_->color = { 1.0f,0.45f,0.2f,1.0f };
	UpdateFractureBall();

	// 気泡と削れを切り替えても戻せるよう、元の値を覚えておく
	{
		auto* data = fractureDemo_->GetIceMaterial().materialData_;
		fractureBubbleDepth_ = data->bubbleMaxDepth;
		fractureChipStrength_ = data->chipStrength;
		fractureEdgeStrength_ = data->edgeStrength;
		fractureMicroStrength_ = data->microStrength;
	}

	// 吸収の計算方法を比べるサンプル
	BuildAbsorptionSample();

	// コースティクスの負荷を測るサンプル
	BuildCausticLoadSample();

	// 氷が溶けるサンプル
	BuildMeltSample();

	// 操作説明
	guidePanel_.textureHandle_ = GetTextureManager()->GetHandleByName("white2x2.png");
	guidePanel_.color_ = kGuidePanelColor;
	const Font* font = GetFontManager()->GetFont("IBMPlexSansJP-Medium");
	guideTitle_ = std::make_unique<Text>(font, "", 48);
	guideTitle_->color_ = kGuideTitleColor;
	guideBody_ = std::make_unique<Text>(font, "", 512);
	guideBody_->color_ = kGuideTextColor;
	guideStatus_ = std::make_unique<Text>(font, "", 200);
	guideStatus_->color_ = kGuideStatusColor;
	BuildGuide();
}

void IceDemoScene::BuildAbsorptionSample() {
	Model* cubeModel = GetModelManager()->GetNameByModel("cube.obj");

	// 奥の壁。ライティングせず一様な白にして、氷を通った光の色だけが分かるようにする
	{
		auto wall = std::make_unique<ModelComponent>(cubeModel);
		wall->worldTransform_.Initialize({ {16.0f,7.0f,0.1f},{0.0f,0.0f,0.0f},
			{kSampleOrigin.x, kSampleOrigin.y + kSampleHeight, kSampleOrigin.z + kWallDistance} });
		wall->materialData_->color = { 1.0f,1.0f,1.0f,1.0f };
		wall->materialData_->enableLighting = 0;
		wall->Update();
		sampleObjects_.push_back(std::move(wall));
	}

	// 厚さごとに、左にスペクトル、右に旧RGBの板を並べる
	const float firstX = -kPairSpacing * 0.5f * static_cast<float>(kSampleThicknesses.size() - 1);
	for (size_t i = 0; i < kSampleThicknesses.size(); ++i) {
		const float pairX = kSampleOrigin.x + firstX + kPairSpacing * static_cast<float>(i);
		const float y = kSampleOrigin.y + kSampleHeight;
		AddSampleSlab({ pairX - kPairOffset, y, kSampleOrigin.z }, i, false);
		AddSampleSlab({ pairX + kPairOffset, y, kSampleOrigin.z }, i, true);
	}
	ApplySampleAbsorptionMode();
	ApplySampleRoughness();
}

void IceDemoScene::AddSampleSlab(const Vector3& frontCenter, size_t thicknessIndex, bool legacyRgb) {
	Model* cubeModel = GetModelManager()->GetNameByModel("cube.obj");
	const float thickness = kSampleThicknesses[thicknessIndex];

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
		slab->SetIceMaterial(iceMaterial->GetMaterialSrvIndex(), index);
		slab->SetInstanceMask(static_cast<uint32_t>(RayInstanceMask::kRayMaskIce), index);
	}
	slab->Update();

	sampleObjects_.push_back(std::move(slab));
	sampleIceMaterials_.push_back(std::move(iceMaterial));
	sampleIsLegacy_.push_back(legacyRgb);
	sampleThicknessIndex_.push_back(thicknessIndex);
}

void IceDemoScene::ApplySampleAbsorptionMode() {
	// 比較が有効な時だけ、対象の板を以前のRGB方式の吸収に切り替える
	for (size_t i = 0; i < sampleIceMaterials_.size(); ++i) {
		const bool legacy = compareLegacy_ && sampleIsLegacy_[i];
		sampleIceMaterials_[i]->materialData_->legacyRgbAbsorption = legacy ? 1u : 0u;
	}
}

void IceDemoScene::ApplySampleRoughness() {
	for (size_t i = 0; i < sampleIceMaterials_.size(); ++i) {
		sampleIceMaterials_[i]->materialData_->roughness = sampleRoughness_[sampleThicknessIndex_[i]];
	}
}

Vector3 IceDemoScene::GetSampleCameraPosition() const {
	return { kSampleOrigin.x, kSampleOrigin.y + kSampleHeight, kSampleOrigin.z - kCameraDistance };
}

void IceDemoScene::BuildCausticLoadSample() {
	Model* cubeModel = GetModelManager()->GetNameByModel("cube.obj");
	Model* sphereModel = GetModelManager()->GetNameByModel("sphereShade.obj");

	// 光が集まる先の白い床
	causticFloor_ = std::make_unique<ModelComponent>(cubeModel);
	causticFloor_->worldTransform_.Initialize({ {kCausticFloorHalf,0.1f,kCausticFloorHalf},{0.0f,0.0f,0.0f},
		{kCausticOrigin.x, kCausticOrigin.y - 0.1f, kCausticOrigin.z} });
	causticFloor_->materialData_->color = kFloorColorPresets[floorColorIndex_].color;
	causticFloor_->materialData_->roughness = floorRoughness_;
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
			ice->SetIceMaterial(causticIceMaterial_->GetMaterialSrvIndex(), index);
			ice->SetInstanceMask(static_cast<uint32_t>(RayInstanceMask::kRayMaskIce), index);
		}
		ice->Update();
		return ice;
	};

	// 最大数だけ先に生成しておき、表示する数を変えて負荷を比べられるようにする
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

void IceDemoScene::BuildMeltSample() {
	Model* cubeModel = GetModelManager()->GetNameByModel("cube.obj");

	// 溶けて広がる様子が分かるよう、落ち着いた色の床に置く
	meltFloor_ = std::make_unique<ModelComponent>(cubeModel);
	meltFloor_->worldTransform_.Initialize({ {kMeltFloorHalf,0.1f,kMeltFloorHalf},{0.0f,0.0f,0.0f},
		{kMeltOrigin.x, kMeltOrigin.y - 0.1f, kMeltOrigin.z} });
	meltFloor_->materialData_->color = kMeltFloorColor;
	meltFloor_->materialData_->roughness = 0.6f;
	meltFloor_->Update();

	// SDFで溶ける氷。角が丸くなる様子が分かる立方体と、細長いつららを用意する
	for (int i = 0; i < kMeltModelCount; ++i) {
		const MeltModelInfo& info = kMeltModels[i];
		Model* iceModel = GetModelManager()->GetNameByModel(info.modelName);
		auto ice = std::make_unique<MeltingIceObject>(info.modelName, iceModel, kMeltSdfResolution);

		// モデルの大きさに関係なく決めた高さにそろえ、底面を床の上に置く
		const auto& aabb = iceModel->GetLocalAABB();
		const float height = (std::max)(aabb.max.y - aabb.min.y, 0.001f);
		const float scale = info.height / height;
		const float centerX = (aabb.min.x + aabb.max.x) * 0.5f;
		const float centerZ = (aabb.min.z + aabb.max.z) * 0.5f;
		Transform& transform = ice->worldTransform_.transform_;
		transform.scale = { scale,scale,scale };
		transform.rotate = { 0.0f,info.yaw,0.0f };
		transform.translate = {
			kMeltOrigin.x - centerX * scale,
			kMeltOrigin.y - aabb.min.y * scale,
			kMeltOrigin.z - centerZ * scale };
		ice->Initialize();
		meltObjects_[i] = std::move(ice);
	}

	ChangeMeltModel(0);
}

void IceDemoScene::ChangeMeltModel(int index) {
	meltModelIndex_ = std::clamp(index, 0, kMeltModelCount - 1);
	meltObject_ = meltObjects_[meltModelIndex_].get();
	RestartMelt();
}

void IceDemoScene::RestartMelt() {
	meltObject_->ResetMelt();
	meltObject_->StartMelt(meltDuration_);
	meltLoopTimer_ = 0.0f;
}

void IceDemoScene::UpdateMelt() {
	// 溶けきったら少し待って、最初から溶かし直す
	if (meltLoop_ && meltObject_->IsMelted()) {
		meltLoopTimer_ += FpsCounter::GetGameDeltaTime();
		if (meltLoopTimer_ >= kMeltLoopWait) {
			RestartMelt();
		}
	}
	meltObject_->Update();
}

Vector3 IceDemoScene::GetCausticIcePosition(size_t index) const {
	// 格子の中心に近い順に並べた番号
	static const std::vector<int> kOrder = [] {
		std::vector<int> cells(kMaxCausticIce);
		for (int i = 0; i < kMaxCausticIce; ++i) { cells[i] = i; }
		const float center = static_cast<float>(kCausticGridSize - 1) * 0.5f;
		// 格子の中心からの距離の2乗
		auto distance = [center](int cell) {
			const float x = static_cast<float>(cell % kCausticGridSize) - center;
			const float z = static_cast<float>(cell / kCausticGridSize) - center;
			return x * x + z * z;
		};
		// 同じ距離のセルの順番が変わらないよう、安定ソートを使う
		std::stable_sort(cells.begin(), cells.end(), [&](int a, int b) { return distance(a) < distance(b); });
		return cells;
	}();

	// 1次元の番号を格子の列と行に分け、格子の中心が原点に来るように配置する
	const int cell = kOrder[index];
	const float center = static_cast<float>(kCausticGridSize - 1) * 0.5f;
	const float x = (static_cast<float>(cell % kCausticGridSize) - center) * kCausticIceSpacing;
	const float z = (static_cast<float>(cell / kCausticGridSize) - center) * kCausticIceSpacing;
	return { kCausticOrigin.x + x, kCausticOrigin.y + kCausticIceHeight, kCausticOrigin.z + z };
}

IceDemoScene::OrbitCamera IceDemoScene::GetDefaultOrbitCamera(DemoView view) const {
	switch (view) {
	case DemoView::kAbsorption: {
		// 板の手前の面を正面から見る
		const Vector3 eye = GetSampleCameraPosition();
		return { { eye.x, eye.y, eye.z + kCameraDistance }, 0.0f, 0.0f, kCameraDistance };
	}
	case DemoView::kCausticLoad: {
		// 斜め上から見下ろし、床と交わる所を注視点にする
		const Vector3 eye = kCausticOrigin + kCausticCameraOffset;
		const float distance = kCausticCameraOffset.y / std::sin(kCausticCameraPitch);
		const Vector3 forward = GetOrbitForward(0.0f, kCausticCameraPitch);
		return { eye + forward * distance, 0.0f, kCausticCameraPitch, distance };
	}
	case DemoView::kMelt:
		// 少し見下ろして、氷の側面を流れる水と上面のハイライトが両方見えるようにする
		return { { kMeltOrigin.x, kMeltOrigin.y + kMeltIceHeight * 0.45f, kMeltOrigin.z }, 0.0f, 0.3f, 7.0f };
	default:
		return { { 0.0f,1.0f,0.0f }, 0.0f, 0.0f, 15.0f };
	}
}

void IceDemoScene::UpdateMouseCamera() {
	// マウスの移動量。GetMouseDeltaは向きだけに正規化されるため、位置の差から求める
	const Vector2 mousePosition = GetInput()->GetMousePosition();
	const float dx = mousePosition.x - preMousePosition_.x;
	const float dy = mousePosition.y - preMousePosition_.y;
	preMousePosition_ = mousePosition;

	OrbitCamera& orbit = orbitCameras_[static_cast<size_t>(view_)];

	// 0キーで初期位置に戻す
	if (GetInput()->TriggerKey(DIK_0)) {
		orbit = GetDefaultOrbitCamera(view_);
		return;
	}

	if (GetInput()->PushMouse(kMouseMiddle)) {
		// 中ドラッグで注視点を画面に沿って動かす。遠いほど大きく動かす
		const Vector3 right = { std::cos(orbit.yaw), 0.0f, -std::sin(orbit.yaw) };
		const Vector3 up = {
			std::sin(orbit.yaw) * std::sin(orbit.pitch),
			std::cos(orbit.pitch),
			std::cos(orbit.yaw) * std::sin(orbit.pitch) };
		const float speed = kMousePanSpeed * orbit.distance;
		orbit.target -= right * (dx * speed);
		orbit.target += up * (dy * speed);
	} else if (GetInput()->PushMouse(kMouseRight)) {
		// 右ドラッグで注視点の周りを回る
		orbit.yaw += dx * kMouseRotateSpeed;
		orbit.pitch += dy * kMouseRotateSpeed;
		orbit.pitch = std::clamp(orbit.pitch, -kMaxCameraPitch, kMaxCameraPitch);
	}

	// ホイールで近づく、離れる。距離に比例させて、近くでも遠くでも同じ感覚にする
	const int32_t wheel = GetInput()->GetWheel();
	if (wheel != 0) {
		orbit.distance *= 1.0f - static_cast<float>(wheel) * kWheelZoomSpeed;
		orbit.distance = std::clamp(orbit.distance, kMinCameraDistance, kMaxCameraDistance);
	}
}

void IceDemoScene::ApplyViewCameraAndLight() {
	// カメラは注視点から後ろへ距離だけ離した位置に置く
	const OrbitCamera& orbit = orbitCameras_[static_cast<size_t>(view_)];
	const Vector3 forward = GetOrbitForward(orbit.yaw, orbit.pitch);
	mainCamera_->transform_.translate = orbit.target - forward * orbit.distance;
	mainCamera_->transform_.rotate = { orbit.pitch, orbit.yaw, 0.0f };

	auto* light = GetRenderQueue()->GetLightManager();
	switch (view_) {
	case DemoView::kAbsorption:
		// 光が板の正面と平行になって影がちらつかないよう、カメラ側から照らす
		light->SetDirectionalDirction({ 0.0f,-0.6f,0.8f });
		break;
	case DemoView::kCausticLoad:
		{
			// 少し斜めから照らし、影の中に集まった光が氷の真下から外れて見えるようにする
			Vector3 causticLightDir = { 0.25f,-1.0f,0.35f };
			causticLightDir.Normalize();
			light->SetDirectionalDirction(causticLightDir);
		}
		break;
	case DemoView::kMelt:
		{
			// 斜め前から照らし、濡れた表面のハイライトがカメラから見えるようにする
			Vector3 meltLightDir = { -0.4f,-0.6f,0.7f };
			meltLightDir.Normalize();
			light->SetDirectionalDirction(meltLightDir);
		}
		break;
	default:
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

	if (GetInputCommand()->IsCommandActive("Decision")) {
		//Finish();
		//auto* colorGrading = GetPostEffectManager()->GetPostEffect<ColorGrading>("ColorGradingPass");
		//colorGrading->SetEnableGrayscale(false);
	}

	// キーボードでの操作
	UpdateKeyboard();

	// 球は破片のデモを表示している間だけ動かす
	fractureDemo_->SetInputEnabled(view_ == DemoView::kFracture);
	UpdateFractureBall();

	// 溶ける氷は表示している間だけ進める
	if (view_ == DemoView::kMelt) {
		UpdateMelt();
	}

	// マウスでカメラを操作する
	UpdateMouseCamera();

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

	// 操作説明
	UpdateGuideStatus();
	UpdateGuideLayout();
}

void IceDemoScene::UpdateKeyboard() {
	// デモの切り替え
	if (GetInput()->TriggerKey(DIK_1)) { ChangeView(DemoView::kFracture); }
	if (GetInput()->TriggerKey(DIK_2)) { ChangeView(DemoView::kAbsorption); }
	if (GetInput()->TriggerKey(DIK_3)) { ChangeView(DemoView::kCausticLoad); }
	if (GetInput()->TriggerKey(DIK_4)) { ChangeView(DemoView::kMelt); }

	// 説明の表示
	if (GetInput()->TriggerKey(DIK_H)) {
		isGuideVisible_ = !isGuideVisible_;
		BuildGuide();
	}

	switch (view_) {
	case DemoView::kFracture: UpdateFractureKeyboard(); break;
	case DemoView::kAbsorption: UpdateAbsorptionKeyboard(); break;
	case DemoView::kCausticLoad: UpdateCausticKeyboard(); break;
	case DemoView::kMelt: UpdateMeltKeyboard(); break;
	default: break;
	}
}

void IceDemoScene::UpdateMeltKeyboard() {
	// 溶かす／止める
	if (GetInput()->TriggerKey(DIK_SPACE)) {
		if (meltObject_->IsMelting()) {
			meltObject_->StopMelt();
		} else if (meltObject_->IsMelted()) {
			RestartMelt();
		} else {
			meltObject_->StartMelt(meltDuration_);
		}
	}

	// 最初から溶かし直す
	if (GetInput()->TriggerKey(DIK_R)) { RestartMelt(); }

	// 溶ける氷のモデルを切り替える
	if (GetInput()->TriggerKey(DIK_C)) { ChangeMeltModel((meltModelIndex_ + 1) % kMeltModelCount); }

	// 溶けきったら繰り返すか
	if (GetInput()->TriggerKey(DIK_L)) { meltLoop_ = !meltLoop_; }

	// 溶けた割合を手で動かす。動かしたら止めて、その状態をじっくり見られるようにする
	float amount = meltObject_->GetMeltAmount();
	if (GetInput()->TriggerKey(DIK_RIGHT)) { amount += kMeltAmountStep; }
	if (GetInput()->TriggerKey(DIK_LEFT)) { amount -= kMeltAmountStep; }
	if (amount != meltObject_->GetMeltAmount()) {
		meltObject_->StopMelt();
		meltObject_->SetMeltAmount(amount);
		meltLoopTimer_ = 0.0f;
	}

	// 溶けきるまでの時間
	float duration = meltDuration_;
	if (GetInput()->TriggerKey(DIK_UP)) { duration += kMeltDurationStep; }
	if (GetInput()->TriggerKey(DIK_DOWN)) { duration -= kMeltDurationStep; }
	duration = std::clamp(duration, kMinMeltDuration, kMaxMeltDuration);
	if (duration != meltDuration_) {
		meltDuration_ = duration;
		// 溶けている途中なら新しい速さで続ける
		if (meltObject_->IsMelting()) {
			meltObject_->StartMelt(meltDuration_);
		}
	}
}

void IceDemoScene::UpdateFractureKeyboard() {
	// 球の移動と元に戻す操作は破片のデモ側で行う
	if (GetInput()->TriggerKey(DIK_B)) {
		fractureBubble_ = !fractureBubble_;
		ApplyFractureMaterial();
	}
	if (GetInput()->TriggerKey(DIK_F)) {
		fractureSurface_ = !fractureSurface_;
		ApplyFractureMaterial();
	}
}

void IceDemoScene::UpdateAbsorptionKeyboard() {
	if (GetInput()->TriggerKey(DIK_T)) {
		compareLegacy_ = !compareLegacy_;
		ApplySampleAbsorptionMode();
	}

	// 粗さ。全ての板を同じ値にそろえる
	float roughness = sampleRoughness_.front();
	if (GetInput()->TriggerKey(DIK_UP)) { roughness += kRoughnessStep; }
	if (GetInput()->TriggerKey(DIK_DOWN)) { roughness -= kRoughnessStep; }
	roughness = std::clamp(roughness, 0.0f, 1.0f);
	if (roughness != sampleRoughness_.front()) {
		std::fill(sampleRoughness_.begin(), sampleRoughness_.end(), roughness);
		ApplySampleRoughness();
	}

	// 吸収の強さ
	float& strength = GetPostEffectManager()->GetGraph().sceneIceAbsorption.strength;
	if (GetInput()->TriggerKey(DIK_RIGHT)) { strength += kAbsorptionStep; }
	if (GetInput()->TriggerKey(DIK_LEFT)) { strength -= kAbsorptionStep; }
	strength = std::clamp(strength, 0.0f, kMaxAbsorptionStrength);
}

void IceDemoScene::UpdateCausticKeyboard() {
	// 氷の数。左右で1つ、上下で格子の1列ずつ
	if (GetInput()->TriggerKey(DIK_RIGHT)) { iceCount_ += 1; }
	if (GetInput()->TriggerKey(DIK_LEFT)) { iceCount_ -= 1; }
	if (GetInput()->TriggerKey(DIK_UP)) { iceCount_ += kCausticGridSize; }
	if (GetInput()->TriggerKey(DIK_DOWN)) { iceCount_ -= kCausticGridSize; }
	iceCount_ = std::clamp(iceCount_, 0, kMaxCausticIce);

	if (GetInput()->TriggerKey(DIK_C)) { useSphereIce_ = !useSphereIce_; }

	CausticSettings& caustic = GetPostEffectManager()->GetGraph().sceneCaustic;
	if (GetInput()->TriggerKey(DIK_E)) { caustic.enabled = !caustic.enabled; }
	if (GetInput()->TriggerKey(DIK_P)) { caustic.spectral = !caustic.spectral; }
	if (GetInput()->TriggerKey(DIK_V)) { caustic.debugView = !caustic.debugView; }

	// フォトンの本数は縦横を半分か倍にする
	if (GetInput()->TriggerKey(DIK_Z)) { caustic.photonResolution /= 2; }
	if (GetInput()->TriggerKey(DIK_X)) { caustic.photonResolution *= 2; }
	caustic.photonResolution = std::clamp(caustic.photonResolution, kMinPhotonResolution, kMaxPhotonResolution);

	// 光を集める半径
	if (GetInput()->TriggerKey(DIK_N) && caustic.gatherRadius > 1) { caustic.gatherRadius -= 1; }
	if (GetInput()->TriggerKey(DIK_M) && caustic.gatherRadius < kMaxGatherRadius) { caustic.gatherRadius += 1; }

	// 床の色。候補を順に切り替える
	if (GetInput()->TriggerKey(DIK_L)) {
		floorColorIndex_ = (floorColorIndex_ + 1) % kFloorColorPresetCount;
		causticFloor_->materialData_->color = kFloorColorPresets[floorColorIndex_].color;
	}

	// 床の粗さ
	float& floorRoughness = causticFloor_->materialData_->roughness;
	if (GetInput()->TriggerKey(DIK_J)) { floorRoughness -= kFloorRoughnessStep; }
	if (GetInput()->TriggerKey(DIK_K)) { floorRoughness += kFloorRoughnessStep; }
	floorRoughness = std::clamp(floorRoughness, 0.0f, 1.0f);
}

void IceDemoScene::ChangeView(DemoView view) {
	if (view_ == view) { return; }
	view_ = view;
	BuildGuide();
}

void IceDemoScene::UpdateFractureBall() {
	const float radius = fractureDemo_->GetTestRadius();
	fractureBall_->worldTransform_.transform_.scale = { radius,radius,radius };
	fractureBall_->worldTransform_.transform_.translate = fractureDemo_->GetTestPosition();
	fractureBall_->Update();
}

void IceDemoScene::ApplyFractureMaterial() {
	// 無効にした項目は強さを0にし、有効に戻した時は保存しておいた値に戻す
	auto* data = fractureDemo_->GetIceMaterial().materialData_;
	data->bubbleMaxDepth = fractureBubble_ ? fractureBubbleDepth_ : 0.0f;
	data->chipStrength = fractureSurface_ ? fractureChipStrength_ : 0.0f;
	data->edgeStrength = fractureSurface_ ? fractureEdgeStrength_ : 0.0f;
	data->microStrength = fractureSurface_ ? fractureMicroStrength_ : 0.0f;
}

void IceDemoScene::BuildGuide() {
	const int viewIndex = static_cast<int>(view_);
	std::string title = "【" + std::to_string(viewIndex + 1) + "／" + std::to_string(static_cast<int>(DemoView::kCount)) + "】" + kViewTitles[viewIndex];
	if (!isGuideVisible_) {
		title += "　　H：説明を表示";
	}
	guideTitle_->SetText(title);

	std::string body =
		"1 2 3 4：デモの切り替え　　H：説明を隠す\n"
		"右ドラッグ：カメラを回す　中ドラッグ：カメラを動かす\n"
		"ホイール：近づく／離れる　0：カメラを元に戻す\n\n";
	switch (view_) {
	case DemoView::kFracture:
		body +=
			"オレンジの球を氷の塊にぶつけると、当たった所から壊れます。\n"
			"ひびで揺れる破片、細かく欠ける破片、落ちて跳ねる破片を\n"
			"確認できます。\n"
			"\n"
			"W A S D：球を動かす\n"
			"R：壊れた氷を元の形に戻す\n"
			"B：氷の中の気泡の表示を切り替える\n"
			"F：表面の削れた凹凸の表示を切り替える";
		break;
	case DemoView::kAbsorption:
		body +=
			"氷の中を長く通った光ほど赤が吸収され、青く見えます。\n"
			"同じ厚さの板を2枚ずつ並べ、左から厚くしています。\n"
			"厚さ：0.5　1　2　4　8\n"
			"各組の左はスペクトルで計算した吸収です。\n"
			"右をRGBにすると、厚い板では赤がほぼ消えて深い青になり、\n"
			"スペクトルの方は少しオレンジが残って明るい水色になります。\n"
			"\n"
			"T：右の板の計算をRGB／スペクトルで切り替える\n"
			"上下キー：表面の粗さを変える\n"
			"左右キー：吸収の強さを変える";
		break;
	case DemoView::kCausticLoad:
		body +=
			"氷を通って曲がった光が、床の影の中に集まる様子を確認します。\n"
			"分光をオンにすると、集まった光が虹色に分かれます。\n"
			"氷の数やフォトンの数を変えて、負荷も比べられます。\n"
			"\n"
			"左右キー：氷の数を1つ増減　　上下キー：氷の数を8つ増減\n"
			"C：球の氷／傾けた立方体の氷を切り替える\n"
			"E：コースティクスのオン／オフ\n"
			"P：分光のオン／オフ\n"
			"V：集まった光だけを表示する\n"
			"Z X：フォトンの数を減らす／増やす\n"
			"N M：光を集める範囲を狭く／広くする\n"
			"L：床の色を切り替える\n"
			"J K：床の粗さを下げる／上げる";
		break;
	case DemoView::kMelt:
		body +=
			"SDF（符号付き距離場）で氷の形を持ち、溶けた形を作り直します。\n"
			"角から丸くなり、上の方ほど速く溶けて、床の上で小さくなります。\n"
			"表面には水の筋と水滴が付き、濡れたハイライトが出ます。\n"
			"\n"
			"Space：溶かす／止める\n"
			"R：最初から溶かし直す\n"
			"C：立方体／つららを切り替える\n"
			"左右キー：溶けた割合を変える（止めて見る）\n"
			"上下キー：溶けきるまでの時間を変える\n"
			"L：溶けきったら繰り返すかを切り替える";
		break;
	default:
		break;
	}
	guideBody_->SetText(body);
}

void IceDemoScene::UpdateGuideStatus() {
	// 日本語は1文字3バイトになるため、余裕を持たせる
	char buffer[512] = {};
	switch (view_) {
	case DemoView::kFracture:
		snprintf(buffer, sizeof(buffer), "気泡：%s　削れ：%s　壊れた割合：%.0f％",
			OnOff(fractureBubble_), OnOff(fractureSurface_), fractureDemo_->GetDestroyedRatio() * 100.0f);
		break;
	case DemoView::kAbsorption:
		snprintf(buffer, sizeof(buffer), "右の板：%s　粗さ：%.2f　吸収の強さ：%.2f",
			compareLegacy_ ? "RGB" : "スペクトル", sampleRoughness_.front(),
			GetPostEffectManager()->GetGraph().sceneIceAbsorption.strength);
		break;
	case DemoView::kCausticLoad:
	{
		const CausticSettings& caustic = GetPostEffectManager()->GetGraph().sceneCaustic;
		const float photons = static_cast<float>(caustic.photonResolution) * static_cast<float>(caustic.photonResolution) / 1.0e6f;
		// ImGuiで自由に色を変えた時は候補の名前が合わないので「調整」と出す
		const Vector4& floorColor = causticFloor_->materialData_->color;
		const Vector4& presetColor = kFloorColorPresets[floorColorIndex_].color;
		const bool isPresetColor = floorColor.x == presetColor.x && floorColor.y == presetColor.y && floorColor.z == presetColor.z;
		snprintf(buffer, sizeof(buffer),
			"氷：%d個（%s）　コースティクス：%s　分光：%s\n"
			"フォトン：%ux%u（%.2f百万）　集める範囲：%u\n"
			"床の色：%s　床の粗さ：%.2f\n"
			"CPU：%.2f ms（%.0f FPS）",
			iceCount_, useSphereIce_ ? "球" : "立方体", OnOff(caustic.enabled), OnOff(caustic.spectral),
			caustic.photonResolution, caustic.photonResolution, photons, caustic.gatherRadius,
			isPresetColor ? kFloorColorPresets[floorColorIndex_].name : "調整", causticFloor_->materialData_->roughness,
			cpuFrameAverage_, cpuFrameAverage_ > 0.0f ? 1000.0f / cpuFrameAverage_ : 0.0f);
		break;
	}
	case DemoView::kMelt:
	{
		const char* state = meltObject_->IsMelted() ? "溶けきった"
			: meltObject_->IsMelting() ? "溶けている" : "止まっている";
		snprintf(buffer, sizeof(buffer),
			"%s　溶けた割合：%.0f％（%s）\n"
			"溶けきるまで：%.0f秒　繰り返し：%s\n"
			"三角形：%u　形の作り直し：%.2f ms",
			kMeltModels[meltModelIndex_].displayName, meltObject_->GetMeltAmount() * 100.0f, state,
			meltDuration_, OnOff(meltLoop_),
			meltObject_->GetTriangleCount(), meltObject_->GetExtractMilliseconds());
		break;
	}
	default:
		break;
	}

	// 変わった時だけ文字を並べ直す
	if (guideStatus_->GetText() != buffer) {
		guideStatus_->SetText(buffer);
	}
}

void IceDemoScene::UpdateGuideLayout() {
	// 上から順に文字を並べながら、一番長い幅と全体の高さを求める
	const float left = kGuideMargin + kGuidePadding;
	float y = kGuideMargin + kGuidePadding;
	float width = 0.0f;

	guideTitle_->position_ = { left, y };
	guideTitle_->scale_ = { kGuideTitleSize,kGuideTitleSize };
	guideTitle_->Update();
	width = (std::max)(width, guideTitle_->GetSize().x);
	y += guideTitle_->GetSize().y;

	if (isGuideVisible_) {
		y += kGuideGap;
		guideBody_->position_ = { left, y };
		guideBody_->scale_ = { kGuideTextSize,kGuideTextSize };
		guideBody_->Update();
		width = (std::max)(width, guideBody_->GetSize().x);
		y += guideBody_->GetSize().y + kGuideGap;

		guideStatus_->position_ = { left, y };
		guideStatus_->scale_ = { kGuideTextSize,kGuideTextSize };
		guideStatus_->Update();
		width = (std::max)(width, guideStatus_->GetSize().x);
		y += guideStatus_->GetSize().y;
	}

	// 並べた文字の大きさに合わせて、背景の板の大きさを決める
	guidePanel_.position_ = { kGuideMargin, kGuideMargin };
	guidePanel_.size_ = { width + kGuidePadding * 2.0f, y + kGuidePadding - kGuideMargin };
	guidePanel_.Update();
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
		ChangeView(static_cast<DemoView>(view));
	}
	ImGui::End();

	if (view_ == DemoView::kCausticLoad) {
		DrawCausticLoadGui();
	}
	if (view_ == DemoView::kMelt) {
		DrawMeltGui();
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
	for (size_t i = 0; i < kSampleThicknesses.size(); ++i) {
		ImGui::SameLine();
		ImGui::Text("%.1f", kSampleThicknesses[i]);
	}
	ImGui::TextWrapped("Thin slabs look the same. In thick slabs the old RGB loses almost all red "
		"and turns deep blue, while the spectral one keeps some orange and stays brighter cyan.");

	// 厚さごとの粗さ。同じ厚さの左右の板に同じ値を使う
	ImGui::SeparatorText("Roughness (per thickness)");
	bool roughnessChanged = false;
	for (size_t i = 0; i < kSampleThicknesses.size(); ++i) {
		ImGui::PushID(static_cast<int>(i));
		char label[32];
		snprintf(label, sizeof(label), "Thickness %.1f", kSampleThicknesses[i]);
		roughnessChanged |= ImGui::SliderFloat(label, &sampleRoughness_[i], 0.0f, 1.0f);
		ImGui::PopID();
	}
	if (ImGui::Button("Copy first to all")) {
		std::fill(sampleRoughness_.begin(), sampleRoughness_.end(), sampleRoughness_.front());
		roughnessChanged = true;
	}
	if (roughnessChanged) {
		ApplySampleRoughness();
	}

	ImGui::TextDisabled("Curves: PostEffect > Scene > Ice absorption");
	ImGui::End();
#endif
}

void IceDemoScene::DrawCausticLoadGui() {
#ifdef USE_IMGUI
	CausticSettings& caustic = GetPostEffectManager()->GetGraph().sceneCaustic;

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

	// 床のマテリアル
	ImGui::SeparatorText("Floor");
	auto* floorData = causticFloor_->materialData_;
	ImGui::ColorEdit3("Floor color", &floorData->color.x);
	ImGui::SliderFloat("Floor roughness", &floorData->roughness, 0.0f, 1.0f);

	// フレーム時間
	ImGui::SeparatorText("Frame");
	ImGui::Text("CPU frame: %.2f ms (%.0f FPS)", cpuFrameAverage_,
		cpuFrameAverage_ > 0.0f ? 1000.0f / cpuFrameAverage_ : 0.0f);

	ImGui::End();
#endif
}

void IceDemoScene::DrawMeltGui() {
#ifdef USE_IMGUI
	ImGui::Begin("Ice melt");

	// 溶けた割合。動かしたら止めて、その状態を見られるようにする
	float amount = meltObject_->GetMeltAmount();
	if (ImGui::SliderFloat("Melt amount", &amount, 0.0f, 1.0f)) {
		meltObject_->StopMelt();
		meltObject_->SetMeltAmount(amount);
		meltLoopTimer_ = 0.0f;
	}
	if (ImGui::SliderFloat("Duration (s)", &meltDuration_, kMinMeltDuration, kMaxMeltDuration) && meltObject_->IsMelting()) {
		meltObject_->StartMelt(meltDuration_);
	}
	ImGui::Checkbox("Loop", &meltLoop_);

	if (ImGui::Button(meltObject_->IsMelting() ? "Stop" : "Melt")) {
		if (meltObject_->IsMelting()) {
			meltObject_->StopMelt();
		} else if (meltObject_->IsMelted()) {
			RestartMelt();
		} else {
			meltObject_->StartMelt(meltDuration_);
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("Restart")) {
		RestartMelt();
	}

	// モデルの切り替え
	int modelIndex = meltModelIndex_;
	for (int i = 0; i < kMeltModelCount; ++i) {
		ImGui::SameLine();
		ImGui::RadioButton(kMeltModels[i].modelName, &modelIndex, i);
	}
	if (modelIndex != meltModelIndex_) {
		ChangeMeltModel(modelIndex);
	}

	// SDFの溶け方。変えたら点ごとの溶ける速さを作り直す
	ImGui::SeparatorText("Shape (SDF)");
	IceSdfVolume::MeltShape& shape = meltObject_->meltShape_;
	bool shapeChanged = false;
	shapeChanged |= ImGui::SliderFloat("Top bias", &shape.topBias, 0.0f, 5.0f);
	shapeChanged |= ImGui::SliderFloat("Height bias", &shape.heightBias, 0.0f, 5.0f);
	shapeChanged |= ImGui::SliderFloat("Noise amount", &shape.noiseAmount, 0.0f, 0.9f);
	shapeChanged |= ImGui::SliderFloat("Noise scale", &shape.noiseScale, 0.05f, 3.0f);
	shapeChanged |= ImGui::SliderFloat("Round ratio", &shape.roundRatio, 0.0f, 0.4f);
	shapeChanged |= ImGui::SliderFloat("Round until", &shape.roundUntil, 0.01f, 1.0f);
	if (shapeChanged) {
		meltObject_->ApplyMeltShape();
	}
	ImGui::Checkbox("Keep on ground", &meltObject_->keepOnGround_);
	ImGui::Text("SDF cells: %u  bake: %.1f ms", meltObject_->GetSdfCellCount(), meltObject_->GetBakeMilliseconds());
	ImGui::Text("Triangles: %u  extract: %.2f ms", meltObject_->GetTriangleCount(), meltObject_->GetExtractMilliseconds());

	// 表面の見た目
	ImGui::SeparatorText("Surface");
	auto* data = meltObject_->iceMaterial_.GetMaterialData();
	ImGui::DragFloat("Flow scale", &data->meltFlowScale, 0.01f, 0.01f, 5.0f);
	ImGui::DragFloat("Flow speed", &data->meltFlowSpeed, 0.01f, 0.0f, 5.0f);
	ImGui::DragFloat("Flow strength", &data->meltFlowStrength, 0.005f, 0.0f, 1.0f);
	ImGui::DragFloat("Drop scale", &data->meltDropScale, 0.005f, 0.01f, 1.0f);
	ImGui::SliderFloat("Drop density", &data->meltDropDensity, 0.0f, 1.0f);
	ImGui::DragFloat("Wet specular", &data->meltWetSpecular, 0.05f, 0.0f, 10.0f);

	ImGui::End();
#endif
}

void IceDemoScene::Draw() {

	// 描画に使用するカメラを設定
	GetRenderQueue()->SetCamera(mainCamera_.get());

	// 吸収の比較サンプル
	if (view_ == DemoView::kAbsorption) {
		for (auto& object : sampleObjects_) {
			object->DrawRaytracing(GetRenderQueue());
		}
	}

	// コースティクスの負荷の計測
	if (view_ == DemoView::kCausticLoad) {
		causticFloor_->DrawRaytracing(GetRenderQueue());
		auto& ices = useSphereIce_ ? causticSpheres_ : causticCubes_;
		const size_t count = (std::min)(static_cast<size_t>(iceCount_), ices.size());
		for (size_t i = 0; i < count; ++i) {
			ices[i]->DrawRaytracing(GetRenderQueue());
		}
	}

	// 溶ける氷
	if (view_ == DemoView::kMelt) {
		meltFloor_->DrawRaytracing(GetRenderQueue());
		meltObject_->Draw();
	}

	// 破片のデモで動かす球
	if (view_ == DemoView::kFracture) {
		fractureBall_->DrawRaytracing(GetRenderQueue());
	}

	// 操作説明
	GetRenderQueue()->SubmitSprite(&guidePanel_);
	GetRenderQueue()->SubmitText(guideTitle_.get());
	if (isGuideVisible_) {
		GetRenderQueue()->SubmitText(guideBody_.get());
		GetRenderQueue()->SubmitText(guideStatus_.get());
	}

	// 破片を1つに集約していない
	//GetRenderQueue()->SubmitModel(noFractureModel_, noFractureWorld_);

	// アニメーションモデル
	//GetRenderQueue()->SubmitRaytracingModel(model_, world_);
}
