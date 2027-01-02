#pragma once
#include "Graphics/ImGui/ImGuiManager.h"
#include "Editor/NodeSystem/NodePinIcon.h"
namespace ned = ax::NodeEditor;

namespace GameEngine::NodeUI {

    // ノード共通の見た目設定
    struct NodeStyle {
        float width = 240.0f;                 // ノード内容の幅
        float iconSize = 24.0f;               // ピンアイコンの大きさ
        ImTextureID headerTexture{};          // ヘッダー画像
        ImVec2 headerTexSize{ 64.0f, 64.0f }; // 画像の実サイズ
    };

    // ノードエディタの共有レイアウト
    void ApplyEditorStyle();

    // 画像を描画
    void DrawImagePreview(ImTextureID tex, ImVec2 size, bool dim = false);

    /// <summary>
    /// ノードエディタのノードを共通の見た目で描画するクラス
    /// </summary>
    class NodeBuilder {
    public:
        /// <summary>
        /// ノードの見た目の設定を受け取る
        /// </summary>
        /// <param name="style">ノードの見た目の設定</param>
        explicit NodeBuilder(const NodeStyle& style = {});

        /// <summary>
        /// ノードの描画を開始する。Endと必ずペアで呼ぶ
        /// </summary>
        /// <param name="id">ノードのID</param>
        void Begin(ned::NodeId id);

        // ヘッダー。タイトルだけなら Header()、中にウィジェットを足すなら Begin/End を使う
        void Header(const std::string& title, ImU32 tint);
        void BeginHeader(const std::string& title, ImU32 tint);
        void EndHeader();

        /// <summary>
        /// 入力ピン、出力ピンを描画する。出力ピンはノードの右端に揃える
        /// </summary>
        /// <param name="id">ピンのID</param>
        /// <param name="name">ピンの表示名</param>
        /// <param name="icon">ピンのアイコンの種類</param>
        /// <param name="color">色</param>
        /// <param name="connected">リンクが繋がっているか</param>
        void InputPin(ned::PinId id, const std::string& name, PinIconType icon, ImU32 color, bool connected);
        void OutputPin(ned::PinId id, const std::string& name, PinIconType icon, ImU32 color, bool connected);

        /// <summary>
        /// 入力ピンと出力ピンを同じ行に描画する
        /// </summary>
        /// <param name="inId">入力ピンのID</param>
        /// <param name="inName">入力ピンの表示名</param>
        /// <param name="inIcon">入力ピンのアイコンの種類</param>
        /// <param name="inColor">入力ピンの色</param>
        /// <param name="inConnected">入力ピンにリンクが繋がっているか</param>
        /// <param name="outId">出力ピンのID</param>
        /// <param name="outName">出力ピンの表示名</param>
        /// <param name="outIcon">出力ピンのアイコンの種類</param>
        /// <param name="outColor">出力ピンの色</param>
        /// <param name="outConnected">出力ピンにリンクが繋がっているか</param>
        void PinPair(ned::PinId inId, const std::string& inName, PinIconType inIcon, ImU32 inColor, bool inConnected,
            ned::PinId outId, const std::string& outName, PinIconType outIcon, ImU32 outColor, bool outConnected);

        // パラメータ領域の開始
        void BeginContent();

        //中身が何も描かれなかったら区切り線を消す
        void EndContent();

        // 画像プレビュー。tex が空ならプレースホルダを描く。dim で暗くする
        void Preview(ImTextureID tex, bool dim = false, float aspect = 16.0f / 9.0f);

        // ノード描画終了
        void End();

    private:
        NodeStyle style_;
        ned::NodeId nodeId_;
        float originX_ = 0.0f;     // ノード内容の左端
        float headerBottom_ = 0.0f;
        float contentTop_ = -1.0f;
        float contentStartY_ = 0.0f;
        ImU32 headerTint_ = IM_COL32_WHITE;
    };
}