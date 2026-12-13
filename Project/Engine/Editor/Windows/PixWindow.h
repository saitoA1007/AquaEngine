#pragma once
#include "Editor/Windows/IEditorWindow.h"
#include "Graphics/ImGui/ImGuiManager.h"

namespace GameEngine {

	/// <summary>
	/// PIXのGPUキャプチャを操作するエディタウィンドウ
	/// </summary>
	class PixWindow : public IEditorWindow {
	public:
		void Draw(bool& isOpen) override;
		std::string GetName() const override { return "PIXCapture"; }

	private:
		int captureFrameCount_ = 1;
	};
}
