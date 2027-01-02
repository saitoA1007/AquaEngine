#pragma once
#include "Editor/NodeSystem/MaterialGraph.h"

namespace GameEngine {

    // 数式ノードの演算タイプ
    enum class MathOperation {
        kAdd,       // 加算
        kSubtract,  // 減算
        kMultiply,  // 乗算
        kDivide     // 除算
    };

    // 数学ノード
    class MathNode : public MaterialNodeBase {
    public:
        /// <summary>
        /// 入力ピンと出力ピンを作成する
        /// </summary>
        /// <param name="g">ノードを追加するグラフ</param>
        MathNode(MaterialGraph& g);

        // HLSL生成
        std::string GenerateHLSL(const std::unordered_map<int, std::string>& pinVars) const override;

        // ノードUIの描画
        void DrawNodeUI() override;

        /// <summary>
        /// 接続した相手に合わせて型が変わるノードであることを返す
        /// </summary>
        /// <returns>常にtrue</returns>
        bool IsVariableType() const override { return true; }

        /// <summary>
        /// 接続した相手の型に合わせて、全てのピンの型を変更する
        /// </summary>
        /// <param name="newType">接続した相手の型</param>
        void OnConnectTypePropagate(PinType newType) override;

    private:
        MathOperation operation_ = MathOperation::kAdd;
        // 現在の使用する型
        PinType valueType_ = PinType::kFloat4;
    };

    // 定数ノード
    class ConstantNode : public MaterialNodeBase {
    public:
        /// <summary>
        /// 出力ピンを作成する
        /// </summary>
        /// <param name="g">ノードを追加するグラフ</param>
        ConstantNode(MaterialGraph& g);

        // HLSL生成
        std::string GenerateHLSL(const std::unordered_map<int, std::string>& pinVars) const override;

        // ノードUI描画
        void DrawNodeUI() override;

    private:
        float value_ = 0.0f; // 保持する数値
    };

    // カラーノード
    class ColorNode : public MaterialNodeBase {
    public:
        /// <summary>
        /// 出力ピンを作成する
        /// </summary>
        /// <param name="g">ノードを追加するグラフ</param>
        ColorNode(MaterialGraph& g);

        /// <summary>
        /// HLSLを生成する
        /// </summary>
        /// <param name="pinVars">ピンのIDと、対応するHLSLの変数名</param>
        std::string GenerateHLSL(const std::unordered_map<int, std::string>& pinVars) const override;

        /// <summary>
        /// ノードのUIを描画する
        /// </summary>
        void DrawNodeUI() override;

    private:
        float color_[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    };

    // テクスチャノード
    class TextureSampleNode : public MaterialNodeBase {
    public:
        /// <summary>
        /// 入力ピンと出力ピンを作成する
        /// </summary>
        /// <param name="g">ノードを追加するグラフ</param>
        TextureSampleNode(MaterialGraph& g);

        // HLSL生成
        std::string GenerateHLSL(const std::unordered_map<int, std::string>& pinVars) const override;

        /// <summary>
        /// ノードのUIを描画する
        /// </summary>
        void DrawNodeUI() override;

    private:
        // テクスチャ名
        std::string textureName_;
        // テクスチャハンドル
        uint32_t textureHandle_ = 0;
        // 入力されたテクスチャ名
        std::string texFile_ = "";
        // 有効なテクスチャを選択済みか
        bool hasTexture_ = false; 

    private:

        /// <summary>
        /// テクスチャの名前からハンドルを取得し直す
        /// </summary>
        void ResolveTexture();

        /// <summary>
        /// 使用するテクスチャをファイル名で設定する
        /// </summary>
        /// <param name="fileName">テクスチャのファイル名</param>
        void SetTexture(const std::string& fileName);
    };

    // マスターサーフェスノード
    class PBROutputNode : public MaterialNodeBase {
    public:
        /// <summary>
        /// PBRの各パラメータの入力ピンを作成する
        /// </summary>
        /// <param name="g">ノードを追加するグラフ</param>
        PBROutputNode(MaterialGraph& g);

        // HLSL生成
        std::string GenerateHLSL(const std::unordered_map<int, std::string>& pinVars) const override {
            // 出力ノードは値を収集するだけ
            pinVars;
            return "";
        }
    };

    // カメラ
    class CameraNode : public MaterialNodeBase {
    public:
        /// <summary>
        /// カメラの情報の出力ピンを作成する
        /// </summary>
        /// <param name="g">ノードを追加するグラフ</param>
        CameraNode(MaterialGraph& g);

        // HLSL生成
        std::string GenerateHLSL(const std::unordered_map<int, std::string>& pinVars) const override;
    };

    // ライトタイプ
    enum class LightType {
        kDirectional,
        kPoint,
        kSpot
    };

    // ライトノード
    class LightNode : public MaterialNodeBase {
    public:
        /// <summary>
        /// ライトの情報の出力ピンを作成する
        /// </summary>
        /// <param name="g">ノードを追加するグラフ</param>
        LightNode(MaterialGraph& g);

        /// <summary>
        /// HLSLを生成する
        /// </summary>
        /// <param name="pinVars">ピンのIDと、対応するHLSLの変数名</param>
        std::string GenerateHLSL(const std::unordered_map<int, std::string>& pinVars) const override;

        /// <summary>
        /// ノードのUIを描画する
        /// </summary>
        void DrawNodeUI() override;

    private:
        LightType lightType_ = LightType::kDirectional;
    };

    // ヘルパー関数
    std::string GetPinVar(const std::unordered_map<int, std::string>& pinVars, int pinId, const std::string& defaultVal);
}