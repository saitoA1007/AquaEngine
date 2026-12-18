# はじめに

AquaEngine は DirectX 12 で作られたゲームエンジンです。
このページでは、エンジンを使ってゲームを作るときに最初に知っておきたい全体の仕組みを説明します。

## フォルダの構成

`Project/` の中は、おおまかに次のように分かれています。

| フォルダ | 役割 |
|---|---|
| `Engine/` | エンジン本体。描画・入力・当たり判定などの機能が入っています。ゲーム制作では基本的に**使うだけ**で、書き換えません。 |
| `Application/` | ゲーム側のコード。シーンやプレイヤー、敵などはここに書きます。 |
| `Resources/` | ゲームで使うモデル・画像・音などの素材。起動時にエンジンが自動で読み込みます（[リソースの読み込み](resources.md)）。 |
| `Externals/` | 外部ライブラリ（assimp、ImGui など）。 |

### Engine の中

`Engine/` は機能ごとにフォルダが分かれています。API リファレンスのページも、このフォルダごとに作られています。
クラス同士のつながりは [エンジンの構造（UML 図）](architecture.md) で確認できます。

**ゲーム制作でよく使うもの**

| フォルダ | 中身 |
|---|---|
| `Scene/` | シーンの基底クラス（`SceneBase`）、登録（`SceneRegistry`）、切り替えの演出 |
| `Objects/` | ゲームオブジェクトの基底クラス（`GameObject`）と管理クラス、`ModelComponent` など |
| `3D/` | `Animation/` `Camera/` `Fracture/` `Light/` `Material/` `Melt/` `Model/` `Transform/` に分かれた 3D の機能 |
| `Effects/` | エフェクトと、パーティクル（`ParticleSystem/`） |
| `2D/` | スプライト・テキスト・フォント |
| `Input/` | キーボード・マウス・パッドの入力 |
| `Collision/` | コライダーと当たり判定 |
| `Audio/` | 音声の再生 |
| `Math/` | ベクトル・行列・イージングなどの計算 |
| `Parameter/` | 調整項目の登録と JSON への保存（`DebugParameter`） |

**エンジン内部**

| フォルダ | 中身 |
|---|---|
| `System/` | エンジンの起動（`Engine`）。`Base/` にサブシステムの基底クラス、`Subsystems/` に各サブシステム |
| `Renderer/` | シーン全体の描画の流れ。`Queue/` に `RenderQueue`、`Draw/` にモデル・スプライトの描画処理、`PostProcess/` にポストエフェクト |
| `Graphics/` | DirectX 12 を使った描画の内部実装（`DirectX/` `PSO/` `Raytracing/` `RenderPass/` `Texture/` など） |
| `Editor/` | デバッグ用のエディタ（ImGui）。Release ビルドには含まれません |
| `Window/` | ウィンドウの作成と、ロード中の画面 |
| `Common/` | ログ出力・時間の計測など、エンジン全体で使う補助機能 |
| `Resources/` | エディタのアイコンなど、エンジン自体が使う素材。ゲームの素材は `Project/Resources/` に置きます |

### インクルードの書き方

エンジンのヘッダーは、`Engine/` からのパスで書きます。どのフォルダの機能を使っているかが一目でわかります。

```cpp
#include "Scene/SceneBase.h"
#include "3D/Camera/Camera.h"
#include "Objects/GameObject.h"
```

ゲーム側のヘッダーは、`Project/` からのパスで書きます。

```cpp
#include "Application/Scene/Transition/Fade.h"
```

```{note}
ファイル名だけ（`#include "Camera.h"`）でも見つかるようになっていますが、エンジンの中はすべて上の書き方に揃えています。
```

## ゲームが動く流れ

`main.cpp` で `GameEngine::Engine` を作り、シーンを登録する関数（`SetupScenes`）を渡して `RunEngine()` を呼ぶと、エンジンが起動します。
そのあとは、エンジンが毎フレーム次のことを行います。

1. 入力を更新する
2. 登録されているゲームオブジェクトの `Update()` を呼ぶ
3. 今のシーンの `Update()` を呼ぶ
4. 当たり判定を行う
5. シーンとゲームオブジェクトの `Draw()` を呼び、画面に描画する

ゲーム側で書くのは、主に **シーン** と **ゲームオブジェクト** の2つです。

- **シーン**（`SceneBase`）：タイトル画面・ゲーム画面のような「場面」です。カメラを用意したり、オブジェクトを生成したりします。
- **ゲームオブジェクト**（`GameObject`）：プレイヤーや敵など、シーンの中で動くものです。

## 次に読むページ

1. [シーンを作る](scene.md) … まずはここから
2. [ゲームオブジェクトを作る](game_object.md)
3. [リソースの読み込み](resources.md)
4. [描画する](rendering.md)
5. [入力を受け取る](input.md)
6. [当たり判定](collision.md)
7. [サウンドを鳴らす](audio.md)
8. [デバッグパラメータ](debug_parameter.md)

各クラスの細かい関数は [APIリファレンス](../api/index.rst) で調べられます。
