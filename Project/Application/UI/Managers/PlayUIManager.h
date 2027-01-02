#pragma once
#include "GameObject.h"
#include "Application/UI/Widgets/HpBarUI.h"
#include "Application/UI/Widgets/HpContainer.h"
#include "Application/UI/Widgets/ArrowUI.h"
#include "Application/UI/Effects/LetterboxUI.h"
#include "Application/UI/Effects/LockOnUI.h"

// 前方宣言
namespace GameEngine {
	class TextureManager;
}

/// <summary>
/// プレイUIの管理
/// </summary>
class PlayUIManager : public GameEngine::GameObject {
public:
	/// <summary>
	/// 使用するテクスチャを取得し、プレイ中のUIを生成する
	/// </summary>
	/// <param name="textureManager">テクスチャの管理機能</param>
	/// <param name="planeModel">平面モデル</param>
	PlayUIManager(GameEngine::TextureManager* textureManager, GameEngine::Model* planeModel);

	~PlayUIManager() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

public:

	/// <summary>
	/// ボスの現在のHpを設定
	/// </summary>
	/// <param name="hp">設定するHp</param>
	void SetCurrentBossHp(int32_t hp) {
		bossHpBarUI_->SetCurrentHp(hp);
	}

	/// <summary>
	/// ボスの最大Hpを設定
	/// </summary>
	/// <param name="hp">設定するHp</param>
	void SetMaxBossHp(int32_t hp) {
		bossHpBarUI_->SetMaxHp(hp);
	}

	/// <summary>
	/// プレイヤーの現在のHpを設定
	/// </summary>
	/// <param name="hp">設定するHp</param>
	void SetCurrentPlayerHp(int32_t hp) {
		playerHpUI_->SetCurrentHp(hp);
	}

	/// <summary>
	/// プレイヤーの最大Hpを設定
	/// </summary>
	/// <param name="hp">設定するHp</param>
	void SetMaxPlayerHp(int32_t hp) {
		playerHpUI_->SetMaxHp(hp);
	}

	/// <summary>
	/// 黒帯の表示の有効を設定
	/// </summary>
	/// <param name="isActive">有効にするか</param>
	void SetBarActive(bool isActive) {
		letterBoxUI_->SetBarActive(isActive);
	}

	// プレイヤーや敵のHpUIなどの表示フラグ
	void SetIsDrawGamePlayUI(bool isDraw) {
		isDrawGamePlayUI_ = isDraw;
	}

	// 操作方法UIの表示フラグ
	void SetIsDrawPlayGuide(bool isDraw) {
		isDrawPlayGuide_ = isDraw;
	}

	// チュートリアルの表示フラグ
	void SetIsDrawTutorialGuide(bool isDraw) {
		isDrawTutorialGuide_ = isDraw;
	}

	// ロックオンUIの状態を設定
	void SetLockOn(bool isLockOn, const GameEngine::WorldTransform* target) {
		lockOnUI_->SetLockOn(isLockOn, target);
	}

	// 矢印の表示フラグ
	void SetIsDrawArrowUI(bool isDraw) {
		isDrawArrowUI_ = isDraw;
	}

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 表示フラグ
	bool isDrawPlayGuide_ = true;
	bool isDrawTutorialGuide_ = true;
	bool isDrawGamePlayUI_ = true;
	bool isDrawArrowUI_ = false;

	// ボスのHpUI
	std::unique_ptr<HpBarUI> bossHpBarUI_;

	// ボスの名前
	GameEngine::Sprite bossNameSprite_;

	// プレイヤーHpUI
	std::unique_ptr<HpContainer> playerHpUI_;

	// 操作説明UI
	GameEngine::Sprite playGuideSprite_;

	// チュートリアルUI
	std::vector<GameEngine::Sprite> tutorialTextSprites_;

	// 黒帯表示
	std::unique_ptr<LetterboxUI> letterBoxUI_;

	// 矢印ui
	std::unique_ptr<ArrowUI> arrowUI_;

	// ロックオンUI
	std::unique_ptr<LockOnUI> lockOnUI_;
};