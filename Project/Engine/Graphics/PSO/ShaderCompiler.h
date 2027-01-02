#pragma once
#include "Graphics/PSO/DXC.h"
#include <string>

namespace GameEngine {

	/// <summary>
	/// シェーダーの種類に合わせてコンパイルし、結果をcsoファイルに保存するクラス
	/// </summary>
	class ShaderCompiler {
	public:

		// コンパイルするシェーダータイプ
		enum class Type {
			kVS,
			kPS,
			kCS,

			kCount
		};

		/// <summary>
		/// 初期化
		/// </summary>
		/// <param name="dxc"></param>
		void Initialize(DXC* dxc);

		// シェーダーをコンパイルする
		Microsoft::WRL::ComPtr<IDxcBlob> CompileShader(Type type, const std::wstring& path);

		// マテリアル用に生成したhlslをファイルに書き出してコンパイルする
		Microsoft::WRL::ComPtr<IDxcBlob> CompileMaterialHlsl(const std::string& hlslSource, const std::wstring& materialName);

	private:

		DXC* dxc_ = nullptr;

		// コンパイルタイプ
		std::wstring compileTypes_[static_cast<size_t>(Type::kCount)] = {
			L"vs_6_6",
			L"ps_6_6",
			L"cs_6_6",
		};

		// csoファイルのディレクトリパス
#ifdef _DEBUG
		const std::wstring csoDirectory_ = L"Resources/Shaders/Compiled/Debug/";
#else
		const std::wstring csoDirectory_ = L"Resources/Shaders/Compiled/Release/";
#endif

		// 生成するファイルパス
		const std::wstring generatedHlslDirectory_ = L"Resources/Shaders/Material/Generated/";

	private:

		/// <summary>
		/// HLSLからCSOを生成
		/// </summary>
		std::wstring GetCsoPath(const std::wstring& hlslPath);

		/// <summary>
		/// CSOファイルを読み込む
		/// </summary>
		Microsoft::WRL::ComPtr<IDxcBlob> LoadCsoFile(const std::wstring& csoPath);

		/// <summary>
		/// CSOファイルに保存
		/// </summary>
		void SaveCsoFile(const std::wstring& csoPath, IDxcBlob* blob);

		/// <summary>
		/// HLSLをコンパイルしてCSOとして保存
		/// </summary>
		Microsoft::WRL::ComPtr<IDxcBlob> CompileAndSave(Type type, const std::wstring& hlslPath);

		/// <summary>
		/// 生成したHLSLをファイルに書き出す
		/// </summary>
		/// <param name="hlslPath"></param>
		/// <param name="source"></param>
		void WriteGeneratedHlsl(const std::wstring& hlslPath, const std::string& source);
	};
}