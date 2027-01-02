#pragma once
#include <cstdint>
#include "Math/Vector4.h"
#include "Math/Vector3.h"
#include "Math/Vector2.h"
#include "Renderer/PostProcess/PostEffectBase.h"

namespace GameEngine {

    /// <summary>
    /// 色調補正、画面装飾の処理
    /// </summary>
    class ColorGrading : public PostEffectBase {
    public:
        /// <summary>
        /// GPUに送る色調補正のデータ
        /// </summary>
        struct alignas(16) ColorGradingData {
            uint32_t textureHandle;
            float padding[3];

            uint32_t enableGrayscale;
            uint32_t enableSepia;
            uint32_t enableRandom;
            uint32_t enableVignetting;

            float vignettingIntensity; // ぼかさない円の範囲
            float vignettingTime; // ぼかしぐわい

            float randomIntensity;
            float randomTime;
        };
    public:
        /// <summary>
        /// 定数バッファを作成し、色調補正の初期値を設定する
        /// </summary>
        ColorGrading();

        /// <summary>
        /// 色調補正を描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="srvManager">SRVの管理機能</param>
        void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) override;

        /// <summary>
        /// 色調補正を掛ける入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetPassIndex(const uint32_t& index) override {
            buffer_.GetData()->textureHandle = index;
        }

        /// <summary>
        /// グレースケールの有効を設定
        /// </summary>
        /// <param name="isActive">有効にするか</param>
        void SetEnableGrayscale(bool isActive) {
            buffer_.GetData()->enableGrayscale = isActive;
        }

        // パラメータを操作
        void DrawParamUI() override;

        // パラメータの保存
        void SaveParams(nlohmann::json& j) override;
        // パラメータの読み込み
        void LoadParams(const nlohmann::json& j) override;

    private:
        ConstantBuffer<ColorGradingData> buffer_;
    };

    /// <summary>
    /// ラジアルブラー
    /// </summary>
    class RadialBlur : public PostEffectBase {
    public:
        /// <summary>
        /// GPUに送るラジアルブラーのデータ
        /// </summary>
        struct alignas(16) RadialBlurData {
            Vector2 centerPos; // 中心点
            int32_t numSamles; // サンプリング数。大きい程滑らか
            float blurWidth; // ぼかしの幅
            uint32_t textureHandle; // 加工する画像
            float padding[3];
        };
    public:
        /// <summary>
        /// 定数バッファを作成し、ラジアルブラーの初期値を設定する
        /// </summary>
        RadialBlur();

        /// <summary>
        /// ラジアルブラーを描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="srvManager">SRVの管理機能</param>
        void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) override;

        /// <summary>
        /// ラジアルブラーを掛ける入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetPassIndex(const uint32_t& index) override {
            buffer_.GetData()->textureHandle = index;
        }

    private:
        ConstantBuffer<RadialBlurData> buffer_;
    };

    // 輝度マスク
    class HighLumMask : public PostEffectBase {
        /// <summary>
        /// GPUに送る輝度マスクのデータ
        /// </summary>
        struct HighLumMaskData {
            uint32_t textureHandle;
            float highLumMask; // 閾値
            float softKnee; // 閾値付近をなめらかにする幅
            float padding;
        };

    public:
        /// <summary>
        /// 定数バッファを作成し、高輝度抽出の初期値を設定する
        /// </summary>
        HighLumMask();

        /// <summary>
        /// 高輝度抽出を描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="srvManager">SRVの管理機能</param>
        void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) override;

        /// <summary>
        /// 高輝度を抽出する入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetPassIndex(const uint32_t& index) override {
            buffer_.GetData()->textureHandle = index;
        }

        // パラメータを操作
        void DrawParamUI() override;

        // パラメータの保存
        void SaveParams(nlohmann::json& j) override;
        // パラメータの読み込み
        void LoadParams(const nlohmann::json& j) override;

    private:
        ConstantBuffer<HighLumMaskData> buffer_;
    };

    // 縦のぼかし
    class GaussVertical : public PostEffectBase {
        /// <summary>
        /// GPUに送る縦方向のガウスぼかしのデータ
        /// </summary>
        struct GaussianBlurData {
            uint32_t textureHandle;
            float sd; // 標準偏差
            float padding[2];
        };

    public:
        /// <summary>
        /// 定数バッファを作成し、縦方向のガウスぼかしの初期値を設定する
        /// </summary>
        GaussVertical();

        /// <summary>
        /// 縦方向のガウスぼかしを描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="srvManager">SRVの管理機能</param>
        void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) override;

        /// <summary>
        /// 縦方向にぼかす入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetPassIndex(const uint32_t& index) override {
            buffer_.GetData()->textureHandle = index;
        }

        // パラメータを操作
        void DrawParamUI() override;

        // パラメータの保存
        void SaveParams(nlohmann::json& j) override;
        // パラメータの読み込み
        void LoadParams(const nlohmann::json& j) override;

    private:
        ConstantBuffer<GaussianBlurData> buffer_;
    };

    // 横のぼかし
    class GaussHorizontal : public PostEffectBase {
        /// <summary>
        /// GPUに送る横方向のガウスぼかしのデータ
        /// </summary>
        struct GaussianBlurData {
            uint32_t textureHandle;
            float sd; // 標準偏差
            float padding[2];
        };

    public:
        /// <summary>
        /// 定数バッファを作成し、横方向のガウスぼかしの初期値を設定する
        /// </summary>
        GaussHorizontal();

        /// <summary>
        /// 横方向のガウスぼかしを描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="srvManager">SRVの管理機能</param>
        void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) override;

        /// <summary>
        /// 横方向にぼかす入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetPassIndex(const uint32_t& index) override {
            buffer_.GetData()->textureHandle = index;
        }

        // パラメータを操作
        void DrawParamUI() override;

        // パラメータの保存
        void SaveParams(nlohmann::json& j) override;
        // パラメータの読み込み
        void LoadParams(const nlohmann::json& j) override;

    private:
        ConstantBuffer<GaussianBlurData> buffer_;
    };

    // ブルーム
    class Bloom : public PostEffectBase {
        /// <summary>
        /// GPUに送るブルームのデータ
        /// </summary>
        struct BloomData {
            uint32_t blurTextureHandle;
            uint32_t gameTextureHandle;
            float intensity;
            float pad;
        };

    public:
        /// <summary>
        /// 定数バッファを作成し、ブルームの初期値を設定する
        /// </summary>
        Bloom();

        /// <summary>
        /// ぼかした画像と元のシーンを合成して描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="srvManager">SRVの管理機能</param>
        void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) override;

        /// <summary>
        /// ぼかした画像の入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetPassIndex(const uint32_t& index) override {
            buffer_.GetData()->blurTextureHandle = index;
        }

        /// <summary>
        /// 合成する元のシーンの入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetGamePassIndex(uint32_t index) {
            buffer_.GetData()->gameTextureHandle = index;
        }

        /// <summary>
        /// 入力ピンの数。ぼかした画像と元のシーンの2つ
        /// </summary>
        uint32_t GetInputCount() const override { return 2; }

        /// <summary>
        /// 入力ピンの名前
        /// </summary>
        /// <param name="slot">入力スロットの番号</param>
        const char* GetInputName(uint32_t slot) const override { return slot == 0 ? "Blur" : "Scene"; }

        /// <summary>
        /// スロット指定で入力SRVを設定。0がぼかした画像、1が元のシーン
        /// </summary>
        /// <param name="slot">入力スロットの番号</param>
        /// <param name="srvIndex">入力する画像のSRVインデックス</param>
        void SetInputIndex(uint32_t slot, uint32_t srvIndex) override {
            if (slot == 0) { buffer_.GetData()->blurTextureHandle = srvIndex; } else { buffer_.GetData()->gameTextureHandle = srvIndex; }
        }

        /// <summary>
        /// ノードのタイトル
        /// </summary>
        const char* GetDisplayName() const override { return "Bloom"; }

        /// <summary>
        /// 無効時は入力1の元のシーンを素通しする
        /// </summary>
        uint32_t GetPassThroughSlot() const override { return 1; }

        // パラメータを操作
        void DrawParamUI() override;

        // パラメータの保存
        void SaveParams(nlohmann::json& j) override;
        // パラメータの読み込み
        void LoadParams(const nlohmann::json& j) override;

    private:
        ConstantBuffer<BloomData> buffer_;
    };

    // Khronos PBR Neutralのトーンマッピング
    class ToneMapping : public PostEffectBase {
        /// <summary>
        /// GPUに送るトーンマッピングのデータ
        /// </summary>
        struct ToneMappingData {
            uint32_t textureHandle;
            float exposure;
            float pad[2];
        };

    public:
        /// <summary>
        /// 定数バッファを作成し、トーンマッピングの初期値を設定する
        /// </summary>
        ToneMapping();

        /// <summary>
        /// トーンマッピングを描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="srvManager">SRVの管理機能</param>
        void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) override;

        /// <summary>
        /// トーンマッピングを掛ける入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetPassIndex(const uint32_t& index) override {
            buffer_.GetData()->textureHandle = index;
        }

        /// <summary>
        /// 露出を設定
        /// </summary>
        /// <param name="exposure">露出</param>
        void SetExposure(float exposure) {
            buffer_.GetData()->exposure = exposure;
        }

        // パラメータを操作
        void DrawParamUI() override;

        // パラメータの保存
        void SaveParams(nlohmann::json& j) override;
        // パラメータの読み込み
        void LoadParams(const nlohmann::json& j) override;

    private:
        ConstantBuffer<ToneMappingData> buffer_;
    };

    // ディゾルブ
    class Dissolve : public PostEffectBase {
        /// <summary>
        /// GPUに送るディゾルブのデータ
        /// </summary>
        struct DissolveData {
            uint32_t gameTextureHandle;
            uint32_t noiseTextureHandle;
            float threshold;
            float pad;
        };

    public:
        /// <summary>
        /// 定数バッファを作成し、ディゾルブの初期値を設定する
        /// </summary>
        Dissolve();

        /// <summary>
        /// ディゾルブを描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="srvManager">SRVの管理機能</param>
        void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) override;

        /// <summary>
        /// ディゾルブを掛ける入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetPassIndex(const uint32_t& index) override {
            buffer_.GetData()->gameTextureHandle = index;
        }

        /// <summary>
        /// ノイズテクスチャのインデックスを設定
        /// </summary>
        /// <param name="index">ノイズテクスチャのSRVインデックス</param>
        void SetNoiseTextureIndex(uint32_t index) {
            buffer_.GetData()->noiseTextureHandle = index;
        }

        /// <summary>
        /// ディゾルブの閾値を設定
        /// </summary>
        /// <param name="threshold">閾値</param>
        void SetThreshold(float threshold) {
            buffer_.GetData()->threshold = threshold;
        }

        // パラメータを操作
        void DrawParamUI() override;

        // パラメータの保存
        void SaveParams(nlohmann::json& j) override;
        // パラメータの読み込み
        void LoadParams(const nlohmann::json& j) override;

    private:
        ConstantBuffer<DissolveData> buffer_;
    };

    // UIの合成。UIの画像をシーンの上に重ねる
    class UIComposite : public PostEffectBase {
        /// <summary>
        /// GPUに送るUI合成のデータ
        /// </summary>
        struct UICompositeData {
            uint32_t gameTextureHandle;
            uint32_t uiTextureHandle;
            float pad[2];
        };

    public:
        /// <summary>
        /// UIを合成するための定数バッファを作成する
        /// </summary>
        UIComposite();

        /// <summary>
        /// シーンの上にUIを合成して描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="srvManager">SRVの管理機能</param>
        void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) override;

        /// <summary>
        /// シーンの入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetPassIndex(const uint32_t& index) override {
            buffer_.GetData()->gameTextureHandle = index;
        }

        /// <summary>
        /// 入力ピンの数。シーンとUIの2つ
        /// </summary>
        uint32_t GetInputCount() const override { return 2; }

        /// <summary>
        /// 入力ピンの名前
        /// </summary>
        /// <param name="slot">入力スロットの番号</param>
        const char* GetInputName(uint32_t slot) const override { return slot == 0 ? "Scene" : "UI"; }

        /// <summary>
        /// スロット指定で入力SRVを設定。0がシーン、1がUI
        /// </summary>
        /// <param name="slot">入力スロットの番号</param>
        /// <param name="srvIndex">入力する画像のSRVインデックス</param>
        void SetInputIndex(uint32_t slot, uint32_t srvIndex) override {
            if (slot == 0) { buffer_.GetData()->gameTextureHandle = srvIndex; } else { buffer_.GetData()->uiTextureHandle = srvIndex; }
        }

        /// <summary>
        /// ノードのタイトル
        /// </summary>
        const char* GetDisplayName() const override { return "UIComposite"; }

    private:
        ConstantBuffer<UICompositeData> buffer_;
    };

    // 距離フォグ
    class Fog : public PostEffectBase {
        /// <summary>
        /// GPUに送る距離フォグのデータ
        /// </summary>
        struct alignas(16) FogData {
            uint32_t textureHandle;
            uint32_t depthTextureHandle;
            float nearZ;
            float farZ;

            Vector4 color; // フォグの色

            float density; // 濃さ
            float startDistance; // フォグが掛かり始める距離
            float maxOpacity; // フォグの最大の濃さ
            float skyOpacity; // 空に掛けるフォグの濃さ
        };

    public:
        /// <summary>
        /// 定数バッファを作成し、フォグの初期値を設定する
        /// </summary>
        Fog();

        /// <summary>
        /// フォグを描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="srvManager">SRVの管理機能</param>
        void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) override;

        /// <summary>
        /// フォグを掛ける入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetPassIndex(const uint32_t& index) override {
            buffer_.GetData()->textureHandle = index;
        }

        // 参照する深度テクスチャを設定(全てのフォグで共通)
        static void SetDepthTextureIndex(uint32_t index) { sDepthTextureIndex = index; }

        // パラメータを操作
        void DrawParamUI() override;

        // パラメータの保存
        void SaveParams(nlohmann::json& j) override;
        // パラメータの読み込み
        void LoadParams(const nlohmann::json& j) override;

    private:
        ConstantBuffer<FogData> buffer_;

        // 深度テクスチャのインデックス
        static inline uint32_t sDepthTextureIndex = 0;
    };

    // アウトライン
    class OutLine : public PostEffectBase {
        /// <summary>
        /// GPUに送るアウトラインのデータ
        /// </summary>
        struct OutLineData {
            uint32_t textureHandle;
            float sd; // 標準偏差
            float padding[2];
        };

    public:
        /// <summary>
        /// 定数バッファを作成し、アウトラインの初期値を設定する
        /// </summary>
        OutLine();

        /// <summary>
        /// アウトラインを描画する
        /// </summary>
        /// <param name="commandList">コマンドリスト</param>
        /// <param name="srvManager">SRVの管理機能</param>
        void Draw(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) override;

        /// <summary>
        /// アウトラインを掛ける入力SRVを設定する
        /// </summary>
        /// <param name="index">入力する画像のSRVインデックス</param>
        void SetPassIndex(const uint32_t& index) override {
            buffer_.GetData()->textureHandle = index;
        }

    private:
        ConstantBuffer<OutLineData> buffer_;
    };

}
