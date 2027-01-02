#include "pch.h"
#include "DimmerUI.h"
#include "EasingManager.h"
#include "FpsCounter.h"
using namespace GameEngine;

DimmerUI::DimmerUI(std::string name, GameEngine::DebugParameter* debugParame, bool isFrameActive) {
	name_ = name;

	isFrameActive_ = isFrameActive;

	int i = 0;
	debugParame->Register("MaxTime", maxTime_, i++, name_);
	debugParame->Register("ScaleRatio", scaleRatio_, i++, name_);
	debugParame->RegisterSprite("Text", sprite_, name_);
	debugParame->RegisterWorld("BaseWorld", world_, name_);
	sprite_.SetParent(&world_);

	// フレームを有効化
	if (isFrameActive_) {
		frameSprite_ = std::make_unique<Sprite>();
		debugParame->RegisterSprite("Frame", *frameSprite_, name_);
		frameSprite_->SetParent(&world_);
	}
}

void DimmerUI::Initialize() {
	// アニメーション途中で止まっていた場合は元の大きさに戻す
	if (isPlay_) {
		world_.transform_.scale = startScale_;
	}
	startScale_ = world_.transform_.scale;
	endScale_ = startScale_ * scaleRatio_;

	timer_ = 0.0f;
	isPlay_ = false;
}

void DimmerUI::Update() {

	if (isPlay_) {
		timer_ += FpsCounter::GetGameDeltaTime() / maxTime_;

		// 前半で拡大、後半で元の大きさに戻す
		if (timer_ <= 0.5f) {
			float localT = timer_ / 0.5f;
			world_.transform_.scale = Lerp(startScale_, endScale_, localT, EaseType::kEaseInOutQuad);
		} else {
			float localT = (timer_ - 0.5f) / 0.5f;
			world_.transform_.scale = Lerp(endScale_, startScale_, localT, EaseType::kEaseInOutQuad);
		}

		if (timer_ >= 1.0f) {
			world_.transform_.scale = startScale_;
			timer_ = 0.0f;
			isPlay_ = false;
		}
	}

	// 更新
	world_.UpdateTransformMatrix();
	sprite_.Update();
	if (text_) {
		text_->color_ = sprite_.color_;
		text_->Update();
	}
	if (isFrameActive_) {
		frameSprite_->Update();
	}
}

void DimmerUI::Draw() {

	// フレーム描画
	if (isFrameActive_) {
		GetRenderQueue()->SubmitSprite(frameSprite_.get());
	}

	// 描画
	if (text_) {
		GetRenderQueue()->SubmitText(text_.get());
	} else {
		GetRenderQueue()->SubmitSprite(&sprite_);
	}
}

void DimmerUI::SetText(const GameEngine::Font* font, const std::string& str, float size) {
	text_ = std::make_unique<Text>(font, str);
	text_->anchorPoint_ = { 0.5f,0.5f };
	text_->scale_ = { size,size };
	text_->SetParent(&world_);
}