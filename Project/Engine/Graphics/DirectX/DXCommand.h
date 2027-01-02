#pragma once
#include <d3d12.h>
#include <wrl.h>
#include "Graphics/DirectX/FrameContext.h"

namespace GameEngine {

	/// <summary>
	/// コマンドキュー、アロケータ、コマンドリストを管理するクラス
	/// </summary>
	class DXCommand final {
	public:

		DXCommand() = default;
		~DXCommand() = default;

		/// <summary>
		/// コマンドキュー、フレームごとのアロケータ、コマンドリストを作成する
		/// </summary>
		/// <param name="device">デバイス</param>
		void Initialize(ID3D12Device* device);

		/// <summary>
		/// コマンドリストの記録を確定させる。全てのコマンドを積んでから呼ぶ
		/// </summary>
		void Close();

		// メインのコマンドリストを実行する。preCommandListがあれば先に別のExecuteで実行する
		void Execute(ID3D12CommandList* preCommandList = nullptr);

		// 指定したフレームスロットのアロケータでコマンドリストを準備する
		void Reset(uint32_t frameIndex);

		/// <summary>
		/// コマンドキューを取得
		/// </summary>
		ID3D12CommandQueue* GetQueue() const { return commandQueue_.Get(); }

		/// <summary>
		/// コマンドリストを取得
		/// </summary>
		ID3D12GraphicsCommandList4* GetCommandList() const { return commandList_.Get(); }

	private:

		Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue_;
		// フレームスロットごとのコマンドアロケータ
		Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocators_[kFrameCount];
		Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList4> commandList_;
	};
}
