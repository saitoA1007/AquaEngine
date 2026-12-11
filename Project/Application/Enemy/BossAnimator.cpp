#include "pch.h"
#include "BossAnimator.h"
using namespace GameEngine;

BossAnimator::BossAnimator(GameEngine::Model* model, GameEngine::AnimationManager* animationManager)
	: player_(model, animationManager, {
		{ BossAnimationType::kMove, "BossBirdBaseMove" },
		{ BossAnimationType::kBreath, "BossBirdIceBreath" },
		{ BossAnimationType::kRush, "BossBirdRush" },
		{ BossAnimationType::kScream, "BossBirdScream" },
		{ BossAnimationType::kAppearance, "BossBirdAppearance" },
		{ BossAnimationType::kDeath, "BossBirdShootDown" },
		}, BossAnimationType::kMove, "基本移動") {
}

void BossAnimator::Initialize() {
	// 初期設定
	player_.Play(BossAnimationType::kMove, "基本移動");
}

void BossAnimator::Update() {
	player_.Update();
}

void BossAnimator::StartAnimation(BossAnimationType type, const std::string& animeName, bool isLoop) {
	player_.Play(type, animeName, isLoop);
}

void BossAnimator::StartAnimation(BossAnimationType type, const std::string& animeName, float maxTime, bool isLoop) {
	player_.Play(type, animeName, maxTime, isLoop);
}

void BossAnimator::Stop() {
	player_.Stop();
}

void BossAnimator::Start() {
	player_.Resume();
}
