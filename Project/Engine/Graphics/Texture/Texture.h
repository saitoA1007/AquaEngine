#pragma once
#include "Graphics/Resources/SrvResource.h"
#include <string>
#include "Externals/DirectXTex/DirectXTex.h"
#include "Externals/DirectXTex/d3dx12.h"

namespace GameEngine {

    /// <summary>
    /// テクスチャのデータ保持
    /// </summary>
    class Texture : public SrvResource {
    public:
        Texture() = default;

        /// <summary>
        /// リソースとSRVのインデックスを解放する
        /// </summary>
        ~Texture();

        // テクスチャの作成。読み込みに失敗した場合は false を返し、SRV は確保しない
        [[nodiscard]]
        bool Create(const std::string& filePath, ID3D12GraphicsCommandList* cmdList, bool isSRGB = true, bool useCache = true);
       
        // ゲッター
        uint32_t GetSrvIndex() const { return srvIndex_; }

        /// <summary>
        /// テクスチャのファイル名を取得
        /// </summary>
        const std::string& GetFileName() const { return fileName_; }

        /// <summary>
        /// GPU用とCPU用のSRVハンドルを取得
        /// </summary>
        const CD3DX12_GPU_DESCRIPTOR_HANDLE& GetSrvHandleGPU()  const { return srvHandleGPU_; }
        const CD3DX12_CPU_DESCRIPTOR_HANDLE& GetSrvHandleCPU()  const { return srvHandleCPU_; }

    private:
        // コピー禁止
        Texture(const Texture&) = delete;
        Texture& operator=(const Texture&) = delete;

        std::string fileName_;
        DirectX::ScratchImage mipImage_;

        uint32_t srvIndex_ = 0;
        // SRV を確保済みか（失敗時に 0 番 = 白テクスチャを解放しないため）
        bool hasSrvIndex_ = false;
        CD3DX12_CPU_DESCRIPTOR_HANDLE srvHandleCPU_;
        CD3DX12_GPU_DESCRIPTOR_HANDLE srvHandleGPU_;
    };
}