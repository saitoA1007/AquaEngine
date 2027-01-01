#include "pch.h"
#include "Objects/ModelComponent.h"
#include "3D/Model/Model.h"
#include "Renderer/Queue/RenderQueue.h"
using namespace GameEngine;

ModelComponent::ModelComponent(Model* model) {
	model_ = model;
	worldTransform_.Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} });

	// モデルからマテリアル情報を取得
	auto& meshes = model_->GetMeshes();
	uint32_t meshNum = static_cast<uint32_t>(meshes.size());

	// 参照用
	refBuffers_.resize(meshNum);
	defaultMaterials_.resize(meshNum);
	for (size_t i = 0; i < meshNum; ++i) {
		Material* material = model_->GetMaterial(meshes[i]->GetMaterialName());
		auto data = material->GetMaterialData();
		// マテリアルを作成
		defaultMaterials_[i].Initialize(data->color, {1.0f,1.0f,1.0f}, data->shininess, data->enableLighting);
		materialData_ = defaultMaterials_[i].GetMaterialData();

		materialData_->textureHandle = data->textureHandle;
		materialData_->roughness = data->roughness;
		materialData_->metallic = data->metallic;

		refBuffers_[i].Create();
		refBuffers_[i].SetBufferMaterial(0, defaultMaterials_[i].GetMaterialSrvIndex());
	}
}

void ModelComponent::Update() {
	
	// 行列を更新
	worldTransform_.UpdateTransformMatrix();
}

void ModelComponent::Draw(RenderQueue* renderQueue, const Draw3dType& drawType, const std::string& passName) {

	switch (drawType)
	{
	case GameEngine::Draw3dType::kDefault:
		renderQueue->SubmitModel(model_, worldTransform_, materialData_->color.w, &defaultMaterials_[0].GetMaterialBuffer(), passName);
		break;

	case GameEngine::Draw3dType::kDefaultAdd:
		renderQueue->SubmitAddModel(model_, worldTransform_, materialData_->color.w, &defaultMaterials_[0].GetMaterialBuffer(), passName);
		break;

	case GameEngine::Draw3dType::kAnimation:
		renderQueue->SubmitAnimation(model_, worldTransform_, materialData_->color.w, &defaultMaterials_[0].GetMaterialBuffer(), passName, animator_);
		break;

	case GameEngine::Draw3dType::kShadowMap:
		renderQueue->SubmitShadowMap(model_, worldTransform_);
		break;

	case GameEngine::Draw3dType::kInstancing:
	case GameEngine::Draw3dType::kInstancingAdd:
	case GameEngine::Draw3dType::kGrid:
	case GameEngine::Draw3dType::kSkybox:
	default:
		break;
	}
}

void ModelComponent::DrawRaytracing(RenderQueue* renderQueue) {
	// レイトレによる描画
	renderQueue->SubmitRaytracingModel(model_, worldTransform_, &refBuffers_, animator_);
}