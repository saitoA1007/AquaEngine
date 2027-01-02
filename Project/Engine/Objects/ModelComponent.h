#pragma once
#include <vector>
#include "Renderer/Queue/DrawRequest.h"
#include "3D/Transform/WorldTransform.h"
#include "3D/Material/Material.h"
#include "Graphics/Buffers/RefBuffer.h"

namespace GameEngine {

	// 前方宣言
	class RenderQueue;
	class Animator;

	/// <summary>
	/// モデルのデータから加工をおこなう
	/// </summary>
	class ModelComponent {
	public:
		// モデルを受け取り、マテリアルと参照用データを作成する
		ModelComponent(Model* model);

		// 更新処理
		void Update();

		// 描画処理
		void Draw(RenderQueue* renderQueue, const Draw3dType& drawType = Draw3dType::kDefault, const std::string& passName = "DefaultPass");

		// レイトレによる描画
		void DrawRaytracing(RenderQueue* renderQueue);

	public:

		// 参照値を設定
		void SetRefType(uint32_t type, uint32_t i = 0) {
			refBuffers_[i].SetType(type);
		}

		// 参照するマテリアルを設定
		void SetBufferMaterial(uint32_t type, uint32_t srvIndex, uint32_t i = 0) {
			refBuffers_[i].SetBufferMaterial(type, srvIndex);
		}

		// ヒットグループを設定
		void SetHitGroup(uint32_t hitGroupIndex, uint32_t i = 0) {
			refBuffers_[i].SetHitGroupIndex(hitGroupIndex);
		}

		// 氷のマテリアルとヒットグループを設定
		void SetIceMaterial(uint32_t srvIndex, uint32_t i = 0) {
			SetBufferMaterial(static_cast<uint32_t>(BufferType::kDefalutMaterial), srvIndex, i);
			SetHitGroup(static_cast<uint32_t>(HitGroupIndex::kIceModel), i);
		}

		// レイキャスト時のフィルタリング用マスクを設定
		void SetInstanceMask(uint32_t mask, uint32_t i = 0) {
			refBuffers_[i].SetInstanceMask(mask);
		}

		// この個体を動かすアニメーターを設定
		void SetAnimator(Animator* animator) { animator_ = animator; }

		// 使用しているモデルを取得
		const Model* GetModel() const { return model_; }

	public:

		// モデルが持つワールド行列
		WorldTransform worldTransform_;

		// マテリアルデータ
		Material::MaterialData* materialData_ = nullptr;

	private:
		// モデルデータ
		Model* model_ = nullptr;

		// 標準のマテリアル
		std::vector<Material> defaultMaterials_;

		// 参照用
		std::vector<RefBuffer> refBuffers_;

		// 個体ごとのアニメーション
		Animator* animator_ = nullptr;
	};
}

