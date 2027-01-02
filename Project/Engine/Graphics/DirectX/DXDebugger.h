#pragma once
#ifdef _DEBUG
#include <d3d12.h>
#include <wrl.h>

/// <summary>
/// デバックレイヤーのエラー時の停止と、メッセージの抑制を設定するクラス
/// </summary>
class DXDebugger final {
public:

	/// <summary>
	/// DirectX12のエラーが出た時に停止するように設定し、不要なメッセージを抑制する
	/// </summary>
	/// <param name="device">デバイス</param>
	void InitializeDebugLayer(ID3D12Device* device);
};
#endif

