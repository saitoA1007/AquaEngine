#pragma once
#include <d3d12.h>
#include <dxcapi.h>
#include <wrl.h>
#include <iostream>
namespace GameEngine {

	/// <summary>
	/// DXCを使ってシェーダーをコンパイルするクラス
	/// </summary>
	class DXC final {
	public:

		/// <summary>
		/// 初期化
		/// </summary>
		void Initialize();

		/// <summary>
		/// シェーダーファイルを、指定したプロファイルとエントリーポイントでコンパイルする
		/// </summary>
		/// <param name="filePath">シェーダーファイルのパス</param>
		/// <param name="profile">シェーダーのプロファイル</param>
		/// <param name="entryPoint">エントリーポイント名</param>
		Microsoft::WRL::ComPtr<IDxcBlob> CompileShader(
			// CompilerするShaderファイルへのパス
			const std::wstring& filePath,
			// Compilerに使用するProfile
			const wchar_t* profile,
			const std::wstring& entryPoint = L"main");

		/// <summary>
		/// DXCのユーティリティを取得
		/// </summary>
		IDxcUtils* GetIDxcUtils() const { return dxcUtils_.Get(); }

		Microsoft::WRL::ComPtr<IDxcUtils> dxcUtils_;
		Microsoft::WRL::ComPtr<IDxcCompiler3> dxcCompiler_;
		Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler_;
	};
}