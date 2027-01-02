#pragma once
#ifdef _DEBUG
#include <d3d12.h>
#include <wrl.h>

/// <summary>
/// デバックレイヤーのエラー時の停止と、メッセージの抑制を設定するクラス
/// </summary>
class DXDebugger final {
public:

	void InitializeDebugLayer(ID3D12Device* device);
};
#endif

