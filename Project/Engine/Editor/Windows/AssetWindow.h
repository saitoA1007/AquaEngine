#pragma once
#include <vector>
#include <filesystem>
#include "Editor/Windows/IEditorWindow.h"
#include <d3d12.h>

namespace GameEngine {

	// 前方宣言
	class TextureManager;

	/// <summary>
	/// Resourcesフォルダの中身を一覧表示するエディタウィンドウ
	/// </summary>
	class AssetWindow : public IEditorWindow {
	public:
		/// <summary>
		/// アイコンに使うテクスチャを取得する
		/// </summary>
		/// <param name="textureManager">テクスチャの管理機能</param>
		AssetWindow(TextureManager* textureManager);

		/// <summary>
		/// アセットの一覧のウィンドウを描画する
		/// </summary>
		/// <param name="isOpen">ウィンドウの表示状態。閉じるボタンが押されるとfalseになる</param>
		void Draw(bool& isOpen) override;

		/// <summary>
		/// ウィンドウ名を取得する
		/// </summary>
		std::string GetName() const override { return "Asset"; };

	private:
		TextureManager* textureManager_ = nullptr;

		const std::filesystem::path kResourcesPath = "Resources";
		// 現在開いているフォルダ
		std::filesystem::path selectedPath_ = "Resources";

		// 画像ハンドル
		D3D12_GPU_DESCRIPTOR_HANDLE folderIconTextureHandle_{};
		D3D12_GPU_DESCRIPTOR_HANDLE meshIconTextureHandle_{};
		D3D12_GPU_DESCRIPTOR_HANDLE jsonIconTextureHandle_{};

		// エラーハンドル
		D3D12_GPU_DESCRIPTOR_HANDLE errorTextureHandle_{};

	private:

		// フォルダ階層を再帰的にツリー表示する
		void RenderDirectoryTree(const std::filesystem::path& path);

		// 選択されたフォルダの中身をグリッド表示する
		void RenderContentArea();
	};
}
