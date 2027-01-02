#pragma once
#include <vector>
#include "GameObject.h"
#include "Model.h"
#include "GameObjectManager.h"
#include "ModelManager.h"
#include "Wall.h"
#include "DebugParameter.h"

// 前方宣言
namespace GameEngine {
	class TextureManager;
}
class CameraController;
class Floor;

/// <summary>
/// 床、壁、背景の岩を生成してステージ全体を管理するクラス
/// </summary>
class StageManager : public GameEngine::GameObject {
public:
	/// <summary>
	/// 必要なリソースを受け取り、床、壁、背景を生成する
	/// </summary>
	/// <param name="objectManager">ゲームオブジェクトの管理機能</param>
	/// <param name="modelManager">モデルの管理機能</param>
	/// <param name="textureManager">テクスチャの管理機能</param>
	/// <param name="camera">カメラの管理機能</param>
	StageManager(GameEngine::GameObjectManager* objectManager, GameEngine::ModelManager* modelManager, GameEngine::TextureManager* textureManager, CameraController* camera);

	~StageManager() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// ステージを元の状態に戻す
	void Reset();

	// ステージの半径を取得
	float GetRadius() const { return radius_; }

private:
	GameEngine::GameObjectManager* objectManager_ = nullptr;
	GameEngine::Model* wallModel_ = nullptr;
	GameEngine::Model* wallFractureModel_ = nullptr;
	// カメラ機能
	CameraController* camera_ = nullptr;

	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 生成位置
	Vector3 centerPos_ = { 0.0f,1.0f,0.0f };
	// 辺の数
	uint32_t maxSideNumber_ = 8;
	// 半径
	float radius_ = 20.0f;
	
	// 全ての壁で共有する調整値
	WallParameter wallParameter_;

	// 壁のデータ
	std::vector<Wall*> walls_;

	// 床
	Floor* floor_ = nullptr;

private:

	// ステージを生成する
	void GenerateWalls();

	// 値を登録
	void RegisterParameter();

};