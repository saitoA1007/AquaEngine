#pragma once
#include <unordered_map>
#include "Application/Utils/StateMachine.h"
#include "Application/Enemy/BossStateCommon.h"
#include "Application/Enemy/BattleAction/BossBattleActionBase.h"

// 前方宣言
namespace GameEngine {
	class GameObjectManager;
}

/// <summary>
/// ボスの戦闘状態。重み付きの抽選で次の行動を選んで実行する
/// </summary>
class BossStateBattle : public IState<> {
public:
	// 行動に重みを付ける
	struct BehaviorWeight {
		std::string name; // パラメータの登録名
		BossBattleState behavior;
		uint32_t weight;
	};

public:
	/// <summary>
	/// 戦闘中に使うデータを受け取り、各行動と行動の選択確率を登録する
	/// </summary>
	/// <param name="commonData">共有するデータ</param>
	/// <param name="playerPos">プレイヤーの位置</param>
	/// <param name="rangedAttackManager">遠距離攻撃の管理機能</param>
	BossStateBattle(BossStateCommonData& commonData, Vector3* playerPos, BossRangedAttackManager* rangedAttackManager);

	~BossStateBattle() = default;

	/// <summary>
	/// 入りの処理
	/// </summary>
	void Enter() override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update() override;

	/// <summary>
	/// 終わりの処理
	/// </summary>
	void Exit() override;

	// 現在の状態を取得
	BossBattleState GetBattleState() const { return actions_.GetCurrentKey(); }

private:
	BossStateCommonData& stateCommonData_;

	// 戦いの状態テーブル
	StateMachine<BossBattleState, BossBattleActionBase> actions_;

	BossBattleStateCommonData battleStateCommonData_;

	// 遷移するために使用するリスト
	std::vector<BehaviorWeight> lotteryList_;

	// 移動音
	uint32_t moveSH_ = 0;
	// 行動固有の音
	std::vector<uint32_t> actionSHs_;

private:

	// 行動固有の音が鳴っていない時だけ移動音を鳴らす
	void UpdateMoveSound();

	/// <summary>
	/// 次の攻撃行動を取得する
	/// </summary>
	/// <returns></returns>
	BossBattleState SelectWeightedBattleState();
};