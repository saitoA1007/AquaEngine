#include "pch.h"
#define NOMINMAX
#include "Objects/DestructibleObject.h"
#include "Common/FPSCounter.h"
#include "Math/MyMath.h"
using namespace GameEngine;

DestructibleObject::DestructibleObject(const std::string& name, Model* model, uint32_t colliderId, uint32_t colliderAttribute) {
	name_ = name;
	model_ = model;
	colliderId_ = colliderId;
	colliderAttribute_ = colliderAttribute;

	// 当たり判定の設定
	collider_.SetCollisionAttribute(colliderAttribute_);
	collider_.SetCollisionMask(~colliderAttribute_);
	collider_.SetSize(colliderSize_);
	collider_.SetWorldPosition(worldTransform_.GetWorldPosition());
	collider_.SetAnchorPoint(Vector3(0.5f, 0.5f, 0.5f));

	UserData userData;
	userData.typeID = colliderId_;
	userData.object = this;
	collider_.SetUserData(userData);

	// コールバック関数を登録
	collider_.SetOnCollisionEnterCallback([this](const CollisionResult& result) {
		OnCollisionEnter(result);
		});

	// 氷のマテリアルを設定する
	for (auto& [groupName, chunks] : model_->GetFractureChunks()) {
		PackedGeometryBuffer* buffer = model_->GetFractureBuffers().at(groupName).get();
		buffer->SetBufferMaterial(iceMaterial_.GetMaterialSrvIndex(), static_cast<uint32_t>(RayInstanceMask::kRayMaskIce));
	}

	// 破砕状態を初期化
	damageController_.Initialize(model_);
	damageController_.SetWorldMatrix(worldTransform_.GetWorldMatrix());
	// 静的なチャンクをまとめたメッシュにも氷のマテリアルを設定する
	damageController_.SetStaticMeshMaterial(iceMaterial_.GetMaterialSrvIndex(), static_cast<uint32_t>(RayInstanceMask::kRayMaskIce));

	std::string subGroup = "";

	// パラメータ機能
	debugParameter_ = std::make_unique<DebugParameter>(name_);
	subGroup = "State";
	debugParameter_->Register("ColliderSize", colliderSize_, 0, subGroup);
	debugParameter_->Register("DamageAmount", damageAmount_, 0, subGroup);
	debugParameter_->Register("CraterRadius", craterRadius_, 0, subGroup);
	debugParameter_->Register("PlaneCount", planeCount_, 0, subGroup);

	debugParameter_->Register("BreakThreshold", damageController_.kBreakThreshold_, 0, subGroup);
	debugParameter_->Register("BreakDetachRadius", damageController_.kBreakDetachRadius_, 0, subGroup);
	debugParameter_->Register("MaxCrackOffset", damageController_.kMaxCrackOffset_, 0, subGroup);
	debugParameter_->Register("MaxCrackRotate", damageController_.kMaxCrackRotate_, 0, subGroup);
	debugParameter_->Register("NeighborCrackFactor", damageController_.kNeighborCrackFactor_, 0, subGroup);

	debugParameter_->Register("DentInwardBiasRatio", damageController_.kDentInwardBiasRatio_, 0, subGroup);
	debugParameter_->Register("MinDentRatio", damageController_.kMinDentRatio_, 0, subGroup);
	debugParameter_->Register("MaxDentRadiusToChunkRatio", damageController_.kMaxDentRadiusToChunkRatio_, 0, subGroup);
	// バネ物理
	subGroup = "Physics";
	debugParameter_->Register("CrackSpringStiffness", damageController_.kCrackSpringStiffness_, 0, subGroup);
	debugParameter_->Register("CrackDamping", damageController_.kCrackDamping_, 0, subGroup);
	debugParameter_->Register("CrackAngularSpringStiffness", damageController_.kCrackAngularSpringStiffness_, 0, subGroup);
	debugParameter_->Register("CrackAngularDamping", damageController_.kCrackAngularDamping_, 0, subGroup);
	debugParameter_->Register("CrackImpulseStrength", damageController_.kCrackImpulseStrength_, 0, subGroup);
	// 破片の落下、地面で跳ねる動き
	subGroup = "Debris";
	debugParameter_->Register("Gravity", damageController_.kDebrisGravity_, 0, subGroup);
	debugParameter_->Register("AngularSpeed", damageController_.kDebrisAngularSpeed_, 0, subGroup);
	debugParameter_->Register("BounceRestitution", damageController_.kBounceRestitution_, 0, subGroup);
	debugParameter_->Register("BounceFriction", damageController_.kBounceFriction_, 0, subGroup);
	debugParameter_->Register("GroundDrag", damageController_.kGroundDrag_, 0, subGroup);
	debugParameter_->Register("SleepSpeed", damageController_.kSleepSpeed_, 0, subGroup);
	debugParameter_->Register("MinUpSpeed", damageController_.kDebrisMinUpSpeed_, 0, subGroup);
	// 溶ける表現
	subGroup = "Melt";
	IceMaterial::IceMaterialData* iceData = iceMaterial_.GetMaterialData();
	debugParameter_->Register("MeltMinScaleXZ", meltMinScaleXZ_, 0, subGroup);
	debugParameter_->Register("MeltMinScaleY", meltMinScaleY_, 0, subGroup);
	debugParameter_->Register("FlowScale", iceData->meltFlowScale, 0, subGroup);
	debugParameter_->Register("FlowSpeed", iceData->meltFlowSpeed, 0, subGroup);
	debugParameter_->Register("FlowStrength", iceData->meltFlowStrength, 0, subGroup);
	debugParameter_->Register("DropScale", iceData->meltDropScale, 0, subGroup);
	debugParameter_->Register("DropDensity", iceData->meltDropDensity, 0, subGroup);
	debugParameter_->Register("WetSpecular", iceData->meltWetSpecular, 0, subGroup);

	debugParameter_->Apply();

	iceMaterial_.GetMaterialData()->dissolveThreshold = 0.2f;
}

void DestructibleObject::Initialize() {
	debugParameter_->Apply();
}

void DestructibleObject::Update() {

	debugParameter_->ApplyIfDirty();

	float deltaTime = FpsCounter::GetGameDeltaTime();

	// 溶ける進行
	UpdateMelt(deltaTime);

	// 更新
	if (meltAmount_ > 0.0f) {
		// 溶けて縮んだ形をSRTの前に掛ける
		const Transform& transform = worldTransform_.transform_;
		Matrix4x4 srt = Math::MakeWorldMatrixFromEulerRotation(transform.translate, transform.rotate, transform.scale);
		worldTransform_.UpdateWorldMatrix(MakeMeltMatrix() * srt);
	} else {
		worldTransform_.UpdateTransformMatrix();
	}
	collider_.SetWorldPosition(worldTransform_.GetWorldPosition());
	collider_.SetSize(colliderSize_);

	// マイクロ破片・凹んだチャンクのラスタライズ描画で使うワールド行列を渡す
	damageController_.SetWorldMatrix(worldTransform_.GetWorldMatrix());
	damageController_.Update(deltaTime);
}

void DestructibleObject::StartMelt(float duration) {
	meltDuration_ = std::max(duration, 0.001f);
	isMelting_ = meltAmount_ < 1.0f;
}

void DestructibleObject::ResetMelt() {
	isMelting_ = false;
	meltTime_ = 0.0f;
	SetMeltAmount(0.0f);
}

void DestructibleObject::SetMeltAmount(float amount) {
	meltAmount_ = std::clamp(amount, 0.0f, 1.0f);

	IceMaterial::IceMaterialData* iceData = iceMaterial_.GetMaterialData();
	iceData->meltAmount = meltAmount_;
	iceData->meltTime = meltTime_;

	// 溶けきったら当たり判定を切り、溶ける前に戻ったら自分で切った分だけ戻す
	if (meltAmount_ >= 1.0f && !isMeltColliderDisabled_) {
		// 元から切られていた当たり判定は、戻すときに勝手に入れないようにする
		isMeltColliderDisabled_ = collider_.IsActive();
		collider_.SetActive(false);
	} else if (meltAmount_ < 1.0f && isMeltColliderDisabled_) {
		collider_.SetActive(true);
		isMeltColliderDisabled_ = false;
	}
}

void DestructibleObject::UpdateMelt(float deltaTime) {
	if (meltAmount_ <= 0.0f && !isMelting_) {
		return;
	}

	// 水の流れは溶けている間ずっと動かす
	meltTime_ += deltaTime;

	float amount = meltAmount_;
	if (isMelting_) {
		amount += deltaTime / meltDuration_;
		if (amount >= 1.0f) {
			amount = 1.0f;
			isMelting_ = false;
		}
	}
	SetMeltAmount(amount);
}

Matrix4x4 DestructibleObject::MakeMeltMatrix() const {
	// 氷は表面から少しずつ溶けるので、残りが少なくなるほど縮む速さが上がって見えるようにする
	float t = meltAmount_ * meltAmount_;
	float scaleXZ = 1.0f + (meltMinScaleXZ_ - 1.0f) * t;
	float scaleY = 1.0f + (meltMinScaleY_ - 1.0f) * t;
	// 高さが0になると行列が潰れて逆行列が取れなくなるので、少しだけ残す
	scaleY = std::max(scaleY, 0.001f);
	scaleXZ = std::max(scaleXZ, 0.001f);

	// 地面に接している底面の中心を基準に縮め、浮かないようにする
	const AABB& aabb = model_->GetLocalAABB();
	Vector3 pivot = {
		(aabb.min.x + aabb.max.x) * 0.5f,
		aabb.min.y,
		(aabb.min.z + aabb.max.z) * 0.5f,
	};

	return Matrix4x4::MakeTranslateMatrix(Vector3(-pivot.x, -pivot.y, -pivot.z))
		* Matrix4x4::MakeScaleMatrix(Vector3(scaleXZ, scaleY, scaleXZ))
		* Matrix4x4::MakeTranslateMatrix(pivot);
}

void DestructibleObject::Draw() {

	// 溶けきったら何も描かない
	if (IsMelted()) {
		return;
	}

	FractureBreakState& breakState = damageController_.GetBreakState();

	// 静的なチャンクは内部の切断面を除いた1つのメッシュとしてレイトレで描画
	damageController_.FlushStaticMesh();
	GetRenderQueue()->SubmitRaytracingFractureStaticMesh(damageController_.GetStaticMesh(), worldTransform_);

	// ひびで揺れているチャンクだけ、事前分割された破片のまま個別にレイトレで描画
	if (breakState.HasIntact()) {
		GetRenderQueue()->SubmitRaytracingFracture(model_, breakState.Intact(), worldTransform_);
	}
	// マクロ破片は破壊イベントごとに積み上がったバッチ全てを描画する
	for (auto& batch : breakState.MacroDebrisBatches()) {
		GetRenderQueue()->SubmitRaytracingFracture(model_, *batch, worldTransform_);
	}

	// ランタイムでカットされた破片はラスタライズで描画
	if (breakState.HasMicroDebris() || breakState.HasDentedChunks()) {
		const auto& fractureChunks = model_->GetFractureChunks();
		if (!fractureChunks.empty()) {
			const auto& chunks = fractureChunks.begin()->second;
			Material* drawMaterial = model_->GetMaterial(chunks.front().materialName);

			// 積み上がったマイクロ破片バッチ全てを描画する
			for (auto& batch : breakState.MicroDebrisBatches()) {
				//GetRenderQueue()->SubmitRuntimeCutFragments(*batch, &drawMaterial->GetMaterialBuffer());
				GetRenderQueue()->SubmitRuntimeCutIceFragments(*batch, &iceMaterial_.GetMaterialBuffer());
			}

			// 付着したまま動的に凹んでいるチャンクを描画する
			for (auto& [chunkId, instance] : breakState.DentedChunks()) {
				//GetRenderQueue()->SubmitRuntimeCutFragments(*instance, &drawMaterial->GetMaterialBuffer());
				GetRenderQueue()->SubmitRuntimeCutIceFragments(*instance, &iceMaterial_.GetMaterialBuffer());
			}
		}
	}
}

void DestructibleObject::OnCollisionEnter(const GameEngine::CollisionResult& result) {
	// ワールド座標で渡ってくる衝突情報をローカル座標へ変換してから渡す
	Matrix4x4 inverseWorld = Matrix4x4::Inverse(worldTransform_.GetWorldMatrix());
	Vector3 localImpactPos = Matrix4x4::Transform(result.contactPosition, inverseWorld);
	Vector3 localImpactDirection = Matrix4x4::TransformNormal(result.contactNormal, inverseWorld);

	damageController_.ApplyChipDamage(localImpactPos, damageAmount_, craterRadius_, planeCount_,
		localImpactDirection, result.penetrationDepth);
}

void DestructibleObject::ApplyDamage(const Vector3& worldImpactPos, const Vector3& worldImpactDirection, float damageAmount, float craterRadius) {
	// ワールド座標をローカル座標へ変換してから渡す
	Matrix4x4 inverseWorld = Matrix4x4::Inverse(worldTransform_.GetWorldMatrix());
	Vector3 localImpactPos = Matrix4x4::Transform(worldImpactPos, inverseWorld);
	Vector3 localImpactDirection = Matrix4x4::TransformNormal(worldImpactDirection, inverseWorld);

	damageController_.ApplyChipDamage(localImpactPos, damageAmount, craterRadius, planeCount_,
		localImpactDirection, 0.0f);
}
