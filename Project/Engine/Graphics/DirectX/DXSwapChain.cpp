#include "pch.h"
#include"Graphics/DirectX/DXSwapChain.h"
#include<cassert>
#include"Common/LogManager.h"
#include"Graphics/DirectX/FrameContext.h"

using namespace GameEngine;

// ImGuiはスワップチェーンの枚数を処理中のフレーム数として使うため、フレーム数以上の枚数が必要
static_assert(kFrameCount <= 2, "kFrameCountを増やす場合はスワップチェーンとDXRenderTargetの枚数も増やすこと");

void DXSwapChain::Initialize(HWND hwnd, uint32_t width, uint32_t height, IDXGIFactory7* dxgiFactory, ID3D12CommandQueue* commandQueue) {

    LogManager::GetInstance().Log("Start　Create SwapChain");

    // スワップチェーンを生成する
    swapChainDesc_.Width = width;                       // 画面の幅。ウィンドウのクライアント領域を同じものにしておく
    swapChainDesc_.Height = height;                     // 画面の高さ。ウィンドウのクライアント領域同じものにしておく
    swapChainDesc_.Format = DXGI_FORMAT_R8G8B8A8_UNORM; // 色の形式
    swapChainDesc_.SampleDesc.Count = 1;  // マルチサンプル
    swapChainDesc_.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;  // 描画をターゲットとして利用する
    swapChainDesc_.BufferCount = 2;  // ダブルバッファー
    swapChainDesc_.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;  // モニタに映ったら、中身を破棄

    // コマンドキュー、ウィンドウハンドル、設定を渡して生成する
    HRESULT hr = dxgiFactory->CreateSwapChainForHwnd(commandQueue, hwnd, &swapChainDesc_, nullptr, nullptr, reinterpret_cast<IDXGISwapChain1**>(swapChain_.ReleaseAndGetAddressOf()));
    assert(SUCCEEDED(hr));

    LogManager::GetInstance().Log("End　Create SwapChain");
}

void DXSwapChain::Present() {
    swapChain_->Present(1, 0);
}