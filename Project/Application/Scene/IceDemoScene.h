#pragma once
#include <array>
#include <memory>
#include <vector>
#include "SceneBase.h"

// エンジン機能をインクルード
#include "Camera.h"
#include "Model.h"
#include "WorldTransform.h"
#include "Animator.h"
#include "ParticleBehavior.h"
#include "Material.h"
#include "RefBuffer.h"
#include "IceMaterial.h"
#include "Collider.h"
#include "DestructibleObject.h"
#include "MeltingIceObject.h"
#include "ModelComponent.h"
#include "Text.h"
#include "Sprite.h"

#include "Application/Scene/Transition/Fade.h"

class FructureDemo;

/// <summary>
/// 氷の表現(破壊、光の吸収、コースティクス、溶け方)を確認するためのデモシーン
/// </summary>
class IceDemoScene : public GameEngine::SceneBase {
public:
	/// <summary>
	/// 操作方法を登録し、氷の各デモのオブジェクトを生成する
	/// </summary>
	/// <param name="context">シーンで使うエンジン機能</param>
	explicit IceDemoScene(const GameEngine::SceneContext& context);

	/// <summary>
	/// デストラクタ
	/// </summary>
	~IceDemoScene();

	/// <summary>
	/// 初期化
	/// </summary>
	/// <param name="input"></param>
	void Initialize() override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update() override;

	/// <summary>
	/// デバック時、処理して良いものを更新する
	/// </summary>
	void DebugUpdate() override;

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw() override;

	/// <summary>
	/// 次のシーン遷移する場面の名前を取得
	/// </summary>
	/// <returns></returns>
	std::string NextSceneName() override { return "Game"; }

	/// <summary>
	/// 遷移する演出
	/// </summary>
	/// <returns></returns>
	std::unique_ptr<ITransitionEffect> GetTransitionEffect() override { return std::make_unique<Fade>(); }

private: // 表示するデモの切り替え

	enum class DemoView : int {
		kFracture,   // 破片のデモ
		kAbsorption, // 吸収の比較サンプル
		kCausticLoad,// コースティクスの負荷の計測
		kMelt,       // 氷が溶ける様子

		kCount
	};

	// 注視点の周りを回るカメラの状態
	struct OrbitCamera {
		Vector3 target;  // 注視点
		float yaw;       // Y軸周りの角度
		float pitch;     // 見下ろす角度
		float distance;  // 注視点からカメラまでの距離
	};

private: // シーン機能

	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "DemoScene" };

	// メインカメラ
	std::unique_ptr<GameEngine::Camera> mainCamera_;

	float intensity_ = 0.8f;
	Vector3 dir_ = { 0.0f,-1.0f,0.0f };
	Vector4 lightColor_ = { 1.0f,1.0f,1.0f,1.0f };

	Vector4 color_ = { 1.0f,1.0f,1.0f,1.0f };
	float roughness_ = 0.5f;
	// 屈折
	float ior_ = GameEngine::kIceIor;

	float timer_ = 0.0f;
	float maxTime_ = 1.0f;
	GameEngine::EaseCurve easeCurve_;

	// 選んでいるデモ
	DemoView view_ = DemoView::kCausticLoad;

	// デモごとのカメラ。切り替えても各デモの見ていた位置を覚えておく
	std::array<OrbitCamera, static_cast<size_t>(DemoView::kCount)> orbitCameras_{};
	// 前のフレームのマウスの位置
	Vector2 preMousePosition_ = { 0.0f,0.0f };


	// 比較サンプルに置くオブジェクト
	std::vector<std::unique_ptr<GameEngine::ModelComponent>> sampleObjects_;
	// 比較サンプルの氷のマテリアル
	std::vector<std::unique_ptr<GameEngine::IceMaterial>> sampleIceMaterials_;
	// 各マテリアルが旧RGB側か
	std::vector<bool> sampleIsLegacy_;
	// 各マテリアルが何番目の厚さの板か
	std::vector<size_t> sampleThicknessIndex_;

	// 比較サンプルの原点。破片のデモと重ならないよう離して置く
	const Vector3 kSampleOrigin = { 60.0f, 0.0f, 0.0f };
	// 並べる氷の厚さ(ワールド単位)
	const std::vector<float> kSampleThicknesses = { 0.5f, 1.0f, 2.0f, 4.0f, 8.0f };
	// 厚さごとの粗さ。同じ厚さの左右の板は同じ値にする
	std::vector<float> sampleRoughness_ = std::vector<float>(kSampleThicknesses.size(), 0.0f);

	// 右側の板を旧RGBの吸収にするか。falseなら両方スペクトル
	bool compareLegacy_ = true;


	// 計測の原点。他のデモがコースティクスの範囲に入らないよう離して置く
	const Vector3 kCausticOrigin = { -60.0f, 0.0f, 0.0f };
	// 格子の1辺に並べる氷の数
	static constexpr int kCausticGridSize = 8;
	// 置ける氷の数
	static constexpr int kMaxCausticIce = kCausticGridSize * kCausticGridSize;

	// 床
	std::unique_ptr<GameEngine::ModelComponent> causticFloor_;
	// 球と傾けた立方体の氷を、置ける数だけ作っておく
	std::vector<std::unique_ptr<GameEngine::ModelComponent>> causticSpheres_;
	std::vector<std::unique_ptr<GameEngine::ModelComponent>> causticCubes_;
	// 計測用の氷が共有するマテリアル
	std::unique_ptr<GameEngine::IceMaterial> causticIceMaterial_;

	// 表示する氷の数
	int iceCount_ = 16;
	// 氷を球にするか。falseなら傾けた立方体
	bool useSphereIce_ = true;

	// 床の色の候補の番号
	int floorColorIndex_ = 0;
	// 床の粗さの初期値
	float floorRoughness_ = 0.5f;

	// CPUのフレーム時間の平均(ミリ秒)。GPU時間はエンジンのPerformanceウィンドウで見る
	static constexpr int kAverageFrames = 30;
	float cpuFrameSum_ = 0.0f;
	int cpuFrameCount_ = 0;
	float cpuFrameAverage_ = 0.0f;

	// 破片のデモ
	FructureDemo* fractureDemo_ = nullptr;

	// 破片のデモで動かす球。当たり判定の球と同じ位置に描く
	std::unique_ptr<GameEngine::ModelComponent> fractureBall_;
	// 気泡を表示するか
	bool fractureBubble_ = true;
	// 表面の削れを表示するか
	bool fractureSurface_ = true;
	// 気泡と削れを戻すための元の値
	float fractureBubbleDepth_ = 0.0f;
	float fractureChipStrength_ = 0.0f;
	float fractureEdgeStrength_ = 0.0f;
	float fractureMicroStrength_ = 0.0f;

	// 溶けるデモの原点。他のデモと重ならないよう離して置く
	const Vector3 kMeltOrigin = { 0.0f, 0.0f, 60.0f };
	// SDFで溶ける氷。立方体とつららを用意して切り替える
	std::array<std::unique_ptr<GameEngine::MeltingIceObject>, 2> meltObjects_;
	// 表示している溶ける氷
	GameEngine::MeltingIceObject* meltObject_ = nullptr;
	// 表示している溶ける氷の番号
	int meltModelIndex_ = 0;
	// 溶ける氷を置く床
	std::unique_ptr<GameEngine::ModelComponent> meltFloor_;
	// 溶け始めから溶けきるまでの秒数
	float meltDuration_ = 8.0f;
	// 溶けきったら少し待って最初から繰り返すか
	bool meltLoop_ = true;
	// 溶けきってからの待ち時間
	float meltLoopTimer_ = 0.0f;

private: // 操作説明

	// 説明の背景
	GameEngine::Sprite guidePanel_;
	// デモの名前
	std::unique_ptr<GameEngine::Text> guideTitle_;
	// 操作方法
	std::unique_ptr<GameEngine::Text> guideBody_;
	// 現在の設定と計測値
	std::unique_ptr<GameEngine::Text> guideStatus_;
	// 説明を表示するか
	bool isGuideVisible_ = true;

private:

	// キーボードでデモを操作する。リリース版でも動く
	void UpdateKeyboard();

	// デモごとのキーボード操作
	void UpdateFractureKeyboard();
	void UpdateAbsorptionKeyboard();
	void UpdateCausticKeyboard();
	void UpdateMeltKeyboard();

	// 表示するデモを切り替える
	void ChangeView(DemoView view);

	// 破片のデモの球を、当たり判定に合わせて動かす
	void UpdateFractureBall();

	// 破片の氷の気泡と削れを反映する
	void ApplyFractureMaterial();

	// 操作説明の文字を作る
	void BuildGuide();

	// 現在の設定を文字にする
	void UpdateGuideStatus();

	// 操作説明の位置と背景を更新する
	void UpdateGuideLayout();

	// デモごとのカメラとライトを反映する
	void ApplyViewCameraAndLight();

	// デモごとのカメラの初期状態
	OrbitCamera GetDefaultOrbitCamera(DemoView view) const;

	// マウスでカメラを操作する。右ドラッグで回転、中ドラッグで移動、ホイールで距離
	void UpdateMouseCamera();

	// 床と、並べられるだけの氷を作る。表示する数はiceCount_で変える
	void BuildCausticLoadSample();

	// 計測用の氷の位置。数が増えても中心に寄るよう、手前から順に格子に並べる
	Vector3 GetCausticIcePosition(size_t index) const;

	// 計測の条件とコースティクスの設定を操作する
	void DrawCausticLoadGui();

	// 厚さの違う氷の板を、スペクトルと旧RGBで1組ずつ並べる
	void BuildAbsorptionSample();

	// 比較用の氷の板を置く。frontCenterは手前の面の中心で、そこからカメラと反対向きへthicknessIndex番目の厚さだけ伸ばす
	void AddSampleSlab(const Vector3& frontCenter, size_t thicknessIndex, bool legacyRgb);

	// 床と溶ける氷を置く
	void BuildMeltSample();

	// 溶ける氷を最初の状態に戻して、溶け始める
	void RestartMelt();

	// 表示する溶ける氷を切り替える
	void ChangeMeltModel(int index);

	// 溶ける氷の更新。溶けきったら繰り返す
	void UpdateMelt();

	// 溶けるデモの設定を操作する
	void DrawMeltGui();

	// 比較サンプルの吸収の計算方法を反映する
	void ApplySampleAbsorptionMode();

	// 比較サンプルの厚さごとの粗さを反映する
	void ApplySampleRoughness();

	// サンプルを見るカメラの位置
	Vector3 GetSampleCameraPosition() const;
};
