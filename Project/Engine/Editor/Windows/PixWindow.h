#pragma once
#include "Editor/Windows/IEditorWindow.h"
#include "Graphics/ImGui/ImGuiManager.h"

namespace GameEngine {

	/// <summary>
	/// PIXのGPUキャプチャを操作するエディタウィンドウ
	/// </summary>
	class PixWindow : public IEditorWindow {
	public:
		/// <summary>
		/// PIXのキャプチャを操作するウィンドウを描画する
		/// </summary>
		/// <param name="isOpen">ウィンドウの表示状態。閉じるボタンが押されるとfalseになる</param>
		void Draw(bool& isOpen) override;

		/// <summary>
		/// ウィンドウ名を取得する
		/// </summary>
		std::string GetName() const override { return "PIXCapture"; }

	private:
		int captureFrameCount_ = 1;
	};
}
