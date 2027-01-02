#pragma once
#include <memory>
#include "Objects/GameObject.h"
#include "Collision/Collider.h"
#include "3D/Model/Model.h"
#include "3D/Transform/WorldTransform.h"
#include "3D/Material/IceMaterial.h"
#include "Parameter/DebugParameter.h"
#include "3D/Fracture/FractureDamageController.h"

namespace GameEngine {

	/// <summary>
	/// 破壊オブジェクト
	/// </summary>
	class DestructibleObject : public GameObject {
	public:
		/// <summary>
		/// モデルと当たり判定の種類を受け取り、破壊の管理とパラメータを設定する
		/// </summary>
		/// <param name="name">オブジェクト名</param>
		/// <param name="model">破壊用に分割したモデル</param>
		/// <param name="colliderId">当たり判定の種類のID</param>
		/// <param name="colliderAttribute">当たり判定の属性</param>
		DestructibleObject(const std::string& name, Model* model, uint32_t colliderId, uint32_t colliderAttribute);

		~DestructibleObject() = default;

		// 初期化処理
		void Initialize() override;

		// 更新処理
		void Update() override;

		// 描画処理
		void Draw() override;

	public:

		// 静的な破片を元の位置へ戻し、無傷の状態へ復元するアニメーションを開始する
		void Reassemble() { damageController_.BeginReassembly(); }

		// 元に戻るアニメーションを再生中か
		bool IsReassembling() const { return damageController_.IsReassembling(); }

		// 破片を全て消し、すぐに無傷の状態へ戻す。溶けた状態も元に戻す
		void ResetToIntact() {
			damageController_.ResetToIntact();
			ResetMelt();
		}

		/// <summary>
		/// 溶け始める。今の溶けた割合から続けて溶けていく
		/// </summary>
		/// <param name="duration">溶け始めから溶けきるまでの秒数</param>
		void StartMelt(float duration);

		// 溶けるのを止める。溶けた割合はそのまま残る
		void StopMelt() { isMelting_ = false; }

		// 溶けた状態を消して、溶ける前の氷に戻す
		void ResetMelt();

		// 溶けた割合を直接設定する(0~1)
		void SetMeltAmount(float amount);

		// 溶けた割合(0~1)
		float GetMeltAmount() const { return meltAmount_; }

		// 溶けている途中か
		bool IsMelting() const { return isMelting_; }

		// 溶けきったか
		bool IsMelted() const { return meltAmount_ >= 1.0f; }

		// 最下層のチャンクをアンカーとして切り離さないようにするか
		void SetUseAnchor(bool isUse) { damageController_.SetUseAnchor(isUse); }

		// 破片が跳ねる地面の高さ(ワールド座標)を設定する
		void SetGroundHeight(float worldY) { damageController_.SetGroundHeight(worldY); }

		/// <summary>
		/// ワールド座標で指定した位置にダメージを与える
		/// </summary>
		/// <param name="worldImpactPos">当たった位置</param>
		/// <param name="worldImpactDirection">当たった方向</param>
		/// <param name="damageAmount">与えるダメージ</param>
		/// <param name="craterRadius">ダメージを与える範囲</param>
		void ApplyDamage(const Vector3& worldImpactPos, const Vector3& worldImpactDirection, float damageAmount, float craterRadius);

		// チャンクの破壊された割合
		float GetDestroyedRatio() const { return damageController_.GetDestroyedRatio(); }

		// 当たり判定の設定
		void SetIsColliderActive(bool isActive) {
			collider_.SetActive(isActive);
		}

		// 当たり判定のコールバック関数
		void OnCollisionEnter(const GameEngine::CollisionResult& result);

	public:

		// ワールド行列
		WorldTransform worldTransform_;

		// 当たり判定のサイズ
		Vector3 colliderSize_ = { 2.5f, 2.5f, 2.5f };

		// 与えるダメージ
		float damageAmount_ = 2.0f;
		// ダメージを与える範囲
		float craterRadius_ = 2.0f;
		// 切る数
		int planeCount_ = 8;

		// 氷のマテリアル
		IceMaterial iceMaterial_;

		// 溶けきったときの横幅の倍率。溶けるほど低く平たく潰れていく
		float meltMinScaleXZ_ = 0.6f;
		// 溶けきったときの高さの倍率
		float meltMinScaleY_ = 0.0f;

	private:

		// 溶ける進行と、溶けた形、マテリアルへの反映
		void UpdateMelt(float deltaTime);

		// 溶けて縮んだ形にする行列
		Matrix4x4 MakeMeltMatrix() const;

	private:
		// 名前
		std::string name_ = "noName";

		// モデル
		Model* model_ = nullptr;

		// aabbの当たり判定
		AABBCollider collider_;

		// コライダー生成時に渡す識別情報
		uint32_t colliderId_ = 0;
		uint32_t colliderAttribute_ = 0;

		// ダメージ判定、破砕伝播、爆発、ひび割れ物理
		FractureDamageController damageController_;

		// 溶けた割合。0で溶けていない、1で溶けきった
		float meltAmount_ = 0.0f;
		// 溶けている途中か
		bool isMelting_ = false;
		// 溶け始めから溶けきるまでの秒数
		float meltDuration_ = 5.0f;
		// 水の流れを動かすための経過時間
		float meltTime_ = 0.0f;
		// 溶けきって当たり判定を切ったか
		bool isMeltColliderDisabled_ = false;

		// パラメータ機能
		std::unique_ptr<DebugParameter> debugParameter_;
	};
}
