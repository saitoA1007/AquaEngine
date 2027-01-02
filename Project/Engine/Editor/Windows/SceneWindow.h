#pragma once
#include"Editor/Windows/IEditorWindow.h"
#include"Graphics/RenderPass/RenderPassController.h"
#include "Common/ScreenSize.h"

namespace GameEngine {

	class AddObjectBar;
	class DebugCamera;

	class SceneWindow : public IEditorWindow {
	public:

		SceneWindow(RenderPassController* renderPassController, AddObjectBar* addObjectBar, DebugCamera* debugCamera);

		void Draw(bool& isOpen) override;
		std::string GetName() const override { return "SceneView"; };

	private:
		GameEngine::RenderPassController* renderPassController_ = nullptr;
		AddObjectBar* addObjectBar_ = nullptr;
		DebugCamera* debugCamera_ = nullptr;
		// 固定したいアスペクト比
		const float kTargetAspect = kRenderAspect;
	};
}
