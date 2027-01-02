#pragma once
#include "Editor/Command/IEditorCommand.h"
#include "Objects/StaticGameObjectManager.h"
#include "Math/Transform.h"

namespace GameEngine {

	// ============================================================
	// オブジェクト生成コマンド
	// ============================================================
	class AddObjectCommand : public IEditorCommand {
	public:
		/// <summary>
		/// 追加するオブジェクトの名前とモデル名を受け取る
		/// </summary>
		/// <param name="manager">静的オブジェクトの管理機能</param>
		/// <param name="objectName">オブジェクト名</param>
		/// <param name="modelName">使用するモデルの名前</param>
		AddObjectCommand(StaticGameObjectManager* manager, std::string objectName, std::string modelName)
			: manager_(manager), objectName_(std::move(objectName)), modelName_(std::move(modelName)) {}

		/// <summary>
		/// オブジェクトを生成する。やり直しの時は論理削除したオブジェクトを復元する
		/// </summary>
		void Execute() override {
			if (!hasCreated_) {
				// 新規にオブジェクトを生成
				objectId_ = manager_->AddObject(objectName_, modelName_);
				hasCreated_ = true;
			} else {
				// すでに生成済みのデータを再アクティブ化する
				manager_->RestoreObject(objectId_);
			}
		}

		/// <summary>
		/// 追加したオブジェクトを論理削除する
		/// </summary>
		void Undo() override {
			manager_->ReleaseObject(objectId_);
		}

		/// <summary>
		/// 追加したオブジェクトのIDを取得
		/// </summary>
		uint32_t GetObjectId() const { return objectId_; }

	private:
		StaticGameObjectManager* manager_;
		std::string objectName_;
		std::string modelName_;
		uint32_t objectId_ = 0;
		bool hasCreated_ = false;
	};

	// ============================================================
	// オブジェクト削除コマンド
	// ============================================================
	class DeleteObjectCommand : public IEditorCommand {
	public:
		/// <summary>
		/// 削除するオブジェクトのIDを受け取る
		/// </summary>
		/// <param name="manager">静的オブジェクトの管理機能</param>
		/// <param name="objectId">削除するオブジェクトのID</param>
		DeleteObjectCommand(StaticGameObjectManager* manager, uint32_t objectId)
			: manager_(manager), objectId_(objectId) {}

		/// <summary>
		/// オブジェクトを論理削除する
		/// </summary>
		void Execute() override {
			manager_->ReleaseObject(objectId_);
		}

		/// <summary>
		/// 論理削除したオブジェクトを復元する
		/// </summary>
		void Undo() override {
			manager_->RestoreObject(objectId_);
		}

	private:
		StaticGameObjectManager* manager_;
		uint32_t objectId_;
	};

	// ============================================================
	// オブジェクトの移動、回転、拡縮コマンド
	// ============================================================
	class TransformObjectCommand : public IEditorCommand {
	public:
		/// <summary>
		/// 対象のオブジェクトのIDと、変更前後のSRTを受け取る
		/// </summary>
		/// <param name="manager">静的オブジェクトの管理機能</param>
		/// <param name="objectId">対象のオブジェクトのID</param>
		/// <param name="before">変更前のSRT</param>
		/// <param name="after">変更後のSRT</param>
		TransformObjectCommand(StaticGameObjectManager* manager, uint32_t objectId, const Transform& before, const Transform& after)
			: manager_(manager), objectId_(objectId), before_(before), after_(after) {}

		/// <summary>
		/// 変更後のSRTを適応する。Undoでは変更前のSRTに戻す
		/// </summary>
		void Execute() override { Apply(after_); }
		void Undo() override { Apply(before_); }

	private:
		StaticGameObjectManager* manager_;
		uint32_t objectId_;
		Transform before_;
		Transform after_;

	private:
		/// <summary>
		/// 指定したSRTをオブジェクトに反映する
		/// </summary>
		/// <param name="snapshot">反映するSRT</param>
		void Apply(const Transform& snapshot) {
			// 操作後に削除されている場合があるため、IDからオブジェクトを探し直す
			StaticGameObject* obj = manager_->GetStaticObject(objectId_);
			if (obj == nullptr) {
				return;
			}
			WorldTransform& world = obj->GetWorldTransform();
			world.transform_.translate = snapshot.translate;
			world.transform_.rotate = snapshot.rotate;
			world.transform_.scale = snapshot.scale;
			world.UpdateTransformMatrix();
		}
	};
}