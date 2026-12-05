#pragma once
#include <memory>
#include <vector>
#include"IScene.h"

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
#include "ModelComponent.h"

#include "Application/Scene/Transition/Fade.h"

class IceDemoScene : public GameEngine::IScene {
public:
	IceDemoScene();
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

		kCount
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
	float ior_ = 1.31f;

	float timer_ = 0.0f;
	float maxTime_ = 1.0f;
	GameEngine::EaseCurve easeCurve_;

	// 選んでいるデモ
	DemoView view_ = DemoView::kCausticLoad;


	// 比較サンプルに置くオブジェクト
	std::vector<std::unique_ptr<GameEngine::ModelComponent>> sampleObjects_;
	// 比較サンプルの氷のマテリアル
	std::vector<std::unique_ptr<GameEngine::IceMaterial>> sampleIceMaterials_;
	// 各マテリアルが旧RGB側か
	std::vector<bool> sampleIsLegacy_;

	// 比較サンプルの原点。破片のデモと重ならないよう離して置く
	const Vector3 kSampleOrigin_ = { 60.0f, 0.0f, 0.0f };
	// 並べる氷の厚さ(ワールド単位)
	const std::vector<float> kSampleThicknesses_ = { 0.5f, 1.0f, 2.0f, 4.0f, 8.0f };

	// 右側の板を旧RGBの吸収にするか。falseなら両方スペクトル
	bool compareLegacy_ = true;


	// 計測の原点。他のデモがコースティクスの範囲に入らないよう離して置く
	const Vector3 kCausticOrigin_ = { -60.0f, 0.0f, 0.0f };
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

	// CPUのフレーム時間の平均(ミリ秒)。GPU時間はエンジンのPerformanceウィンドウで見る
	static constexpr int kAverageFrames = 30;
	float cpuFrameSum_ = 0.0f;
	int cpuFrameCount_ = 0;
	float cpuFrameAverage_ = 0.0f;

private:

	// デモごとのカメラとライトを反映する
	void ApplyViewCameraAndLight();

	// 床と、並べられるだけの氷を作る。表示する数はiceCount_で変える
	void BuildCausticLoadSample();

	// 計測用の氷の位置。数が増えても中心に寄るよう、手前から順に格子に並べる
	Vector3 GetCausticIcePosition(size_t index) const;

	// 計測の条件とコースティクスの設定を操作する
	void DrawCausticLoadGui();

	// 厚さの違う氷の板を、スペクトルと旧RGBで1組ずつ並べる
	void BuildAbsorptionSample();

	// 比較用の氷の板を置く。frontCenterは手前の面の中心で、そこからカメラと反対向きへthicknessだけ伸ばす
	void AddSampleSlab(const Vector3& frontCenter, float thickness, bool legacyRgb);

	// 比較サンプルの吸収の計算方法を反映する
	void ApplySampleAbsorptionMode();

	// サンプルを見るカメラの位置
	Vector3 GetSampleCameraPosition() const;
};
