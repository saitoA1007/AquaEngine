# エンジンの構造（UML 図）

エンジンの主なクラスのつながりを、機能ごとに UML 図でまとめたページです。
見やすさのため、各クラスのメンバーは代表的なものだけを載せています。すべてのメンバーは [APIリファレンス](../api/index.rst) を見てください。

## 図の見方

| 線 | 意味 |
|---|---|
| 白い三角（実線） | 継承。三角の付いている側が基底クラス |
| 白い三角（点線） | インターフェースの実装。三角の付いている側がインターフェース |
| 黒いひし形 | ひし形の付いている側が、相手を持っている。持ち主が消えると相手も消える（`unique_ptr` やメンバー変数） |
| 矢印（実線） | 矢印の先を参照している。持ち主は別にいる（ポインタ） |
| 矢印（点線） | 処理の中で、矢印の先を使う、または作る |

線の端の `*` は、複数あることを表します。図が枠からはみ出しているときは、横にスクロールできます。

## 全体の構成

`Engine` は、機能ごとに分かれた**サブシステム**を持っています。
サブシステムは `SubsystemRegistry` に登録した順に初期化され、逆の順に終了します。

```mermaid
classDiagram
    direction TB
    class Engine {
        +RunEngine(hInstance, setupScenes)
        -Initialize()
        -MainLoop()
        -RunFrame()
        -Finalize()
    }
    class SubsystemRegistry {
        +Register(name, subsystem)
        +InitializeAll()
        +FinalizeAll()
    }
    class IEngineSubsystem {
        <<interface>>
        +Initialize()
        +Update()
        +Finalize()
    }
    class EngineSubsystemBase {
        <<abstract>>
        +SetContext(context)
        #GetContext() EngineContext
    }

    Engine *-- SubsystemRegistry
    SubsystemRegistry --> "*" IEngineSubsystem
    IEngineSubsystem <|.. CoreSubsystem
    IEngineSubsystem <|.. EngineSubsystemBase
    EngineSubsystemBase <|-- GraphicsSubsystem
    EngineSubsystemBase <|-- ResourceSubsystem
    EngineSubsystemBase <|-- InputSubsystem
    EngineSubsystemBase <|-- SceneSubsystem
    EngineSubsystemBase <|-- EditorSubsystem
```

6つのサブシステムは、すべて `Engine` が持っています（図では線を省いています）。
`EngineSubsystemBase` を継承したサブシステムは、`EngineContext` を通してほかのサブシステムを参照できます。

| サブシステム（初期化の順） | 持っている主な機能 |
|---|---|
| `CoreSubsystem` | `WindowsApp`、`FpsCounter` |
| `GraphicsSubsystem` | `GraphicsDevice`、`RenderPipeline`、`RenderQueue`、`PostEffectManager` など |
| `ResourceSubsystem` | `TextureManager`、`ModelManager`、`AnimationManager`、`FontManager`、`EffectsManager`、`GameParamEditor` |
| `InputSubsystem` | `Input`、`InputCommand` |
| `SceneSubsystem` | `SceneManager`、`SceneRegistry`、`GameObjectManager`、`CollisionManager` など |
| `EditorSubsystem` | エディタの各ウィンドウ。Release ビルドには含まれません |

## シーン

`SceneManager` が今のシーンを1つだけ持ち、`SceneRegistry` に登録された名前から次のシーンを作ります。
使い方は [シーンを作る](scene.md) を見てください。

```mermaid
classDiagram
    direction TB
    class SceneManager {
        +Update()
        +Draw()
        +ChangeScene(sceneName)
    }
    class SceneRegistry {
        +RegisterScene~T~(sceneName)
        +SetDefaultScene(sceneName)
        +CreateScene(sceneName) IScene
    }
    class IScene {
        <<interface>>
        +Initialize()
        +Update()
        +DebugUpdate()
        +Draw()
        +IsFinished() bool
        +NextSceneName() string
        +GetTransitionEffect() ITransitionEffect
    }
    class SceneBase {
        <<abstract>>
        #Finish()
        #GetInputCommand() InputCommand
        #GetGameObjectManager() GameObjectManager
        #GetRenderQueue() RenderQueue
    }
    class SceneContext {
        <<struct>>
        +input
        +modelManager
        +gameObjectManager
        +renderQueue
    }
    class SceneTransition {
        +Start(effect)
        +IsMidTransition() bool
    }
    class ITransitionEffect {
        <<interface>>
        +Update(timer)
        +Draw()
        +IsMidTransition(timer) bool
        +GetMaxTime() float
    }

    SceneManager --> SceneRegistry
    SceneManager *-- IScene
    SceneManager *-- SceneTransition
    SceneTransition *-- ITransitionEffect
    SceneRegistry ..> IScene : 作る
    SceneRegistry *-- SceneContext
    IScene <|.. SceneBase
    SceneBase *-- SceneContext
```

## ゲームオブジェクト

`GameObjectManager` がすべてのゲームオブジェクトを持ち、毎フレーム `Update()` と `Draw()` を呼びます。
使い方は [ゲームオブジェクトを作る](game_object.md) を見てください。

```mermaid
classDiagram
    direction TB
    class GameObjectManager {
        +AddObject~T~(args) T
        +RemoveObject(object)
        +UpdateAll()
        +DrawAll()
    }
    class IGameObject {
        <<interface>>
        +Initialize()
        +Update()
        +Draw()
        +DebugUpdate()
        +Destroy()
    }
    class GameObject {
        +SetUpdateOrder(order)
        +SetActive(active)
        #GetRenderQueue() RenderQueue
    }
    class StaticGameObject {
        エディタで配置するオブジェクト
    }
    class DestructibleObject {
        破壊できるオブジェクト
    }
    class MeltingIceObject {
        溶ける氷
    }

    GameObjectManager *-- "*" IGameObject
    IGameObject <|.. GameObject
    GameObject <|-- StaticGameObject
    GameObject <|-- DestructibleObject
    GameObject <|-- MeltingIceObject
    GameObject <|-- ParticleBehavior
    GameObject <|-- EffectsManager
    StaticGameObjectManager --> GameObjectManager
    StaticGameObjectManager --> "*" StaticGameObject
```

### ModelComponent

`ModelComponent` は、オブジェクトごとに違うもの（位置・マテリアル）を自分で持ち、共有する `Model` は参照だけします。

```mermaid
classDiagram
    direction LR
    class ModelComponent {
        +worldTransform_
        +materialData_
        +Update()
        +Draw(renderQueue)
        +DrawRaytracing(renderQueue)
        +SetAnimator(animator)
    }
    ModelComponent *-- WorldTransform
    ModelComponent *-- "*" Material
    ModelComponent *-- "*" RefBuffer
    ModelComponent --> Model
    ModelComponent --> Animator
    ModelComponent ..> RenderQueue : 描画を登録
```

## 当たり判定

コライダーは、作られたときに自分を `CollisionManager` に登録し、消えるときに解除します。
そのため `CollisionManager` は、コライダーを持たずに参照だけします。使い方は [当たり判定](collision.md) を見てください。

```mermaid
classDiagram
    direction TB
    class CollisionManager {
        +CheckAllCollisions()
        +AddCollider(collider)
        +RemoveCollider(collider)
    }
    class Collider {
        <<abstract>>
        +GetCollisionData() CollisionData
        +SetWorldPosition(position)
        +SetCollisionAttribute(attribute)
        +SetCollisionMask(mask)
        +SetOnCollisionEnterCallback(callback)
        +SetOnCollisionStayCallback(callback)
        +SetOnCollisionExitCallback(callback)
    }
    class CollisionResult {
        <<struct>>
        +contactPosition
        +contactNormal
        +penetrationDepth
        +userData
    }
    class UserData {
        <<struct>>
        +typeID
        +object
        +As~T~() T
    }

    CollisionManager --> "*" Collider
    CollisionManager ..> CollisionResult : 作って渡す
    Collider <|-- SphereCollider
    Collider <|-- AABBCollider
    Collider <|-- OBBCollider
    Collider <|-- SegmentCollider
    Collider *-- UserData
    CollisionResult *-- UserData
    UserData --> IGameObject
```

## リソース

読み込んだ素材は、`ResourceSubsystem` が持つ各マネージャーが管理します。
使い方は [リソースの読み込み](resources.md) を見てください。

```mermaid
classDiagram
    direction LR
    class TextureManager {
        +GetHandleByName(name) uint32_t
    }
    class ModelManager {
        +GetNameByModel(name) Model
    }
    class AnimationManager {
        +GetNameByAnimations(name)
    }
    class FontManager {
        +GetFont(name) Font
    }

    ResourceSubsystem *-- TextureManager
    ResourceSubsystem *-- ModelManager
    ResourceSubsystem *-- AnimationManager
    ResourceSubsystem *-- FontManager
    ResourceSubsystem *-- EffectsManager
    ResourceSubsystem *-- GameParamEditor
    ResourceSubsystem ..> AudioManager : 初期化と読み込み
    TextureManager *-- "*" Texture
    ModelManager *-- "*" Model
    AnimationManager *-- "*" AnimationData
    FontManager *-- "*" Font
```

`AudioManager` はどのサブシステムにも持たれず、`AudioManager::GetInstance()` で取り出すシングルトンです。

### モデルとアニメーション

```mermaid
classDiagram
    direction LR
    class Model {
        +SetDefaultColor(color)
        +SetDefaultTextureHandle(handle)
    }
    class Animator {
        +Initialize(model, animationData)
        +ComputeUpdate()
    }

    Model *-- "*" Mesh
    Model *-- "*" Material
    Model *-- Skeleton
    Mesh *-- VertexBuffer
    Mesh *-- IndexBuffer
    Mesh *-- BLAS
    Animator --> Model
    Animator --> AnimationData
    Animator *-- SkinCluster
```

## エフェクト

エフェクトは、パーティクルを1つずつ受け持つ `EffectModule` を組み合わせて作られます。
パーティクルの動きは、`ParticleModuleBase` を継承したモジュールの組み合わせで決まります。

```mermaid
classDiagram
    direction TB
    class EffectsManager {
        +Play(name, pos) EffectObject
        +GetEffect(name) EffectObject
        +StopAll()
    }
    class EffectAsset {
        <<struct>>
        +name
        +duration
        +isLoop
        +tracks
    }
    class EffectObject {
        +Play(pos)
        +Stop()
        +SetPosition(pos)
    }
    class ParticleModuleBase {
        <<abstract>>
        +Register(param)
        +Create(particleData)
        +Update(particleData, time)
    }
    class 発生時のモジュール {
        VelocityEmitModule
        ShapeEmitModule
        ColorEmitModule
        など
    }
    class 更新時のモジュール {
        SizeOverLifeTimeModule
        AttractionModule
        TrailModule
        など
    }

    EffectsManager *-- "*" EffectAsset
    EffectsManager *-- "*" EffectObject
    EffectObject ..> EffectAsset : 設定を読む
    EffectObject *-- "*" EffectModule
    EffectModule *-- ParticleBehavior
    ParticleBehavior *-- ModulesControl
    ParticleBehavior --> Model
    ModulesControl *-- "*" ParticleModuleBase
    ParticleModuleBase <|-- 発生時のモジュール
    ParticleModuleBase <|-- 更新時のモジュール
```

## 調整項目（パラメータ）

`DebugParameter` は変数と `GameParamEditor` の値を結び付けます。エディタで変えた値は、`Apply()` や `ApplyIfDirty()` で変数に入ります。
使い方は [デバッグパラメータ](debug_parameter.md) を見てください。

```mermaid
classDiagram
    direction LR
    class DebugParameter {
        +Register(key, value)
        +RegisterWorld(name, world)
        +Apply()
        +ApplyIfDirty() bool
    }
    class GameParamEditor {
        +LoadFiles()
        +SaveFile(rootGroupName)
        +SetActiveScene(sceneName)
    }
    class IParamBinding {
        <<interface>>
        +Apply()
        +IsDirty() bool
    }
    DebugParameter --> GameParamEditor
    DebugParameter *-- "*" IParamBinding
    IParamBinding <|.. ParamBinding
    InspectorWindow --> GameParamEditor : 値を編集
    HierarchyWindow --> GameParamEditor : 項目を選択
```

## 描画

ゲーム側は `RenderQueue` に描きたいものを登録するだけです。登録されたものは、`RenderPipeline` がフレームの最後にまとめて描画します。
使い方は [描画する](rendering.md) を見てください。

```mermaid
classDiagram
    direction TB
    class RenderPipeline {
        +BeginFrame()
        +EndFrame(imGuiManager)
    }
    class RenderQueue {
        +SetCamera(camera)
        +SubmitModel(model, worldTransform)
        +SubmitRaytracingModel(model, worldTransform)
        +SubmitSprite(sprite)
        +SubmitText(text)
        +GetLightManager() LightManager
    }
    class SceneRenderManager {
        +Begin()
        +Execute()
    }
    class PostEffectManager {
        +Execute()
        +GetPostEffect~T~(name) T
    }

    RenderPipeline --> GraphicsDevice
    RenderPipeline --> SceneRenderManager
    RenderPipeline --> PostEffectManager
    RenderPipeline --> RenderPassController
    SceneRenderManager --> RenderQueue
    SceneRenderManager --> RayQueryPipeline
    SceneRenderManager --> RaytracingPipeline
    SceneRenderManager *-- TLAS
    SceneRenderManager ..> ModelRenderer
    SceneRenderManager ..> SpriteRenderer
    RenderQueue *-- LightManager
    RenderQueue --> Camera
    PostEffectManager --> RenderPassController
    RenderPassController *-- "*" RenderPass
    RenderPassController --> RenderTextureManager
    RenderTextureManager *-- "*" RenderTexture
```

`TLAS` などを除き、ここに出てくる管理クラスは `GraphicsSubsystem` がまとめて持っています。

### ポストエフェクト

ポストエフェクトは、エディタで編集できる**グラフ**（`PostEffectGraph`）のつながりに沿って実行されます。

```mermaid
classDiagram
    direction TB
    class IPostEffect {
        <<interface>>
        +Update()
        +Draw(commandList, srvManager)
        +IsActive() bool
    }
    class PostEffectBase {
        <<abstract>>
    }
    class 各エフェクト {
        Bloom
        ToneMapping
        ColorGrading
        Fog
        など
    }
    PostEffectManager *-- PostEffectRegistry
    PostEffectManager *-- PostEffectGraph
    PostEffectGraph *-- "*" PostEffectNode
    PostEffectRegistry *-- "*" IPostEffect
    PostEffectNode --> IPostEffect
    IPostEffect <|.. PostEffectBase
    PostEffectBase <|-- 各エフェクト
```

### GPU のリソース

GPU のメモリを使うクラスは `GpuResource` を継承しています。シェーダーから番号で参照するものは `SrvResource` を継承します。

```mermaid
classDiagram
    direction LR
    class GpuResource {
        #resource_
    }
    class SrvResource {
        #srvIndex_
    }
    GpuResource <|-- SrvResource
    GpuResource <|-- ConstantBuffer
    GpuResource <|-- BLAS
    SrvResource <|-- VertexBuffer
    SrvResource <|-- IndexBuffer
    SrvResource <|-- StructuredBuffer
    SrvResource <|-- Texture
    SrvResource <|-- RenderTexture
    SrvResource <|-- TLAS
```

`GraphicsDevice` は、DirectX 12 の基本機能をまとめて持っています。

```mermaid
classDiagram
    direction LR
    GraphicsDevice *-- DXDevice
    GraphicsDevice *-- DXCommand
    GraphicsDevice *-- DXSwapChain
    GraphicsDevice *-- DXFence
    GraphicsDevice *-- DXRenderTarget
    GraphicsDevice *-- DXDepthStencil
    GraphicsDevice *-- SrvManager
    GraphicsDevice *-- RtvManager
    GraphicsDevice *-- DsvManager
    GraphicsDevice *-- FrameUploader
```

## エディタ

ウィンドウは `IEditorWindow` を継承して作り、`EditorWindowManager` に登録します。

```mermaid
classDiagram
    direction LR
    class EditorWindowManager {
        +RegisterWindow(window)
        +DrawAllWindows()
    }
    class IEditorWindow {
        <<interface>>
        +Draw(isOpen)
        +GetName() string
    }
    EditorSubsystem *-- EditorWindowManager
    EditorSubsystem *-- EditorToolBar
    EditorSubsystem *-- ViewOptionsBar
    EditorSubsystem *-- AddObjectBar
    ViewOptionsBar *-- DebugCamera
    AddObjectBar *-- EditorCommandHistory
    EditorCommandHistory *-- "*" IEditorCommand
    EditorWindowManager *-- "*" IEditorWindow
    IEditorWindow <|.. SceneWindow
    IEditorWindow <|.. HierarchyWindow
    IEditorWindow <|.. InspectorWindow
    IEditorWindow <|.. AssetWindow
    IEditorWindow <|.. ConsoleWindow
    IEditorWindow <|.. PerformanceWindow
    IEditorWindow <|.. EffectEditorWindow
    IEditorWindow <|.. PostEffectWindow
    IEditorWindow <|.. MaterialNodeWindow
    IEditorWindow <|.. PixWindow
```

## 処理の流れ

### 起動から終了まで

```mermaid
sequenceDiagram
    participant Main as WinMain
    participant Engine
    participant Registry as SubsystemRegistry
    participant Scene as SceneSubsystem

    Main->>Engine: RunEngine(hInstance, SetupScenes)
    Engine->>Engine: サブシステムを作る
    Engine->>Registry: Register()（6つを順番に）
    Engine->>Registry: InitializeAll()
    Engine->>Main: SetupScenes(SceneRegistry)
    Note over Main: シーンを登録する
    Engine->>Engine: SceneContext を作り SceneRegistry に渡す
    Engine->>Scene: SceneInitialize()
    Note over Scene: 最初のシーンを作る
    Engine->>Engine: WarmUp()（FPS が安定するまで待つ）
    loop ウィンドウが閉じられるまで
        Engine->>Engine: RunFrame()
    end
    Engine->>Registry: FinalizeAll()（逆の順番）
```

### 1フレームの流れ

```mermaid
sequenceDiagram
    participant Engine
    participant Objects as GameObjectManager
    participant Scene as SceneManager
    participant Collision as CollisionManager
    participant Queue as RenderQueue
    participant Pipeline as RenderPipeline

    Engine->>Engine: FPS と入力を更新
    Engine->>Pipeline: BeginFrame()
    Pipeline->>Queue: 前のフレームの登録を消す
    Engine->>Engine: エディタを更新（Release 以外）
    alt 再生中
        Engine->>Objects: UpdateAll()
        Engine->>Scene: Update()
        Engine->>Collision: CheckAllCollisions()
    else エディタで停止中
        Engine->>Scene: DebugSceneUpdate()
    end
    Engine->>Scene: Draw()
    Scene->>Queue: 描画を登録
    Engine->>Objects: DrawAll()
    Objects->>Queue: 描画を登録
    Engine->>Pipeline: EndFrame()
    Pipeline->>Queue: 登録されたものを取り出す
    Note over Pipeline: シーン → ポストエフェクト → 画面に表示
```

`Engine` は、実際には各サブシステムを通してこれらのクラスを呼び出しています（図では省いています）。

### シーンの切り替え

```mermaid
sequenceDiagram
    participant Current as 今のシーン
    participant Manager as SceneManager
    participant Transition as SceneTransition
    participant Objects as GameObjectManager
    participant Registry as SceneRegistry
    participant Next as 次のシーン

    Current->>Current: Finish()
    Manager->>Current: IsFinished()
    Manager->>Current: GetTransitionEffect()
    Manager->>Transition: Start(effect)
    Note over Manager,Transition: 演出の間、シーンの Update() は止まる
    Manager->>Transition: IsMidTransition()
    Manager->>Current: NextSceneName()
    Manager->>Objects: ClearAll()
    Manager->>Current: 破棄
    Manager->>Registry: CreateScene(次のシーン名)
    Registry->>Next: SceneContext を渡して作る
    Manager->>Next: Initialize()
    Manager->>Next: Update()（1回だけ）
    Note over Manager,Next: 演出が終わると、毎フレームの Update() が始まる
```
