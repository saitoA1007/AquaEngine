#pragma once
#include<d3d12.h>
#include<dxgidebug.h>
#include<dxgi1_6.h>
#include <wrl.h>

/// <summary>
/// 破棄される時に、解放されていないDirectXのリソースを報告する
/// </summary>
struct D3DResourceLeakChecker {
	/// <summary>
	/// 解放されていないDirectXのリソースを、デバッグ出力に表示する
	/// </summary>
	~D3DResourceLeakChecker() {
		// リソースリークチェック
		Microsoft::WRL::ComPtr<IDXGIDebug1> debug;
		if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&debug)))) {
			debug->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_ALL);
			debug->ReportLiveObjects(DXGI_DEBUG_APP, DXGI_DEBUG_RLO_ALL);
			debug->ReportLiveObjects(DXGI_DEBUG_D3D12, DXGI_DEBUG_RLO_ALL);
		}
	}
};
