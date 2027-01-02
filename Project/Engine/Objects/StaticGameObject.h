#pragma once
#include "Math/Geometry.h"
#include "Objects/GameObject.h"
#include "Objects/ModelComponent.h"
#include "Parameter/DebugParameter.h"
#include "Collision/Collider.h"

namespace GameEngine {

	/// <summary>
	/// マップ配置用の静的オブジェクト
	/// </summary>
	class StaticGameObject : public GameObject {
	public:
		/// <summary>
		/// オブジェクト名とモデルを受け取り、パラメータを登録する
		/// </summary>
		/// <param name="name">オブジェクト名</param>
		/// <param name="modelName">モデル名</param>
		/// <param name="model">使用するモデル</param>
		StaticGameObject(const std::string& name, const std::string& modelName, Model* model);

		~StaticGameObject() = default;

		//void Initialize() override;

		/// <summary>
		/// 更新処理
		/// </summary>
		void Update() override;

		/// <summary>
		/// デバック中も通常と同じ更新をおこなう
		/// </summary>
		void DebugUpdate() override;

		/// <summary>
		/// 描画処理
		/// </summary>
		void Draw() override;

	public:
		// 名前を取得
		const std::string& GetName() const { return name_; }
		// 使用しているモデル名を取得
		const std::string& GetModelName() const { return modelName_; }

		// ワールド行列を取得
		WorldTransform& GetWorldTransform() { return modelComponent_.worldTransform_; }

		// オブジェクト選択用のAABBの当たり判定
		AABB GetSelectObjectAABB() const;

		/// <summary>
		/// 有効状態を設定し、パラメータの登録と解除を切り替える
		/// </summary>
		/// <param name="active">有効にするか</param>
		void SetActive(bool active) override {
			GameObject::SetActive(active);

			// 有効な間だけ、パラメータの編集画面に表示する
			if (IsActive()) {
				debugParame_->RegisterWorld("World", modelComponent_.worldTransform_);
			} else {
				debugParame_->RemoveGroup();
			}
		}

	private:
		ModelComponent modelComponent_;

		// パラメータ機能
		std::unique_ptr<GameEngine::DebugParameter> debugParame_;

		// 当たり判定
		std::unique_ptr<Collider> collider_;

		bool isActiveCollider_ = false;
		bool makedCollider_ = false;
		
		ColliderShapeData shapeData_;
		ShapeType currentShapeType_ = ShapeType::kSphere;

		std::string name_ = "None";
		// モデル名
		std::string modelName_ = "None";

	private:

		/// <summary>
		/// 設定した形状に合わせて、当たり判定を作成、破棄する
		/// </summary>
		void SetCollider();
	};
}
