# リソースの読み込み

モデル・画像・音・フォントは、`Project/Resources/` の決まったフォルダに置くだけで、起動時にエンジンが自動で読み込みます。
コードで読み込み処理を書く必要はなく、シーンの中で**ファイル名を指定して取り出す**だけです。

## 置き場所と取り出し方

| 種類 | 置く場所 | 対応形式 | 取り出し方 |
|---|---|---|---|
| モデル | `Resources/Models/`（サブフォルダ可） | `.obj` `.gltf` | `GetModelManager()->GetNameByModel("player.gltf")` |
| 画像 | `Resources/Textures/`（サブフォルダ可） | `.png` `.dds` など | `GetTextureManager()->GetHandleByName("grass.png")` |
| 音 | `Resources/Sounds/` | `.wav` `.mp3` | `AudioManager::GetInstance().GetHandleByName("se.mp3")` |
| フォント | `Resources/Text/Generated/` | MSDF フォント（`.json` + `.png`） | `GetFontManager()->GetFont("フォント名")`（下記参照） |
| アニメーション | `AnimationsRegister.json` に登録 | `.gltf` | `GetAnimationManager()->GetNameByAnimations("登録名")`（下記参照） |

```{important}
モデル・画像・音は**ファイル名（拡張子付き）**で管理されます。フォルダが違っても、同じファイル名の素材は2つ目が読み込まれません。
ファイル名はプロジェクト全体で重複しないようにしてください。
```

## モデル

```cpp
GameEngine::Model* model = GetModelManager()->GetNameByModel("terrain.obj");

// モデル全体の初期設定を変える
model->SetDefaultIsEnableLight(true);              // ライティングを有効にする
model->SetDefaultColor({ 1.0f, 1.0f, 1.0f, 1.0f }); // 色
model->SetDefaultTextureHandle(GetTextureManager()->GetHandleByName("grass.png")); // テクスチャを差し替える
```

`Model` は同じファイル名なら1つを共有しています。`SetDefault〜` で変えた設定は、そのモデルを使うすべての場所に反映されます。
オブジェクトごとに見た目を変えたいときは `ModelComponent` を使ってください（[描画する](rendering.md)）。

## 画像

画像は `uint32_t` のハンドル（番号）で扱います。スプライトやモデルのテクスチャに渡して使います。

```cpp
uint32_t skyboxGH = GetTextureManager()->GetHandleByName("grasslands_sunset_1k.dds");
GetRenderQueue()->SetSkyboxTexture(skyboxGH);
```

### 事前に DDS に変換して起動を速くする

`.png` や `.jpg` などの画像は、初回の起動時に圧縮済みの DDS（BC7・ミップマップ付き）へ変換され、画像と同じ場所の `Cache/` フォルダに保存されます。
2回目以降は保存された DDS を読むだけなので速いですが、変換が必要な画像が多いと、その回の起動に時間がかかります。

画像を追加・変更したときや、リポジトリを取得した直後は、起動する前に `Resources/Textures/ConvertToDDS.bat` を実行してください。
`Resources/Textures/` 以下の画像がまとめて DDS に変換され、起動時の変換が省かれるので、起動が速くなります。

- 元の画像は消さずに残してください。コードで指定する名前も `"grass.png"` のまま変わりません。
- 変換後に元の画像を更新すると、次の起動時にその画像だけ自動で変換し直されます。
- `Cache/` フォルダは Git の管理対象外なので、変換は PC ごとに必要です。

```{tip}
幅と高さは4の倍数にしてください。4の倍数でない画像は BC7 で圧縮できず、無圧縮の DDS として保存されます。
```

```{note}
ファイル名に `_normal` `_nrm` `_bump` `_rough` `_metal` `_ao` `_mask` などが入っている画像は、色ではなくデータ（法線マップなど）とみなされ、sRGB 変換をかけずに扱われます。
```

## アニメーション

アニメーションは、フォルダに置くだけでは読み込まれません。
`Resources/Animations/AnimationsRegister.json` に登録すると、起動時に読み込まれます。

```json
{
    "Walk": { "file": "walk.gltf", "directory": "Resources/Models/Walk" },
    "PlayerWalk": { "file": "PlayerWalk.gltf", "directory": "Resources/Animations/Player/PlayerWalk" }
}
```

| 項目 | 内容 |
|---|---|
| キー（`"PlayerWalk"` など） | 登録名。コードではこの名前で取り出します |
| `file` | `.gltf` のファイル名 |
| `directory` | そのファイルがあるフォルダ（`Project/` からの相対パス） |

```{note}
`file` か `directory` が書かれていない項目は、エラーにならずに読み飛ばされます。アニメーションが見つからないときは、まずここを確認してください。
```

登録したアニメーションは、シーンの中で登録名を使って取り出し、`Animator` で再生します。

```cpp
// 1つの gltf に入っているアニメーションがすべて取れる（名前 -> データ）
walkAnimationData_ = GetAnimationManager()->GetNameByAnimations("Walk");

walkAnimator_ = std::make_unique<Animator>();
walkAnimator_->Initialize(model_, &walkAnimationData_["Armature|mixamo.com|Layer0"]);

// 毎フレーム更新する
walkAnimator_->ComputeUpdate();
```

## フォント

フォントは、`.ttf` / `.otf` を MSDF 形式の画像（`.png`）と情報ファイル（`.json`）に変換して使います。

1. フォントファイルを `Resources/Text/Source/` に置く
2. 使う文字を `Resources/Text/charset.txt` に書く（ここにない文字は表示されません）
3. `Resources/Text/GenerateFontAtlas.bat` を実行する → `Resources/Text/Generated/` に `.png` と `.json` ができる

取り出すときの名前は、拡張子を除いたファイル名です。

```cpp
const GameEngine::Font* font = GetFontManager()->GetFont("源直ゴシック EMG 2 - Medium");
```
