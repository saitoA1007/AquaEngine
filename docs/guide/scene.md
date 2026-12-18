# シーンを作る

シーンは、タイトル画面やゲーム画面のような「場面」の単位です。
エンジンは常に1つのシーンを動かしていて、シーンが終わると次のシーンに切り替えます。

## 1. シーンクラスを作る

`GameEngine::SceneBase` を継承し、コンストラクタで `SceneContext` を受け取って `SceneBase` に渡します。
`SceneContext` にはエンジンの機能がまとめて入っていて、エンジンがシーンを作るときに渡してくれます。

そのうえで、次の関数をすべて実装します。

| 関数 | 呼ばれるタイミング |
|---|---|
| コンストラクタ | シーンが作られたとき。カメラやコマンドの準備はここで行います |
| `Initialize()` | コンストラクタのすぐあとに1回 |
| `Update()` | 毎フレーム |
| `DebugUpdate()` | エディタで一時停止している間も毎フレーム（ImGui での調整用） |
| `Draw()` | 毎フレーム、描画のとき |
| `NextSceneName()` | シーンが終わったとき。次のシーンの名前を返す |
| `GetTransitionEffect()` | シーンが終わったとき。切り替えの演出（フェードなど）を返す |

```cpp
// Application/Scene/TitleScene.h
#pragma once
#include "Scene/SceneBase.h"
#include "3D/Camera/Camera.h"
#include "Application/Scene/Transition/Fade.h"

class TitleScene : public GameEngine::SceneBase {
public:
	explicit TitleScene(const GameEngine::SceneContext& context);

	void Initialize() override;
	void Update() override;
	void DebugUpdate() override;
	void Draw() override;

	// 次は "Game" シーンへ進む
	std::string NextSceneName() override { return "Game"; }

	// フェードで切り替える
	std::unique_ptr<ITransitionEffect> GetTransitionEffect() override { return std::make_unique<Fade>(); }

private:
	std::unique_ptr<GameEngine::Camera> mainCamera_;
};
```

```{note}
`IScene` はシーンのインターフェースで、`SceneBase` はそれにエンジン機能と終了の管理を足したものです。
ゲームのシーンは `SceneBase` を継承してください。
```

## 2. シーンからエンジンの機能を使う

`SceneBase` を継承すると、次の関数でエンジンの機能を取り出せます。自分で用意する必要はありません。

| 関数 | できること |
|---|---|
| `GetInput()` | キーボード・マウス・パッドの入力を直接調べる |
| `GetInputCommand()` | 名前を付けた入力（コマンド）を調べる（[入力を受け取る](input.md)） |
| `GetTextureManager()` / `GetModelManager()` / `GetAnimationManager()` / `GetFontManager()` | 読み込み済みの素材を取り出す（[リソースの読み込み](resources.md)） |
| `GetGameObjectManager()` | ゲームオブジェクトを生成する（[ゲームオブジェクトを作る](game_object.md)） |
| `GetRenderQueue()` | 描画の命令を出す（[描画する](rendering.md)） |
| `GetEffectsManager()` / `GetPostEffectManager()` | エフェクトやポストエフェクトを使う |
| `GetRenderPassController()` | 描画パスを管理する |
| `GetDebugRenderer()` | デバッグ用の線を描く |
| `Finish()` | シーンを終える（下の「シーンを切り替える」を参照） |

```cpp
// Application/Scene/TitleScene.cpp
#include "pch.h"
#include "TitleScene.h"
using namespace GameEngine;

TitleScene::TitleScene(const SceneContext& context)
	: SceneBase(context) {
	// 決定ボタンを登録
	GetInputCommand()->RegisterCommand("Decision", { KeyBinding{ DIK_SPACE, PressType::kTrigger } });

	// カメラを用意
	mainCamera_ = std::make_unique<Camera>();
	mainCamera_->Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,1.0f,-15.0f} }, 1280, 720);
}

void TitleScene::Initialize() {}

void TitleScene::Update() {
	mainCamera_->Update();

	// スペースキーでシーンを終える
	if (GetInputCommand()->IsCommandActive("Decision")) {
		Finish();
	}
}

void TitleScene::DebugUpdate() {}

void TitleScene::Draw() {
	// このカメラで描画する
	GetRenderQueue()->SetCamera(mainCamera_.get());
}
```

## 3. シーンを登録する

作ったシーンは `Application/Scene/Register/SetUpScenes.h` の `SetupScenes()` に登録します。
ここで付けた名前が、`NextSceneName()` で使う名前になります。
登録できるのは、`SceneContext` を受け取るコンストラクタを持つクラスだけです（持っていないとコンパイルエラーになります）。

```cpp
void SetupScenes(SceneRegistry& factory) {
    factory.RegisterScene<TitleScene>("Title");
    factory.RegisterScene<GameScene>("Game");

    // 起動したときに最初に動くシーン
    factory.SetDefaultScene("Title");
}
```

## シーンを切り替える

シーンの中で `Finish()` を呼ぶと、次の順で切り替わります。

1. `GetTransitionEffect()` で返した演出が始まる（この間、今のシーンの `Update()` は止まります）
2. 演出の途中（`ITransitionEffect::IsMidTransition()` が `true` になったとき）で、`NextSceneName()` のシーンに入れ替わる
3. 前のシーンのゲームオブジェクトはすべて削除される

```{note}
シーンが切り替わると、`GetGameObjectManager()` に登録したオブジェクトは自動で削除されます。
シーンをまたいで残したいデータは、シーンの外で持つ必要があります。
```

### 切り替えの演出を自作する

`ITransitionEffect` を継承します。`GetMaxTime()` で演出の長さ（秒）を返すと、`Update(float timer)` には進み具合が 0〜1 の値で渡されます。
例は `Application/Scene/Transition/Fade.h` を見てください。
