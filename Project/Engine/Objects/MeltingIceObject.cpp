#include "pch.h"
#define NOMINMAX
#include "Objects/MeltingIceObject.h"
#include "Common/FpsCounter.h"
#include <algorithm>
#include <chrono>
using namespace GameEngine;

namespace {
	/// <summary>
	/// 開始時刻からの経過時間をミリ秒で取得する
	/// </summary>
	/// <param name="start">計測の開始時刻</param>
	float ElapsedMilliseconds(std::chrono::steady_clock::time_point start) {
		return std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();
	}
}

MeltingIceObject::MeltingIceObject(const std::string& name, Model* model, uint32_t resolution) {
	name_ = name;

	// モデルの全メッシュの三角形を集めてSDFを作る
	std::vector<Vector3> positions;
	std::vector<uint32_t> indices;
	for (const auto& mesh : model->GetMeshes()) {
		mesh->ReadTriangles(positions, indices);
	}
	auto start = std::chrono::steady_clock::now();
	volume_.Bake(positions, indices, resolution);
	volume_.BuildMeltWeights(meltShape_);
	bakeMilliseconds_ = ElapsedMilliseconds(start);

	// レイトレ用の参照を作り、氷のマテリアルを使う
	mesh_.Initialize();
	mesh_.SetMaterial(iceMaterial_.GetMaterialSrvIndex(), static_cast<uint32_t>(RayInstanceMask::kRayMaskIce));

	// SDFから作ったメッシュはなめらかなので、削り出しの凹凸は控えめにする
	iceMaterial_.GetMaterialData()->dissolveThreshold = 0.2f;

	RebuildMesh();
}

void MeltingIceObject::Initialize() {
	worldTransform_.UpdateTransformMatrix();
}

void MeltingIceObject::StartMelt(float duration) {
	meltDuration_ = std::max(duration, 0.001f);
	isMelting_ = meltAmount_ < 1.0f;
}

void MeltingIceObject::ResetMelt() {
	isMelting_ = false;
	meltTime_ = 0.0f;
	SetMeltAmount(0.0f);
}

void MeltingIceObject::SetMeltAmount(float amount) {
	meltAmount_ = std::clamp(amount, 0.0f, 1.0f);
	// 手で動かしたときはすぐに形へ反映する
	rebuildTimer_ = rebuildInterval_;
}

void MeltingIceObject::ApplyMeltShape() {
	volume_.BuildMeltWeights(meltShape_);
	// 溶け方が変わったので、同じ溶けた割合でも作り直す
	builtAmount_ = -1.0f;
	rebuildTimer_ = rebuildInterval_;
}

void MeltingIceObject::Update() {
	float deltaTime = FpsCounter::GetGameDeltaTime();

	// 溶ける進行
	if (isMelting_) {
		meltAmount_ += deltaTime / meltDuration_;
		if (meltAmount_ >= 1.0f) {
			meltAmount_ = 1.0f;
			isMelting_ = false;
		}
	}
	if (meltAmount_ > 0.0f) {
		meltTime_ += deltaTime;
	}

	// 表面を流れる水と水滴はシェーダー側で描く
	IceMaterial::IceMaterialData* data = iceMaterial_.GetMaterialData();
	data->meltAmount = meltAmount_;
	data->meltTime = meltTime_;

	// 溶けた割合が変わっていれば、決めた間隔でメッシュを作り直す。溶けきった時と元に戻した時はすぐ作り直す
	rebuildTimer_ += deltaTime;
	bool changed = meltAmount_ != builtAmount_;
	bool isEnd = meltAmount_ <= 0.0f || meltAmount_ >= 1.0f;
	if (changed && (rebuildTimer_ >= rebuildInterval_ || isEnd)) {
		RebuildMesh();
	}

	worldTransform_.UpdateTransformMatrix();
}

void MeltingIceObject::Draw() {
	// 作り直した形をGPUへ反映する
	mesh_.FlushIfDirty();
	GetRenderQueue()->SubmitRaytracingMeltingIce(mesh_, worldTransform_);
}

void MeltingIceObject::RebuildMesh() {
	// 溶け具合に合わせて、SDFからメッシュを作り直す。かかった時間も計測する
	auto start = std::chrono::steady_clock::now();
	std::vector<VertexData> vertices;
	std::vector<uint32_t> indices;
	volume_.Extract(meltAmount_, keepOnGround_, vertices, indices);
	mesh_.SetGeometry(std::move(vertices), std::move(indices));
	extractMilliseconds_ = ElapsedMilliseconds(start);

	// 次に作り直すかを判断するため、作成時の溶け具合を記録
	builtAmount_ = meltAmount_;
	rebuildTimer_ = 0.0f;
}
