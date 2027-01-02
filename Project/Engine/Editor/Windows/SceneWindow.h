#pragma once
#include"Editor/Windows/IEditorWindow.h"
#include"Graphics/RenderPass/RenderPassController.h"
#include "Common/ScreenSize.h"

namespace GameEngine {

	class AddObjectBar;
	class DebugCamera;

	/// <summary>
	/// シーンの描画結果を表示するエディタウィンドウ
	/// </summary>
	class SceneWindow : public IEditorWindow {
	public:

		/// <summary>
		/// シーンの表示に使う機能を受け取る
		/// </summary>
		/// <param name="renderPassController">レンダーパスの管理機能</param>
		/// <param name="addObjectBar">オブジェクトを追加するメニュー</param>
		/// <param name="debugCamera">デバックカメラ</param>
		SceneWindow(RenderPassController* renderPassController, AddObjectBar* addObjectBar, DebugCamera* debugCamera);

		/// <summary>
		/// シーンの描画結果を表示するウィンドウを描画する
		/// </summary>
		/// <param name="isOpen">ウィンドウの表示状態。閉じるボタンが押されるとfalseになる</param>
		void Draw(bool& isOpen) override;

		/// <summary>
		/// ウィンドウ名を取得する
		/// </summary>
		std::string GetName() const override { return "SceneView"; };

	private:
		GameEngine::RenderPassController* renderPassController_ = nullptr;
		AddObjectBar* addObjectBar_ = nullptr;
		DebugCamera* debugCamera_ = nullptr;
		// 固定したいアスペクト比
		const float kTargetAspect = kRenderAspect;
	};
}
