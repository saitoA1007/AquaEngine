#pragma once
#include <vector>
#include "Graphics/PSO/DXC.h"

namespace GameEngine {

	/// <summary>
	/// レイトレ用シェーダーのコンパイル結果と、エクスポート名の一覧
	/// </summary>
	struct LibraryResult {
		Microsoft::WRL::ComPtr<IDxcBlob> blob;
		std::vector<std::wstring> exportNames;
	};

	/// <summary>
	/// レイトレ用のシェーダーライブラリをコンパイルするクラス
	/// </summary>
	class RayLibShaderCompiler {
	public:

		/// <summary>
		/// シェーダーのコンパイルに使うDXCを受け取る
		/// </summary>
		/// <param name="dxc">シェーダーのコンパイル機能</param>
		void Initialize(DXC* dxc);

		// シェーダーをコンパイルする
		LibraryResult CompileShader(const std::wstring& hlslPath);

	private:
		DXC* dxc_ = nullptr;

		const std::wstring kLibProfile = L"lib_6_6";

#ifdef _DEBUG
		const std::wstring csoDirectory_ = L"Resources/Shaders/Compiled/Debug/";
#else
		const std::wstring csoDirectory_ = L"Resources/Shaders/Compiled/Release/";
#endif

	private:

		// コンパイル済みBlobからエクスポート名を取得
		std::vector<std::wstring> ReflectExportNames(IDxcBlob* blob);

		/// <summary>
		/// HLSLのパスから、対応するCSOファイルのパスを求める
		/// </summary>
		/// <param name="hlslPath">HLSLファイルのパス</param>
		std::wstring GetCsoPath(const std::wstring& hlslPath) const;

		/// <summary>
		/// CSOファイルを読み込む、保存する。読み込めない場合はnullptrを返す
		/// </summary>
		/// <param name="csoPath">CSOファイルのパス</param>
		Microsoft::WRL::ComPtr<IDxcBlob> LoadCso(const std::wstring& csoPath);
		void SaveCso(const std::wstring& csoPath, IDxcBlob* blob);
	};
}