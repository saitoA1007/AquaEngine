#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include"Graphics/PSO/DXC.h"
#include"Math/Vector4.h"
#include"Math/Vector2.h"

namespace GameEngine {

    /// <summary>
    /// 入力した画像をそのまま描画するためのPSO
    /// </summary>
    class CopyPSO {
    public:
        CopyPSO() = default;
        ~CopyPSO() = default;

        /// <summary>
        /// シェーダーをコンパイルし、ルートシグネチャとPSOを作成する
        /// </summary>
        /// <param name="device">デバイス</param>
        /// <param name="vsPath">頂点シェーダーのパス</param>
        /// <param name="psPath">ピクセルシェーダーのパス</param>
        /// <param name="dxc">シェーダーのコンパイル機能</param>
        void Initialize(ID3D12Device* device, const std::wstring& vsPath, const std::wstring& psPath, DXC* dxc);

        /// <summary>
        /// 入力した画像を全画面に描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="inputSRV">入力する画像のSRVハンドル</param>
        void Draw(ID3D12GraphicsCommandList* commandList, D3D12_GPU_DESCRIPTOR_HANDLE inputSRV);

        /// <summary>
        /// ルートシグネチャを取得
        /// </summary>
        ID3D12RootSignature* GetRootSignature() const { return rootSignature_.Get(); }

        /// <summary>
        /// PSOを取得
        /// </summary>
        ID3D12PipelineState* GetBrightPipelineState() const { return pipelineState_.Get(); }

        /// <summary>
        /// PSOを取得。未実装のため、GetBrightPipelineStateを使う
        /// </summary>
        ID3D12PipelineState* GetPipelineState() const {}

    private:
        CopyPSO(const CopyPSO&) = delete;
        CopyPSO& operator=(const CopyPSO&) = delete;

        Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
        Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState_;
    };
}