#include "pch.h"
#include "BossStateBattle.h"
#include "RandomGenerator.h"
#include "LogManager.h"
#include "AudioManager.h"
#include "Application/Enemy/BattleAction/BossBattleAction.h"

using namespace GameEngine;

BossStateBattle::BossStateBattle(BossStateCommonData& commonData, Vector3* playerPos, BossRangedAttackManager* rangedAttackManager) :
	stateCommonData_(commonData) {

	// プレイヤーの位置を取得
	battleStateCommonData_.playerPos = playerPos;
	// アニメーション管理機能を取得
	battleStateCommonData_.animator = commonData.animator;
	battleStateCommonData_.rangedAttackManager = rangedAttackManager;
	battleStateCommonData_.transform = commonData.worldTransform->transform_;

	// 各行動を登録する
	actions_.Register(BossBattleState::kRushAttack, std::make_unique<BossRushAttackAction>(battleStateCommonData_));
	actions_.Register(BossBattleState::kWait, std::make_unique<BossWaitAction>(battleStateCommonData_));
	actions_.Register(BossBattleState::kRotateMove, std::make_unique<RotateMoveAction>(battleStateCommonData_));
	actions_.Register(BossBattleState::kCrossMove, std::make_unique<BossCrossMoveAction>(battleStateCommonData_));
	actions_.Register(BossBattleState::kIceFallAttack, std::make_unique<IceFallAttackAction>(battleStateCommonData_));
	actions_.Register(BossBattleState::kWindAttack, std::make_unique<WindAttackAction>(battleStateCommonData_));
	actions_.Register(BossBattleState::kResetMove, std::make_unique<ResetAction>(battleStateCommonData_));

	// 最初の行動は Enter で開始する

	// 行動に重み付け
	lotteryList_ = {
		{ BossBattleState::kRushAttack,10 },    // 突進攻撃
		{ BossBattleState::kWait,10 },          // 待機
		{ BossBattleState::kRotateMove,10 },    // ステージに沿った移動
		{ BossBattleState::kCrossMove,10 },     // 横断移動
		{ BossBattleState::kIceFallAttack,10 }, // 氷柱攻撃
		{ BossBattleState::kWindAttack,10 },    // 風攻撃
	};

	std::string subGroup = "StatusWeight";
	int index = 0;
	stateCommonData_.debugParame->Register("RushAttack", lotteryList_[0].weight, index++, subGroup);
	stateCommonData_.debugParame->Register("Wait", lotteryList_[1].weight, index++, subGroup);
	stateCommonData_.debugParame->Register("RotateMove", lotteryList_[2].weight, index++, subGroup);
	stateCommonData_.debugParame->Register("CrossMove", lotteryList_[3].weight, index++, subGroup);
	stateCommonData_.debugParame->Register("IceFallAttack", lotteryList_[4].weight, index++, subGroup);
	stateCommonData_.debugParame->Register("WindAttack", lotteryList_[5].weight, index++, subGroup);

	// 各行動で共通の値を登録
	stateCommonData_.debugParame->Register("BaseHeight", battleStateCommonData_.baseHeight, 0, "BattleCommon");

	// 値を登録
	actions_.ForEach([this](BossBattleActionBase& action) {
		action.RegisterParameter(stateCommonData_.debugParame);
	});

	// 音
	auto& audio = AudioManager::GetInstance();
	moveSH_ = audio.GetHandleByName("BossMove.mp3");
	// 突進・氷柱攻撃・風攻撃の固有の音
	actionSHs_ = {
		audio.GetHandleByName("Rush.mp3"),
		audio.GetHandleByName("Scream.mp3"),
		audio.GetHandleByName("IceBreath.mp3"),
	};
}

void BossStateBattle::Enter() {
	// ステージの半径を受け取る
	assert(stateCommonData_.stageRadius > 0.0f);
	battleStateCommonData_.stageRadius = stateCommonData_.stageRadius;

	actions_.ChangeState(BossBattleState::kResetMove);

	// 戦闘中は移動音を鳴らす
	UpdateMoveSound();
}

void BossStateBattle::UpdateMoveSound() {
	auto& audio = AudioManager::GetInstance();

	// 行動固有の音が鳴っているか
	bool isActionSoundPlaying = false;
	for (uint32_t handle : actionSHs_) {
		if (audio.IsPlay(handle)) {
			isActionSoundPlaying = true;
			break;
		}
	}

	if (isActionSoundPlaying) {
		// 固有の音が鳴っている間は移動音を止める
		if (audio.IsPlay(moveSH_)) {
			audio.Stop(moveSH_);
		}
	} else {
		// それ以外は移動音をループで鳴らす
		if (!audio.IsPlay(moveSH_)) {
			audio.Play(moveSH_, 1.0f, true, "SE");
		}
	}
}

void BossStateBattle::Update() {

	// hpが0になれば撃破状態に遷移
	if (stateCommonData_.health.IsDead()) {
		stateCommonData_.bossStateRequest = BossState::kOut;
	}

	// 切り替え処理
	if (actions_.GetCurrent()->IsFinished()) {
		// リクエストがあればその行動に、無ければ重み付けの抽選で次の行動に遷移する
		if (!actions_.ApplyRequest(battleStateCommonData_.requestState)) {
			actions_.ChangeState(SelectWeightedBattleState());
		}
		Log("BossEnemy change battleState");
	}

	// 指定した状態による更新処理
	actions_.Update();

	// 移動音の更新
	UpdateMoveSound();

	// 更新
	stateCommonData_.worldTransform->transform_ = battleStateCommonData_.transform;
}

void BossStateBattle::Exit() {
	// 実行中の行動の終了処理をおこなう
	actions_.Stop();

	// 戦闘が終わったら移動音を止める
	AudioManager::GetInstance().Stop(moveSH_);
}

BossBattleState BossStateBattle::SelectWeightedBattleState() {
	BossBattleState result = BossBattleState::kWait;

	// 全体の重みを計算する
	int32_t totalWeight = 0;
	for (const auto& item : lotteryList_) {
		totalWeight += item.weight;
	}

	if (totalWeight <= 0) { return result; }
	uint32_t randomValue = RandomGenerator::Get(int32_t(0), int32_t(totalWeight - 1));

	for (const auto& item : lotteryList_) {
		if (randomValue < item.weight) {
			result = item.behavior;
			break;
		}
		// 次の範囲へ進むために値を引く
		randomValue -= item.weight;
	}

	return result;
}