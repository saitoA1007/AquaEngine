#pragma once
#include "GameObject.h"
#include "DebugParameter.h"
#include "Sprite.h"
#include "Text.h"

// 前方宣言
namespace GameEngine {
	class TextureManager;
	class FontManager;
}

/// <summary>
/// タイトルUIの管理
/// </summary>
class TitleUIManager : public GameEngine::GameObject {
public:
	/// <summary>
	/// タイトル画面のUIを生成する
	/// </summary>
	/// <param name="textureManager">テクスチャの管理機能</param>
	/// <param name="fontManager">フォントの管理機能</param>
	TitleUIManager(GameEngine::TextureManager* textureManager, GameEngine::FontManager* fontManager);

	~TitleUIManager() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

public:

	// 表示の有効設定
	void SetIsDraw(bool isActive) {
		isDraw_ = isActive;

		if (isDraw_) {
			titleTextSprite_.color_.w = 1.0f;
			buttonTextSprite_.color_.w = 1.0f;
			optionGuideText_->color_.w = 1.0f;
		} else {
			//　フェードアウトして非表示にする
			isActiveFadeOut_ = true;
		}
	}

	/// <summary>
	/// タイトルのUIを表示しているか
	/// </summary>
	/// <returns>表示していればtrue</returns>
	bool IsDraw() const { return isDraw_; }

	/// <summary>
	/// フェードアウト中か
	/// </summary>
	/// <returns>フェードアウト中ならtrue</returns>
	bool IsActiveFadeOut() const { return isActiveFadeOut_; }

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// タイトル文字UI
	GameEngine::Sprite titleTextSprite_;

	// ボタンUI
	GameEngine::Sprite buttonTextSprite_;

	// オプションの操作説明
	std::unique_ptr<GameEngine::Text> optionGuideText_;

	bool isDraw_ = true;
	bool isActiveFadeOut_ = false;

	float timer_ = 0.0f;
	static constexpr float kFadeOutMaxTime = 1.0f;
};