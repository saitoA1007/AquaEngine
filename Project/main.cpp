#include "pch.h"
#include "Engine.h"
#include "ResourceLeakChecker.h"
#include "Application/Scene/Register/SetUpScenes.h"

/// <summary>
/// アプリケーションのエントリーポイント
/// </summary>
/// <param name="hInstance">アプリケーションのインスタンスハンドル</param>
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
	// リソースチェックのデバック
	D3DResourceLeakChecker leakCheck;

	// エンジンの実行を開始
	std::unique_ptr<GameEngine::Engine> engine = std::make_unique<GameEngine::Engine>();
	engine->RunEngine(hInstance, SetupScenes);
	return 0;
}