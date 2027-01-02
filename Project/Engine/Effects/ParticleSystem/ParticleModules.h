#pragma once
#include "Parameter/DebugParameter.h"
#include "Effects/ParticleSystem/ParticleData.h"

namespace GameEngine {

	/// <summary>
	/// パーティクルの発生に関する基本設定
	/// </summary>
	struct MainModule {
		bool isLoop = true; // ループするか
		bool isBillBoard = false; // ビルボードを使用するか判断する
		bool isActiveBlendAdd = true; // 加算モードを有効

		uint32_t spawnMaxCount = 1; // 出現する数
		float spawnCoolTime = 1.0f; // 発生する間隔
		float lifeTime = 1.0f; // 生存時間

		bool isEmitByDistance = false; // 距離間隔で発生の有効化フラグ
		float spawnDistance = 0.5f;    // 何m動くごとに発生するか

		Vector3 emitterPos = {0.0f,0.0f,0.0f}; // 発生位置
		Vector3 rotate = { 0.0f,0.0f,0.0f };
		Vector3 scale = { 1.0f,1.0f,1.0f };

		Vector4 color = { 1.0f,1.0f,1.0f,1.0f }; // 色
	};

	// パーティクルの拡張機能の基底クラス
	class ParticleModuleBase {
	public:
		virtual ~ParticleModuleBase() = default;

		/// <summary>
		/// パラメータを登録するグループ名を設定
		/// </summary>
		/// <param name="groupName">登録するグループ名</param>
		/// <param name="mainSubGroupName">親になるサブグループ名</param>
		void SetGroupName(const std::string& groupName, const std::string& mainSubGroupName) {
			groupName_ = groupName;
			mainSubGroupName_ = mainSubGroupName;
		}

		// 値を登録
		virtual void Register(DebugParameter* param) = 0;
		// 値を解除。無効かした時の動きをためしたいだけなのにパラメータ自体を消してしまったら出来ないので一旦保留
		virtual void Remove(DebugParameter* param) {
			std::string subGroup = groupName_ + "/" + mainSubGroupName_;
			param->RemoveGroup(subGroup);
		}

		/// <summary>
		/// パーティクルの生成時に呼ばれる処理。必要なモジュールだけオーバーライドする
		/// </summary>
		/// <param name="particleData">対象のパーティクル</param>
		virtual void Create([[maybe_unused]]ParticleData& particleData) { return; }

		/// <summary>
		/// パーティクルの更新時に呼ばれる処理。必要なモジュールだけオーバーライドする
		/// </summary>
		/// <param name="particleData">対象のパーティクル</param>
		/// <param name="time">前のフレームからの経過秒数</param>
		virtual void Update([[maybe_unused]]ParticleData& particleData, [[maybe_unused]]float time) { return; }
		
	protected:
		/// <summary>
		/// パラメータを登録するグループ名を取得
		/// </summary>
		const std::string& GetGroupName() const { return groupName_; }

		/// <summary>
		/// 親になるサブグループ名を取得
		/// </summary>
		const std::string& GetMainSubGroupName() const { return mainSubGroupName_; }

	private:
		std::string groupName_ = "null";
		std::string mainSubGroupName_ = "null";
	};
}