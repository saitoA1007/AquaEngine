[![DebugBuild](https://github.com/saitoA1007/AquaEngine/actions/workflows/DebugBuild.yml/badge.svg)](https://github.com/saitoA1007/AquaEngine/actions/workflows/DebugBuild.yml)
[![DevelopmentBuild](https://github.com/saitoA1007/AquaEngine/actions/workflows/DevelopmentBuild.yml/badge.svg)](https://github.com/saitoA1007/AquaEngine/actions/workflows/DevelopmentBuild.yml)
[![ReleaseBuild](https://github.com/saitoA1007/AquaEngine/actions/workflows/ReleaseBuild.yml/badge.svg)](https://github.com/saitoA1007/AquaEngine/actions/workflows/ReleaseBuild.yml)

# AquaEngine

AquaEngine は、C++20 と DirectX 12 で作られた Windows 向けの自作ゲームエンジンです。
レイトレーシングとラスタライズを組み合わせて描画し、特に**氷の表現**（屈折・光の吸収・コースティクス・破壊・融解）に力を入れています。

リポジトリには、エンジン本体と、エンジンを使って作ったゲームやデモシーンが入っています。

## 主な機能

### レイトレーシング

- DXR 1.1 の RayQuery による反射・屈折・影の描画。最初に見える面はラスタライズ（Visibility Buffer）で求め、2次レイ以降をレイトレーシングで計算
- レイトレーシングによるアンビエントオクルージョン（RTAO）と、時間方向の蓄積・ブラーによるノイズ除去
- レイトレーシングとラスタライズの結果を、深度を使って合成
- エディタから DispatchRays 方式の描画に切り替えて比較可能

### 氷の表現

- 波長ごとの吸収係数を使った光の吸収。厚い氷ほど青く見える
- フォトンによるコースティクス。波長ごとの屈折率の違いによる分光にも対応
- 内部の気泡、表面の削れ、溶けて流れる水膜と水滴
- SDF で形を持ち、角が丸くなりながら小さくなっていく融解

### 破壊

- 事前に分割したモデルを使った、チャンク単位の破壊
- 当たった位置を削り、ボロノイ分割で破片を作る実行時のメッシュ分割
- ダメージの蓄積によるひび割れ、破片の落下と跳ね返り、元の形に戻る演出

### ゲーム制作を支える機能

| 分類 | 内容 |
|---|---|
| シーン | シーンの登録と切り替え、フェードなどの切り替え演出 |
| 3D | `.obj` / `.gltf` の読み込み、スキニングアニメーション、平行光源・点光源・スポットライト |
| 2D | スプライト、MSDF フォントによる文字の描画 |
| エフェクト | モジュールを組み合わせるパーティクルと、タイムラインによるエフェクトの作成 |
| ポストエフェクト | ブルーム、トーンマッピング、カラーグレーディング、フォグ、ディゾルブなど。ノードをつないで構成を変更可能 |
| 当たり判定 | 球・AABB・OBB・線分。属性とマスクによる絞り込みと、衝突時のコールバック |
| 入力 | キーボード・マウス・ゲームパッド。複数の入力を1つのコマンド名にまとめられる |
| サウンド | `.wav` / `.mp3` の再生、グループごとの音量調整 |
| パラメータ | 変数をエディタから調整し、JSON に保存 |

### エディタ

Debug / Development ビルドでは、ImGui で作られたエディタが使えます。

- ゲームの再生・停止・一時停止、シーンの切り替え、デバッグカメラ
- オブジェクトの配置（Undo / Redo 対応）と、パラメータの編集
- エフェクトエディタ（Undo / Redo 対応）、ノード式のポストエフェクトエディタ
- FPS と GPU の処理時間の表示、ログの表示、PIX による GPU キャプチャ
- ノード式のマテリアルエディタ（開発中）

## 動作環境

| 項目 | 必要なもの |
|---|---|
| OS | 64 ビット版の Windows |
| GPU | DirectX Raytracing Tier 1.1、Shader Model 6.6、Resource Binding Tier 3 に対応したもの |
| 開発環境 | Visual Studio 2026（プラットフォームツールセット v145）、Windows SDK |

対応していない GPU では、起動時にエラーメッセージを表示して終了します。

## ビルドと実行

1. リポジトリを取得する

   ```bash
   git clone https://github.com/saitoA1007/AquaEngine.git
   ```

2. `Project/AquaEngine.slnx` を Visual Studio で開く
3. 構成を選び、プラットフォームを `x64` にする
4. `AquaEngine` をスタートアッププロジェクトにして実行する

NuGet パッケージ（WinPixEventRuntime）が必要です。自動で復元されない場合は、ソリューションを右クリックして「NuGet パッケージの復元」を選んでください。
実行ファイルは `Generated/Outputs/AquaEngine/<構成>/` に出力されます。

| 構成 | 用途 | エディタ |
|---|---|---|
| Debug | デバッグ用。DirectX のデバッグレイヤーが有効 | あり |
| Development | 開発・調整用。デバッグレイヤーなしでエディタを使う | あり |
| Release | 配布用。最適化あり | なし |

> [!TIP]
> 初回の起動時は画像を DDS に変換するため、時間がかかります。
> 先に `Project/Resources/Textures/ConvertToDDS.bat` を実行しておくと、起動が速くなります。

## 使い方

`main.cpp` でエンジンを作り、シーンを登録する関数を渡して起動します。

```cpp
std::unique_ptr<GameEngine::Engine> engine = std::make_unique<GameEngine::Engine>();
engine->RunEngine(hInstance, SetupScenes);
```

シーンは `Project/Application/Scene/Register/SetUpScenes.h` で登録します。

```cpp
void SetupScenes(SceneRegistry& factory) {
    factory.RegisterScene<TitleScene>("Title");
    factory.RegisterScene<GameScene>("Game");

    // 起動したときに最初に動くシーン
    factory.SetDefaultScene("Title");
}
```

ゲーム側で書くのは、主に**シーン**（`SceneBase`）と**ゲームオブジェクト**（`GameObject`）の2つです。
詳しい作り方は、下のドキュメントを見てください。

### 入っているシーン

| 登録名 | 内容 | Release |
|---|---|---|
| `Game` | ゲーム本編。起動時に動くシーン | あり |
| `IceDemo` | 氷の破壊・光の吸収・コースティクス・融解の確認 | あり |
| `Test` | エンジン機能の動作確認 | あり |
| `AODemo` | RTAO の確認 | なし |
| `LightingDemo` | ライティングの確認 | なし |

Debug / Development ビルドでは、エディタのメニューからシーンを切り替えられます。
Release ビルドで別のシーンから始めたいときは、`SetDefaultScene()` に渡す名前を変えてください。

## フォルダ構成

```text
AquaEngine/
├─ Project/
│  ├─ Engine/        エンジン本体
│  ├─ Application/   ゲーム側のコード
│  ├─ Resources/     モデル・画像・音・シェーダーなどの素材
│  ├─ Externals/     外部ライブラリ
│  └─ main.cpp       エントリーポイント
└─ docs/             ドキュメント
```

## ドキュメント

| ページ | 内容 |
|---|---|
| [はじめに](docs/guide/getting_started.md) | エンジン全体の仕組みとフォルダの構成 |
| [シーンを作る](docs/guide/scene.md) | シーンの作成・登録・切り替え |
| [ゲームオブジェクトを作る](docs/guide/game_object.md) | オブジェクトの作成・生成・削除 |
| [リソースの読み込み](docs/guide/resources.md) | モデル・画像・音・フォントの置き場所と使い方 |
| [描画する](docs/guide/rendering.md) | カメラ・モデル・スプライト・文字・ライト |
| [入力を受け取る](docs/guide/input.md) | キーボード・マウス・パッドの入力 |
| [当たり判定](docs/guide/collision.md) | コライダーの使い方 |
| [サウンドを鳴らす](docs/guide/audio.md) | 音の再生と音量の調整 |
| [デバッグパラメータ](docs/guide/debug_parameter.md) | 値の調整と保存 |
| [エンジンの構造](docs/guide/architecture.md) | UML 図によるクラスのつながりと処理の流れ |
| [ドキュメントの更新方法](docs/guide/writing_docs.md) | API リファレンスを含むドキュメントのビルド |

## 使用ライブラリ

| ライブラリ | 用途 |
|---|---|
| [DirectXTex](https://github.com/microsoft/DirectXTex) | 画像の読み込みと DDS への変換 |
| [Assimp](https://github.com/assimp/assimp) | モデルの読み込み |
| [Dear ImGui](https://github.com/ocornut/imgui) | エディタの UI |
| [ImGuizmo](https://github.com/CedricGuillemet/ImGuizmo) | エディタでの移動・回転・拡大縮小の操作 |
| [ImPlot](https://github.com/epezent/implot) | エディタでのグラフ表示 |
| [imgui-node-editor](https://github.com/thedmd/imgui-node-editor) | ノードエディタ |
| [nlohmann/json](https://github.com/nlohmann/json) | JSON の読み書き |
| [msdf-atlas-gen](https://github.com/Chlumsky/msdf-atlas-gen) | MSDF フォントの生成 |
| [WinPixEventRuntime](https://www.nuget.org/packages/WinPixEventRuntime) | PIX 用のマーカーと GPU キャプチャ |
