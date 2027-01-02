#include "pch.h"
#include "PlayerEffectManager.h"
#include "Effect/ShockWave.h"
#include "Effect/ShockFloor.h"
#include "FpsCounter.h"
#include "MyMath.h"
using namespace GameEngine;

PlayerEffectManager::PlayerEffectManager(GameEngine::GameObjectManager* objectManager, GameEngine::ModelManager* modelManager,
	GameEngine::TextureManager* textureManager, GameEngine::EffectsManager* effectsManager) {

	// エフェクト管理機能を取得
	effectsManager_ = effectsManager;

	// プレイヤーがボスに攻撃を当てた時のエフェクト
	playerHitAttackEffects_.reserve(2);
	for (int i = 0; i < 2; ++i) {
		std::unique_ptr<EffectObject> effectObject = effectsManager_->GetEffect("BossHitEffect");
		if (effectObject) {
			playerHitAttackEffects_.push_back(std::move(effectObject));
		}
	}

	// 落下エフェクト
	downAttackEffect_ = effectsManager_->GetEffect("PlayerDownAttackEffect");

	// エフェクト用のモデルは光の影響を受けないよう、ライティングを無効にする
	auto* shockWaveModel = modelManager->GetNameByModel("RushPower.obj");
	shockWaveModel->SetDefaultIsEnableLight(false);
	auto* planeXZModel = modelManager->GetNameByModel("planeXZ.obj");
	planeXZModel->SetDefaultIsEnableLight(false);
	auto* planeXYmodel = modelManager->GetNameByModel("plane.obj");
	planeXYmodel->SetDefaultIsEnableLight(false);

	auto* waveModel = modelManager->GetNameByModel("rushWave.obj");
	waveModel->SetDefaultIsEnableLight(false);

	objectManager_ = objectManager;

	shockModel_ = shockWaveModel;
	planeXZmodel_ = planeXZModel;
	planeXYmodel_ = planeXYmodel;

	crackGH_ = textureManager->GetHandleByName("FX01_Crack_01.png");
	dissolveNoiseGH_ = textureManager->GetHandleByName("noise0.png");
	dissolveCrackGH_ = textureManager->GetHandleByName("FX01_Crack_01_crunch.png");
	shockGH_ = textureManager->GetHandleByName("Power.png");
	blastGH_ = textureManager->GetHandleByName("FX01_Flare_03.png");

	blastEffect_ = objectManager_->AddObject<ParticleBehavior>("HitEffect", 16, textureManager, planeXYmodel);
	blastEffect_->SetIsLoop(false);

	afterEffect_ = objectManager_->AddObject<ParticleBehavior>("HitAfterEffect", 32, textureManager, planeXYmodel);
	afterEffect_->SetIsLoop(false);

	// 着地エフェクト
	landingEffect_ = objectManager_->AddObject<ParticleBehavior>("PlayerLandingEffect", 32, textureManager, waveModel);
	landingEffect_->SetIsLoop(false);

	// 歩いた時のエフェクト
	moveEffect_ = objectManager_->AddObject<ParticleBehavior>("PlayerMoveParticle", 32, textureManager, planeXYmodel);
	moveEffect_->SetIsLoop(false);

	// プレイヤーのヒットエフェクト
	uint32_t hitEffectGH = textureManager->GetHandleByName("HitEffect.png");
	playerHitAttackEffect_ = objectManager_->AddObject<PlayerHitAttackEffect>(hitEffectGH, planeXYmodel);
	playerHitAttackEffect_->SetActive(false);

	// チャージ演出
	chargeEffect_ = objectManager_->AddObject<ParticleBehavior>("PlayerChargeParticle", 32, textureManager, waveModel);
	chargeEffect_->SetIsLoop(false);
	// 発生位置は親からの相対位置にする
	chargeParentMatrix_ = Matrix4x4::MakeTranslateMatrix({ 0.0f,0.0f,0.0f });
	chargeEffect_->SetEmitterPos({ 0.0f,0.0f,0.0f });
	chargeEffect_->SetParent(&chargeParentMatrix_, ParticleSimulationSpace::kLocal);

	// 突進エフェクト
	rushAttackEffect_ = effectsManager_->GetEffect("PlayerRushEffect");
	if (rushAttackEffect_) {
		// プレイヤーに追従させるため、発生位置は親からの相対位置にする
		rushParentMatrix_ = Matrix4x4::MakeTranslateMatrix({ 0.0f,0.0f,0.0f });
		rushAttackEffect_->SetParent(&rushParentMatrix_, ParticleSimulationSpace::kLocal);
	}

	// ダメージを受けた時のエフェクト
	hitEffect_ = effectsManager_->GetEffect("PlayerHitEffect");

	// 突進で壁に衝突した時の衝撃波
	wallHitEffects_.reserve(2);
	for (int i = 0; i < 2; ++i) {
		std::unique_ptr<EffectObject> effectObject = effectsManager_->GetEffect("PlayerWallHitEffect");
		if (effectObject) {
			wallHitEffects_.push_back(std::move(effectObject));
		}
	}

	// 突進開始時の空気の渦とリング
	rushStartEffect_ = effectsManager_->GetEffect("PlayerRushStartEffect");
	if (rushStartEffect_) {
		rushStartMatrix_ = Matrix4x4::MakeTranslateMatrix({ 0.0f,0.0f,0.0f });
		rushStartEffect_->SetParent(&rushStartMatrix_, ParticleSimulationSpace::kLocal);
	}
	// 突進開始時の足元の土煙
	rushStartDustEffect_ = effectsManager_->GetEffect("PlayerRushStartDustEffect");

	// 突進中の空気を切る線
	rushWindEffect_ =objectManager_->AddObject<ParticleBehavior>("PlayerRushWindParticle", 64, textureManager, planeXYmodel);
	rushWindEffect_->SetIsLoop(false);
}

void PlayerEffectManager::Update() {

	// 一定時間が過ぎたら、着地と爆発の粒子の発生を止める
	if (timer_ <= 1.0f) {
		timer_ += FpsCounter::GetDeltaTime() / 0.3f;
		if (timer_ >= 1.0f) {
			landingEffect_->SetIsLoop(false);
			if (blastEffect_->IsLoop()) {
				blastEffect_->SetIsLoop(false);
			}
		}
	}

	if (afterTimer_ <= 1.0f) {
		afterTimer_ += FpsCounter::GetDeltaTime() / 0.8f;
		if (afterTimer_ >= 1.0f) {
			if (afterEffect_->IsLoop()) {
				afterEffect_->SetIsLoop(false);
			}
		}
	}

	// ヒットエフェクトの更新
	for (auto& effect : playerHitAttackEffects_) {
		effect->Update();
	}

	// 落下エフェクトの更新
	downAttackEffect_->Update();

	// 突進エフェクトの更新
	if (rushAttackEffect_) {
		rushAttackEffect_->Update();
	}

	// ダメージを受けた時のエフェクトの更新
	if (hitEffect_) {
		hitEffect_->Update();
	}

	// 壁に衝突した時のエフェクトの更新
	for (auto& effect : wallHitEffects_) {
		effect->Update();
	}

	// 突進開始時のエフェクトの更新
	if (rushStartEffect_) {
		rushStartEffect_->Update();
	}
	if (rushStartDustEffect_) {
		rushStartDustEffect_->Update();
	}
}

void PlayerEffectManager::Draw() {
	// ヒットエフェクトの描画
	for (auto& effect : playerHitAttackEffects_) {
		effect->Draw();
	}

	// 落下エフェクトの描画
	downAttackEffect_->Draw();

	// 突進エフェクトの描画
	if (rushAttackEffect_) {
		rushAttackEffect_->Draw();
	}

	// ダメージを受けた時のエフェクトの描画
	if (hitEffect_) {
		hitEffect_->Draw();
	}

	// 壁に衝突した時のエフェクトの描画
	for (auto& effect : wallHitEffects_) {
		effect->Draw();
	}

	// 突進開始時のエフェクトの描画
	if (rushStartEffect_) {
		rushStartEffect_->Draw();
	}
	if (rushStartDustEffect_) {
		rushStartDustEffect_->Draw();
	}
}

void PlayerEffectManager::StartShockWave(Vector3 pos) {

	// 描画
	objectManager_->AddObject<ShockWave>(shockModel_, planeXYmodel_, blastGH_, shockGH_, dissolveNoiseGH_, pos);

	objectManager_->AddObject<ShockFloor>(planeXZmodel_, crackGH_, dissolveCrackGH_, pos);

	blastEffect_->SetEmitterPos(pos);
	blastEffect_->SetAttractionTarget(pos);
	blastEffect_->SetIsLoop(true);
	timer_ = 0.0f;

	afterEffect_->SetEmitterPos(pos);
	afterEffect_->SetAttractionTarget(pos);
	afterEffect_->SetIsLoop(true);
	afterTimer_ = 0.0f;
}


void PlayerEffectManager::StartHitEffect(Vector3 pos, AttackLevel level) {
	playerHitAttackEffect_->Start(pos, level);

	// 連続でヒットしても途切れないよう、再生していないエフェクトを探して使う
	if (playerHitAttackEffects_.empty()) { return; }
	for (auto& effect : playerHitAttackEffects_) {
		if (!effect->IsPlaying()) {
			effect->Play(pos);
			break;
		}
	}
}

void PlayerEffectManager::StartLandingEffect(Vector3 pos) {
	timer_ = 0.0f;
	landingEffect_->SetEmitterPos(pos);
	landingEffect_->SetIsLoop(true);
}

void PlayerEffectManager::StartDownAttackEffect(Vector3 pos, bool isActive) {

	// 再生中は位置だけを更新して、プレイヤーに追従させる
	if (isActive) {
		if (!downAttackEffect_->IsPlaying()) {
			downAttackEffect_->Play(pos);
		} else {
			downAttackEffect_->SetPosition(pos);
		}
	} else {
		downAttackEffect_->Stop();
	}
}

void PlayerEffectManager::StartChargeEffect(Vector3 pos, Vector4 color, bool isActive) {
	// 停止時は親を動かさず、残っているパーティクルはその場で消えるまで表示する
	if (isActive) {
		chargeParentMatrix_ = Matrix4x4::MakeTranslateMatrix(pos);
		chargeEffect_->SetColor(color);
	}
	chargeEffect_->SetIsLoop(isActive);
}

void PlayerEffectManager::StartMoveEffect(Vector3 pos, Vector3 dir, bool isActive) {
	// 停止時は発生だけ止め、出ているパーティクルは消えるまで表示する
	if (isActive) {
		moveEffect_->SetEmitterPos(pos);
		// パーティクルの移動方向を設定
		moveEffect_->SetDirection(dir);
	}
	if (moveEffect_->IsLoop() != isActive) {
		moveEffect_->SetIsLoop(isActive);
	}
}

void PlayerEffectManager::StartRushEffect(const Matrix4x4& parentMatrix, bool isActive) {
	if (!rushAttackEffect_) { return; }

	// 突進中はプレイヤーの行列に追従させる
	if (isActive) {
		rushParentMatrix_ = parentMatrix;

		// 空気を切る線はプレイヤーの少し前に出し、後ろ向きに流す
		Vector3 pos = { parentMatrix.m[3][0], parentMatrix.m[3][1], parentMatrix.m[3][2] };
		Vector3 forward = { parentMatrix.m[2][0], 0.0f, parentMatrix.m[2][2] };
		if (forward.LengthSquared() > 0.0001f) {
			forward = Vector3::Normalize(forward);
			rushWindEffect_->SetEmitterPos(pos + forward * rushWindForwardOffset_);
			rushWindEffect_->SetDirection(forward * -1.0f);
		}
	}
	// 突進中だけ発生させ、出ている線は消えるまで表示する
	if (rushWindEffect_->IsLoop() != isActive) {
		rushWindEffect_->SetIsLoop(isActive);
	}

	// 突進を始めた時だけ最初から再生する
	if (isActive && !isRushEffectActive_) {
		rushAttackEffect_->Play({ 0.0f,0.0f,0.0f });

		// 突進直後の空気の渦とリングを、突進を始めた位置と向きに出す
		Vector3 pos = { parentMatrix.m[3][0], parentMatrix.m[3][1], parentMatrix.m[3][2] };
		if (rushStartEffect_) {
			// 拡縮アニメーションの影響を受けないように、位置と向きだけの行列にする
			float yaw = std::atan2f(parentMatrix.m[2][0], parentMatrix.m[2][2]);
			rushStartMatrix_ = Matrix4x4::MakeAffineMatrix(Vector3(1.0f, 1.0f, 1.0f), Vector3(0.0f, yaw, 0.0f), pos);
			rushStartEffect_->Play({ 0.0f,0.0f,0.0f });
		}
		// 足元に土煙を出す
		if (rushStartDustEffect_) {
			rushStartDustEffect_->Play({ pos.x, rushStartDustHeight_, pos.z });
		}
	}

	// 突進が終わったら発生を止め、出ているパーティクルは消えるまで表示する
	if (!isActive && isRushEffectActive_) {
		rushAttackEffect_->Stop();
	}

	isRushEffectActive_ = isActive;
}

void PlayerEffectManager::ClearAllEffects() {
	// ヒットエフェクト
	for (auto& effect : playerHitAttackEffects_) {
		effect->StopImmediate();
	}
	playerHitAttackEffect_->SetActive(false);

	// 落下エフェクト
	downAttackEffect_->StopImmediate();

	// 突進エフェクト
	if (rushAttackEffect_) {
		rushAttackEffect_->StopImmediate();
	}
	isRushEffectActive_ = false;

	// ダメージを受けた時のエフェクト
	if (hitEffect_) {
		hitEffect_->StopImmediate();
	}

	// 壁に衝突した時のエフェクト
	for (auto& effect : wallHitEffects_) {
		effect->StopImmediate();
	}

	// 突進開始時のエフェクト
	if (rushStartEffect_) {
		rushStartEffect_->StopImmediate();
	}
	if (rushStartDustEffect_) {
		rushStartDustEffect_->StopImmediate();
	}

	// パーティクルの発生を止めて、出ているものを消す
	for (ParticleBehavior* particle : { blastEffect_, afterEffect_, landingEffect_, moveEffect_, chargeEffect_, rushWindEffect_ }) {
		particle->SetIsLoop(false);
		particle->Clear();
	}

	// 時間経過で発生を止める処理も終わらせる
	timer_ = 1.0f;
	afterTimer_ = 1.0f;
}

void PlayerEffectManager::StartWallHitEffect(Vector3 pos) {
	if (wallHitEffects_.empty()) { return; }

	// 再生していないものを使う。全て再生中なら最初のものを再生し直す
	for (auto& effect : wallHitEffects_) {
		if (!effect->IsPlaying()) {
			effect->Play(pos);
			return;
		}
	}
	wallHitEffects_.front()->Play(pos);
}

void PlayerEffectManager::StartDamageEffect(Vector3 pos) {
	if (!hitEffect_) { return; }
	// 再生中でも最初から再生し直す
	hitEffect_->Play(pos);
}
