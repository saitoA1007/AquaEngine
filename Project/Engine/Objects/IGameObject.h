#pragma once
#include <cstdint>

namespace GameEngine {

	/// <summary>
	/// ゲームオブジェクトのインターフェース
	/// </summary>
	class IGameObject {
	public:
		virtual ~IGameObject() = default;

		virtual void Initialize() = 0;
		virtual void Update() = 0;
		virtual void Draw() = 0;
		virtual void DebugUpdate() = 0;

		// 更新処理順
		virtual int32_t GetUpdateOrder() const = 0;

		// 有効状態
		virtual bool IsActive() const = 0;
		virtual void SetActive(bool active) = 0;

		// 削除管理
		virtual bool IsDead() const = 0;
		virtual void Destroy() = 0;

	protected:
		IGameObject() = default;
		IGameObject(const IGameObject&) = delete;
		IGameObject& operator=(const IGameObject&) = delete;
	};
}
