#include "pch.h"
#include <algorithm>
#include "Player.h"
#include "LogManager.h"
#include "MyMath.h"
#include "FpsCounter.h"
#include "Model.h"
#include "Application/CollisionConfig.h"
#include "Application/Enemy/RangedAttack/IceFall.h"
#include "Application/Enemy/RangedAttack/HealingHeart.h"
#include "AudioManager.h"
#include "Application/Enemy/BossEnemy.h"
#include "Application/Stage/Wall.h"
#include "Application/Stage/Floor.h"
#include "Application/Utils/TimeController.h"
using namespace GameEngine;

Player::Player(GameEngine::InputCommand* inputCommand, GameEngine::Model* model, GameEngine::AnimationManager* animationManager, PlayerEffectManager* effectManager) {
	inputCommand_ = inputCommand;
	model_ = model;

	// ワールド行列を初期化
	worldTransform_.Initialize({ {1.0f,1.0f,1.0f},{0.0f,2.0f,0.0f},kStartPosition });

	// アクションを登録
	actions_ = {
		&moveAction_,             // 移動
		&attackRushAction_,       // 突進
		&playerAttackDownAction_, // 落下攻撃
		&bounceAction_,           // 跳ね返り
		&playerPhysics_,          // 重力
		&playerStatus_,           // 状態
	};

	// アニメーション管理
	animator_ = std::make_unique<PlayerAnimator>(model, animationManager);
	commonData_.animator = animator_.get();

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("Player");
	// 値を登録
	for (PlayerActionBase* action : actions_) {
		action->RegisterParameter(debugParame_.get());
	}
	{
		std::string subGroup = "CameraShake";
		int index = 0;
		debugParame_->Register("AttackShakeIntensity", attackShakeIntensity_, index++, subGroup);
		debugParame_->Register("AttackShakeDuration", attackShakeDuration_, index++, subGroup);
		debugParame_->Register("DamageShakeIntensity", damageShakeIntensity_, index++, subGroup);
		debugParame_->Register("DamageShakeDuration", damageShakeDuration_, index++, subGroup);
		debugParame_->Register("LandShakeIntensity", landShakeIntensity_, index++, subGroup);
		debugParame_->Register("LandShakeDuration", landShakeDuration_, index++, subGroup);
	}
	{
		std::string subGroup = "Vibration";
		int index = 0;
		debugParame_->Register("AttackVibrationIntensity", attackVibrationIntensity_, index++, subGroup);
		debugParame_->Register("AttackVibrationDuration", attackVibrationDuration_, index++, subGroup);
	}
	{
		std::string subGroup = "HitStop";
		int index = 0;
		debugParame_->Register("HitStopDuration", hitStopDuration_, index++, subGroup);
	}
	{
		std::string subGroup = "Effect";
		int index = 0;
		debugParame_->Register("MoveEffectMinSpeed", moveEffectMinSpeed_, index++, subGroup);
	}
	{
		std::string subGroup = "Invincible";
		int index = 0;
		debugParame_->Register("AfterMovieInvincibleTime", afterMovieInvincibleTime_, index++, subGroup);
	}
	// 拡縮アニメーションの値を登録
	animator_->RegisterParameter(debugParame_.get());
	debugParame_->Apply();

	// 当たり判定の設定
	collider_.SetRadius(1.0f);
	collider_.SetWorldPosition(worldTransform_.transform_.translate);
	// 陣営、当たる相手、種類、持ち主を設定
	SetupCollider(collider_, kCollisionAttributePlayer, ~kCollisionAttributePlayer, CollisionTypeID::kPlayer, this);
	// コールバック登録
	collider_.SetOnCollisionStayCallback([this](const CollisionResult& result) {
		this->OnCollisionStay(result);
		});

	// 演出管理
	commonData_.effectManager = effectManager;
	effectManager_ = effectManager;

	// 各アクションを初期化
	for (PlayerActionBase* action : actions_) {
		action->Initialize(&commonData_, inputCommand);
	}

	// 音を取得
	AudioManager& audio = AudioManager::GetInstance();
	recoverSH_ = audio.GetHandleByName("Recover.mp3");
	landingSH_ = audio.GetHandleByName("landing.mp3");
	playerDamagedSH_ = audio.GetHandleByName("PlayerDamaged.mp3");
	airMotionSH_ = audio.GetHandleByName("airMotion.mp3");
}

Player::~Player() {
	// 振動したまま終了しないように止める
	StopVibration();
}

void Player::Initialize() {
	// ステータスを初期化
	commonData_ = PlayerCommonData{};
	commonData_.animator = animator_.get();
	commonData_.effectManager = effectManager_;
	commonData_.currentYaw = std::atan2f(commonData_.currentDir.x, commonData_.currentDir.z);

	// 位置を初期化
	worldTransform_.transform_.translate = kStartPosition;
	collider_.SetWorldPosition(worldTransform_.transform_.translate);

	isDraw_ = true;

	// 拡縮をリセット
	worldTransform_.transform_.scale = { 1.0f,1.0f,1.0f };

	// 無敵時間をリセット
	invincibleTimer_ = 0.0f;

	// 戦闘開始まではダメージ判定を無効
	isDamageEnabled_ = false;

	// 各アクションの状態をリセット
	for (PlayerActionBase* action : actions_) {
		action->Reset();
	}

	// 初期化
	animator_->Initialize();

	// 振動を止める
	StopVibration();

	// 歩きエフェクトを止める
	effectManager_->StartMoveEffect(worldTransform_.transform_.translate, Vector3(0.0f, 0.0f, 0.0f), false);

	// 突進エフェクトを止める
	effectManager_->StartRushEffect(worldTransform_.GetWorldMatrix(), false);
}

void Player::Update() {
	// 値の適応
	debugParame_->ApplyIfDirty();

	// 無敵時間の更新
	if (invincibleTimer_ > 0.0f) {
		invincibleTimer_ -= FpsCounter::GetGameDeltaTime();
	}

	// カメベクトルを更新
	moveAction_.UpdateCameraBasis(camera_->GetWorldMatrix());

	// 入力処理
	for (PlayerActionBase* action : actions_) {
		action->ProcessInput();
	}

	// 更新処理
	for (PlayerActionBase* action : actions_) {
		action->Update();
	}

	// 範囲制限
	ApplyClamp();

	// 移動を適応
	worldTransform_.transform_.translate += commonData_.velocity * FpsCounter::GetGameDeltaTime();

	// 角度を更新
	UpdateRotation();

	// アニメーションの更新
	animator_->Update();

	// 拡縮アニメーションを反映
	worldTransform_.transform_.scale = animator_->GetScale();

	// 行列の更新
	worldTransform_.UpdateTransformMatrix();
	// 当たり判定の更新
	collider_.SetWorldPosition(worldTransform_.GetWorldPosition());

	// 更新
	commonData_.transform = worldTransform_.transform_;

	// 歩きエフェクトの更新
	UpdateMoveEffect();

	// 突進エフェクトの更新
	effectManager_->StartRushEffect(worldTransform_.GetWorldMatrix(), commonData_.state == PlayerState::kAttackRush);

	// 振動の更新
	UpdateVibration();
}

void Player::Draw() {
	if (!isDraw_) { return; }

	// Hpが0になったら表示しない
	if (playerStatus_.GetCurrentHp() <= 0) { return; }

	// クールタイム中は点滅させる
	if (playerStatus_.IsBlinkHidden()) { return; }

	// モデル描画
	GetRenderQueue()->SubmitRaytracingModel(model_, worldTransform_, nullptr, animator_->GetAnimator());
}

void Player::UpdateRotation() {
	// 現在向いている角度を更新
	commonData_.currentDir = Vector3(commonData_.velocity.x, 0.0f, commonData_.velocity.z);
	commonData_.currentDir.Normalize();

	// 方向を取得
	Vector3 targetDir = { 0.0f, 0.0f, 0.0f };
	if (commonData_.targetDir.x != 0.0f || commonData_.targetDir.z != 0.0f) {
		targetDir = commonData_.targetDir;
	} else {
		targetDir = commonData_.currentDir;
	}

	// 回転の更新
	if (targetDir.x != 0.0f || targetDir.z != 0.0f) {
		targetDir.y = 0.0f;
		targetDir.Normalize();

		// 目標ヨー角を計算
		float targetYaw = std::atan2f(targetDir.x, targetDir.z);

		// 最短経路で角度補間をして現在の角度を求める
		constexpr float kRotationLerpSpeed = 10.0f;
		float maxStep = kRotationLerpSpeed * FpsCounter::GetGameDeltaTime();
		commonData_.currentYaw = Math::LerpShortAngle(commonData_.currentYaw, targetYaw, maxStep);

		// ヨー角をワールドトランスフォームに反映
		worldTransform_.transform_.rotate.y = commonData_.currentYaw;
		// 現在の角度を更新
		commonData_.currentDir = Math::YawToDirection(commonData_.currentYaw);
	}
}

void Player::UpdateMoveEffect() {
	// 地上で一定以上の速さで移動している時だけ出す
	Vector3 horizontalVelocity = { commonData_.velocity.x, 0.0f, commonData_.velocity.z };
	bool isWalking = (commonData_.state == PlayerState::kNone) &&
		(horizontalVelocity.Length() >= moveEffectMinSpeed_);

	// 移動方向と逆向きにパーティクルを飛ばす
	Vector3 effectDir = { 0.0f, 0.0f, 0.0f };
	if (isWalking) {
		effectDir = horizontalVelocity * -1.0f;
		// 少し上に向ける
		effectDir.y = 0.3f;
		effectDir.Normalize();
	}

	effectManager_->StartMoveEffect(worldTransform_.transform_.translate, effectDir, isWalking);
}

void Player::ApplyClamp() {
	// 落下攻撃中は専用の最大速度、それ以外は通常の最大落下速度で制限する
	if (commonData_.state == PlayerState::kAttackDown) {
		commonData_.velocity.y = std::max(commonData_.velocity.y, -playerAttackDownAction_.GetAttackDownMaxSpeed());
	} else {
		commonData_.velocity.y = std::max(commonData_.velocity.y, -playerPhysics_.GetMaxFallSpeed());
	}
}

void Player::OnCollisionStay(const GameEngine::CollisionResult& result) {

	bool isWall = (result.userData.typeID == static_cast<uint32_t>(CollisionTypeID::kWall));
	bool isBoss = (result.userData.typeID == static_cast<uint32_t>(CollisionTypeID::kBoss));
	bool isFloor = (result.userData.typeID == static_cast<uint32_t>(CollisionTypeID::kGround));
	bool isIceFall = (result.userData.typeID == static_cast<uint32_t>(CollisionTypeID::kIceFall));
	bool isWind = (result.userData.typeID == static_cast<uint32_t>(CollisionTypeID::kWind));
	bool isHeart = (result.userData.typeID == static_cast<uint32_t>(CollisionTypeID::kHeart));

	// 突進中に壁、氷柱、ボスに衝突したら横長に拡縮する
	if ((isWall || isIceFall || isBoss) && commonData_.state == PlayerState::kAttackRush) {
		// 接触し続けている間に毎フレーム再開しないようにする
		if (animator_->GetScaleAnimationType() != PlayerScaleAnimationType::kSquash) {
			animator_->StartScaleAnimation(PlayerScaleAnimationType::kSquash, attackRushAction_.GetRushChargeLevel());
		}
	}

	// 回復用のハートに触れたら回復する
	if (isHeart) {
		HealingHeart* heart = result.userData.As<HealingHeart>();
		// Hpが減っている時だけ取る
		if (heart != nullptr && playerStatus_.GetCurrentHp() < playerStatus_.GetMaxHp()) {
			if (heart->Collect()) {
				playerStatus_.Heal(1);
				// 回復の音
				AudioManager::GetInstance().Play(recoverSH_, 1.0f, false, "SE");
			}
		}
	}

	// 床の衝突
	if (isFloor) {
		worldTransform_.transform_.translate.y += std::fabs(result.contactNormal.y) * result.penetrationDepth;
		// 地面にめり込んだ時元に戻す
		if (worldTransform_.transform_.translate.y < 0.0f) {
			worldTransform_.transform_.translate.y = 0.0f;
		}
	
		// 上昇中に床へ触れた場合は着地とみなさない
		if (commonData_.velocity.y <= 0.0f) {

			// 速度を0にする
			commonData_.velocity.y = 0.0f;

			// 空中浮遊状態なら歩き状態へ
			if (commonData_.animator->GetCurrentType() == PlayerAnimationType::kAirMove) {
				commonData_.animator->StartAnimation(PlayerAnimationType::kWalk, "歩き");
			}

			if (commonData_.state == PlayerState::kAttackDown) {
				// 地面破壊スタート
				commonData_.effectManager->StartShockWave(Vector3(worldTransform_.transform_.translate.x, 1.0f, worldTransform_.transform_.translate.z));

				// 着地した位置の床の上層部を壊す
				//if (Floor* floor = result.userData.As<Floor>()) {
				//	floor->Break(Vector3(worldTransform_.transform_.translate.x, floor->GetWorldTransform().transform_.translate.y, worldTransform_.transform_.translate.z));
				//}

				// 攻撃の強さに応じて横長に潰れる
				animator_->StartScaleAnimation(PlayerScaleAnimationType::kLandSquash, playerAttackDownAction_.GetPowerLevel());

				// 攻撃の強さに応じてカメラを揺らす
				if (camera_) {
					camera_->StartShake(landShakeIntensity_ * static_cast<float>(playerAttackDownAction_.GetPowerLevel()), landShakeDuration_);
				}

				// 着地エフェクトを開始
				effectManager_->StartLandingEffect(Vector3(worldTransform_.transform_.translate.x, 0.0f, worldTransform_.transform_.translate.z));

				// 空中の移動音を止めて、着地する音を鳴らす
				AudioManager::GetInstance().Stop(airMotionSH_);
				AudioManager::GetInstance().Play(landingSH_, 1.0f, false, "SE");

				// 槍が地面に刺さった状態にする
				playerAttackDownAction_.StartLandStuck();
				Log("Player End attackDown");
			}

			// 地面に接触状態
			if (commonData_.state == PlayerState::kJump) {
				commonData_.state = PlayerState::kNone;
				commonData_.animator->StartAnimation(PlayerAnimationType::kWalk, "歩き");
				// 空中の移動音を止めて、着地する音を鳴らす
				AudioManager::GetInstance().Stop(airMotionSH_);
				AudioManager::GetInstance().Play(landingSH_, 1.0f, false, "SE");
			}
		}	
	}

	// 壁の衝突処理
	if (isWall) {
		// 壊れている壁では上昇せず、見えない壁として押し戻しだけ行う
		Wall* wall = result.userData.As<Wall>();
		bool canBounceUp = ((wall == nullptr) || !wall->IsBroken());

		// 突進で壁に当たって跳ね返る瞬間に衝撃波を出す(跳ね返ると状態が変わるので先に判定する)
		if (commonData_.state == PlayerState::kAttackRush && canBounceUp) {
			effectManager_->StartWallHitEffect(result.contactPosition);
		}

		// 押し戻しと反射をおこなう。壁が残っている時だけ上へ跳ね返る
		bounceAction_.WallBounce(worldTransform_.transform_.translate, result.contactNormal, result.penetrationDepth,
			attackRushAction_.GetRushMaxSpeed(), canBounceUp);
	}

	// 氷柱との衝突
	if (isIceFall) {
		IceFall* iceFall = result.userData.As<IceFall>();
		if (iceFall == nullptr) { return; }

		// 氷柱を破壊する(使い回すため削除はしない)
		if (commonData_.state == PlayerState::kAttackRush) {
			iceFall->Break(result.contactPosition, commonData_.velocity);
		}

		bounceAction_.WallBounce(worldTransform_.transform_.translate, result.contactNormal * -1.0f, result.penetrationDepth, attackRushAction_.GetRushMaxSpeed());
	}

	// 風による攻撃
	if (isWind) {
		if (commonData_.state != PlayerState::kAttackDown) {
			// ダメージを受ける
			TakeDamage(1);
		}	
	}

	// ボスの衝突判定
	if (isBoss) {

		BossEnemy* boss = result.userData.As<BossEnemy>();
		if (boss == nullptr) { return; }

		// 登場演出中のボスにはダメージ判定をおこなわず、跳ね返りだけにする
		if (boss->GetBossState() == BossState::kIn) {
			// 跳ね返る
			bounceAction_.WallBounce(worldTransform_.transform_.translate, result.contactNormal * -1.0f, result.penetrationDepth, attackRushAction_.GetRushMaxSpeed());
		} else {

			// 落下攻撃中はボスに触れてもダメージを受けない
			if (commonData_.state != PlayerState::kAttackDown) {
				// ダメージを受ける
				TakeDamage(1);
			}
		}
	}
}

void Player::TakeDamage(int32_t damage) {
	// ダメージ判定が無効な間はダメージを受けない
	if (!isDamageEnabled_) { return; }

	// 壁に衝突して上昇している間はダメージを受けない
	if (bounceAction_.IsBounceRising()) { return; }

	// ムービー直後などの無敵時間中はダメージを受けない
	if (invincibleTimer_ > 0.0f) { return; }

	// 無敵時間中は何もしない
	if (!playerStatus_.TakeDamage(damage)) { return; }

	// ダメージを受ける音
	AudioManager::GetInstance().Play(playerDamagedSH_, 1.0f, false, "SE");

	// ダメージを受けた位置にエフェクトを出す
	effectManager_->StartDamageEffect(worldTransform_.GetWorldPosition());

	// カメラを揺らす
	if (camera_) {
		camera_->StartShake(damageShakeIntensity_, damageShakeDuration_);
	}
}

void Player::ClearAllEffects() {
	// エフェクトを全て消す
	effectManager_->ClearAllEffects();
	// 振動も止める
	StopVibration();
}

void Player::StartHitEffect(Vector3 pos) {
	AttackLevel powerLevel = playerAttackDownAction_.GetPowerLevel();
	effectManager_->StartHitEffect(pos, powerLevel);

	// 攻撃の強さに応じてカメラを揺らす
	if (camera_) {
		camera_->StartShake(attackShakeIntensity_ * static_cast<float>(powerLevel), attackShakeDuration_);
	}

	// 攻撃の強さに応じてコントローラーを振動させる
	StartVibration(attackVibrationIntensity_ * static_cast<float>(powerLevel), attackVibrationDuration_);

	// 攻撃の強さに応じてヒットストップする
	if (timeController_) {
		timeController_->StartStopTime(hitStopDuration_ * static_cast<float>(powerLevel));
	}
}

void Player::StartVibration(float intensity, float duration) {
	intensity = std::clamp(intensity, 0.0f, 1.0f);

	// 振動中であれば強い方を優先する
	if (vibrationTimer_ > 0.0f && intensity < vibrationIntensity_) { return; }

	vibrationIntensity_ = intensity;
	vibrationTimer_ = duration;
	inputCommand_->PlayPadVibration(intensity, intensity);
}

void Player::UpdateVibration() {
	if (vibrationTimer_ <= 0.0f) { return; }

	vibrationTimer_ -= FpsCounter::GetDeltaTime();
	if (vibrationTimer_ <= 0.0f) {
		StopVibration();
	}
}

void Player::StopVibration() {
	vibrationTimer_ = 0.0f;
	vibrationIntensity_ = 0.0f;
	if (inputCommand_) {
		inputCommand_->PlayPadVibration(0.0f, 0.0f);
	}
}
