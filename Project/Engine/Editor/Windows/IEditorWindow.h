#pragma once
#include<string>

namespace GameEngine {

	/// <summary>
	/// エディタウィンドウのインターフェース
	/// </summary>
	class IEditorWindow {
	public:
		virtual ~IEditorWindow() = default;

		/// <summary>
		/// ウィンドウを描画する
		/// </summary>
		/// <param name="isOpen">表示状態。閉じるボタンが押されたらfalseになる</param>
		virtual void Draw(bool& isOpen) = 0;

		/// <summary>
		/// ウィンドウ名を取得する
		/// </summary>
		virtual std::string GetName() const = 0;

	protected:
		IEditorWindow() = default;
		IEditorWindow(const IEditorWindow&) = delete;
		IEditorWindow& operator=(const IEditorWindow&) = delete;
	};

	/// <summary>
	/// 独自のUndo/Redo・保存のショートカットを持つウィンドウの管理
	/// そのウィンドウがフォーカスされている間は、シーン全体のショートカットを無効にする
	/// </summary>
	namespace EditorShortcut {
		// 最後にフォーカスが報告されたフレーム
		inline int gLocalFocusFrame = -100;

		// フォーカス中であることを報告する
		inline void ReportLocalFocus(int frameCount) { gLocalFocusFrame = frameCount; }

		// 直前のフレームまでにフォーカスが報告されていればtrue
		inline bool IsLocalWindowFocused(int frameCount) { return gLocalFocusFrame >= frameCount - 1; }
	}
}
