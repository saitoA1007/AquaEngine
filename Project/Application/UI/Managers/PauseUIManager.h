#pragma once
#include <array>
#include "GameObject.h"
#include "DebugParameter.h"
#include "Sprite.h"
#include "Application/UI/Effects/DimmerUI.h"

// 前方宣言
namespace GameEngine {
	class TextureManager;
	class FontManager;
}

/// <summary>
/// ポーズUIの管理
/// </summary>
class PauseUIManager : public GameEngine::GameObject {
public:
	
	// 選択している状態
	enum class SelectType {
		kBack,      // 戻る
		kRetry,     // やり直す
		kOption,    // オプション
		kBackTitle, // タイトルに戻る

		kMaxCount
	};

	// 現在のフェーズ
	enum class Phase {
		kIn,
		kOut,
	};

public:
	/// <summary>
	/// 使用するテクスチャを取得し、ポーズ画面のUIを生成する
	/// </summary>
	/// <param name="textureManager">テクスチャの管理機能</param>
	/// <param name="fontManager">フォントの管理機能</param>
	PauseUIManager(GameEngine::TextureManager* textureManager, GameEngine::FontManager* fontManager);

	~PauseUIManager() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

public:

	// アニメーションを開始する
	void Play(Phase phase) {
		isAnimation_ = true;
		timer_ = 0.0f;
		phase_ = phase;
	}

	/// <summary>
	/// アニメーション中か
	/// </summary>
	/// <returns>アニメーション中ならtrue</returns>
	bool IsAnimation() const { return isAnimation_; }

	/// <summary>
	/// 現在の段階を取得
	/// </summary>
	Phase GetPhase() const { return phase_; }

	/// <summary>
	/// 選択中の項目を取得、設定
	/// </summary>
	SelectType GetType() const { return type_; }

	SelectType SetType(SelectType type) { 
		return type_ = type; 
	}

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// ポーズ文字UI
	GameEngine::Sprite pauseTextSprite_;

	// 半透明の背景
	GameEngine::Sprite bgSprite_;

	// 隠れるフレーム部分
	GameEngine::Sprite frameSprite_;

	// 操作説明
	GameEngine::Sprite playGuideSprite_;

	// 戻る
	std::unique_ptr<DimmerUI> backUI_;

	// やり直す
	std::unique_ptr<DimmerUI> retryUI_;

	// オプション
	std::unique_ptr<DimmerUI> optionUI_;

	// タイトルへ戻る
	std::unique_ptr<DimmerUI> backTitleUI_;

	// 選択項目のUI
	std::array<DimmerUI*, static_cast<size_t>(SelectType::kMaxCount)> selectUIs_{};

	// 選択中のタイプ
	SelectType type_ = SelectType::kBack;

	// 現在の状態
	Phase phase_ = Phase::kIn;
	bool isAnimation_ = false;

	float timer_ = 0.0f;
	static constexpr float kInMaxTime = 1.0f;
	static constexpr float kOutMaxTime = 0.8f;

	// 表示し終わった時の値
	float bgEndAlpha_ = 0.0f;
	float pauseTextEndPosX_ = 0.0f;

private:

	// アニメーション
	void Animation();
};