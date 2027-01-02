#pragma once
#include "Graphics/Resources/GpuResource.h"
#include "Graphics/DirectX/Memory/SrvManager.h"
#include "Externals/DirectXTex/d3dx12.h"

namespace GameEngine {

    /// <summary>
    /// GpuResourceクラスにsrvの作成を拡張した汎用クラス
    /// </summary>
    class SrvResource : public GpuResource {
    public:
        virtual ~SrvResource() = default;

        /// <summary>
        /// 静的初期化
        /// </summary>
        static void StaticInitialize(SrvManager* srvManager) {
            sSrvManager = srvManager;
        }

        /// <summary>
        /// SRVインデックスを取得
        /// </summary>
        uint32_t GetSrvIndex() const { return srvIndex_; }

        /// <summary>
        /// CPU用とGPU用のSRVハンドルを取得
        /// </summary>
        CD3DX12_CPU_DESCRIPTOR_HANDLE GetSrvCpuHandle() const { return srvCpuHandle_; }
        CD3DX12_GPU_DESCRIPTOR_HANDLE GetSrvGpuHandle() const { return srvGpuHandle_; }

    protected:

        /// <summary>
        /// リソースを構造化バッファとして読むSRVを作成し、srvIndex_とハンドルを設定
        /// </summary>
        /// <param name="numElements">要素数</param>
        /// <param name="stride">1要素のサイズ</param>
        /// <param name="type">インデックスを確保するヒープの種類</param>
        void CreateStructuredSrv(uint32_t numElements, uint32_t stride, SrvHeapType type);

        /// <summary>
        /// リソースを構造化バッファとして書き込むUAVを作成
        /// </summary>
        /// <param name="numElements">要素数</param>
        /// <param name="stride">1要素のサイズ</param>
        /// <param name="type">インデックスを確保するヒープの種類</param>
        /// <returns>確保したUAVのインデックス。解放は呼び出し側で行う</returns>
        uint32_t CreateStructuredUav(uint32_t numElements, uint32_t stride, SrvHeapType type);

        /// <summary>
        /// DEFAULTヒープにリソースを作成し、アップロードバッファ経由でデータを転送
        /// </summary>
        /// <param name="cmdList">コピーコマンドを積むコマンドリスト</param>
        /// <param name="data">転送元のデータ</param>
        /// <param name="sizeInBytes">転送するサイズ</param>
        void UploadToDefaultHeap(ID3D12GraphicsCommandList* cmdList, const void* data, size_t sizeInBytes);

    protected:
        // srvManager
        static SrvManager* sSrvManager;

        uint32_t srvIndex_ = 0;

        // ハンドル
        CD3DX12_CPU_DESCRIPTOR_HANDLE srvCpuHandle_{};
        CD3DX12_GPU_DESCRIPTOR_HANDLE srvGpuHandle_{};
    };
}