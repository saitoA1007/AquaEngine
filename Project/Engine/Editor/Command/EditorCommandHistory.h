#pragma once
#include <deque>
#include <memory>
#include <utility>
#include "Editor/Command/IEditorCommand.h"

namespace GameEngine {

	/// <summary>
	/// エディタ操作のUndo、Redoの履歴を管理するクラス
	/// </summary>
	class EditorCommandHistory {
	public:
		// コマンドを実行して履歴に積む
		void Execute(std::unique_ptr<IEditorCommand> command) {
			// 実行して履歴に積む。新しい操作をしたらやり直しの履歴は無効になる
			command->Execute();
			undoStack_.push_back(std::move(command));
			redoStack_.clear();

			// 履歴が無制限に伸びないよう上限を設ける
			while (undoStack_.size() > kMaxHistory) {
				undoStack_.pop_front();
			}
		}

		/// <summary>
		/// 直前の操作を取り消す。Redoでは取り消した操作をやり直す
		/// </summary>
		void Undo() {
			if (undoStack_.empty()) {
				return;
			}
			std::unique_ptr<IEditorCommand> command = std::move(undoStack_.back());
			undoStack_.pop_back();
			command->Undo();
			redoStack_.push_back(std::move(command));
		}

		void Redo() {
			if (redoStack_.empty()) {
				return;
			}
			std::unique_ptr<IEditorCommand> command = std::move(redoStack_.back());
			redoStack_.pop_back();
			command->Execute();
			undoStack_.push_back(std::move(command));
		}

		/// <summary>
		/// 取り消し、やり直しができるか
		/// </summary>
		/// <returns>実行できる操作があればtrue</returns>
		bool CanUndo() const { return !undoStack_.empty(); }
		bool CanRedo() const { return !redoStack_.empty(); }

		// シーンを開き直す時などに履歴をリセットする
		void Clear() {
			undoStack_.clear();
			redoStack_.clear();
		}

	private:
		static constexpr size_t kMaxHistory = 50;

		std::deque<std::unique_ptr<IEditorCommand>> undoStack_;
		std::deque<std::unique_ptr<IEditorCommand>> redoStack_;
	};
}

