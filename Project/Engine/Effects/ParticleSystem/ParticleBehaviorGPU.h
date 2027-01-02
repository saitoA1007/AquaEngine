#pragma once
#include "Objects/GameObject.h"
#include "Graphics/Buffers/StructuredBuffer.h"
#include "Graphics/Buffers/ConstantBuffer.h"
#include "Effects/ParticleSystem/ParticleData.h"

namespace GameEngine {

	// 前方宣言
	class PSOManager;

	// エミッター
	struct EmitterSphere {
		Vector3 translate; // 位置
		float radius;	   // 射出半径
		uint32_t count;	   // 射出数
		float frequency;   // 射出間隔
		float frequencyTime; // 射出間隔調整時間
		uint32_t emit; // 射出許可
	};

	// 時間
	struct PerFrame {
		float time;
		float deltaTime;
	};

	/// <summary>
	/// 未使用パーティクルの番号リストで、次に取り出す位置
	/// </summary>
	struct FreeListIndex {
		int32_t count;
	};

	/// <summary>
	/// 未使用パーティクルの番号
	/// </summary>
	struct FreeList {
		uint32_t index;
	};

	/// <summary>
	/// コンピュートシェーダーで更新するGPUパーティクル
	/// </summary>
	class ParticleBehaviorGPU : public GameObject {
	public:
		/// <summary>
		/// コンピュートシェーダーで使うバッファを作成する。maxNumはシェーダーの最大数と合わせる
		/// </summary>
		/// <param name="name">パーティクルの名前</param>
		/// <param name="maxNum">パーティクルの最大数</param>
		/// <param name="model">使用するモデル</param>
		ParticleBehaviorGPU(const std::string& name, uint32_t maxNum, Model* model);

		~ParticleBehaviorGPU() = default;

		/// <summary>
		/// 静的初期化
		/// </summary>
		/// <param name="commandList"></param>
		/// <param name="psoManager"></param>
		static void StaticInitialize(ID3D12GraphicsCommandList4* commandList, PSOManager* psoManager);

		// 初期化処理
		void Initialize() override;

		// 更新処理
		void Update() override;

		// 描画処理
		void Draw() override;

	public:

		Vector3 emitPos_ = { 0.0f,0.0f,0.0f };

	private:
		static ID3D12GraphicsCommandList4* sCommandList;
		static ID3D12RootSignature* sEmitRootSignature;
		static ID3D12PipelineState* sEmitPipelineState;

		static ID3D12RootSignature* sUpdateRootSignature;
		static ID3D12PipelineState* sUpdatePipelineState;

		// パーティクルの名前
		std::string name_;

		Model* model_ = nullptr;

		uint32_t maxNum_ = 0;

		// パーティクルデータ
		StructuredBuffer<ParticleCS> particleBuffer_;

		StructuredBuffer<FreeListIndex> freeListIndexBuffer_;

		StructuredBuffer<FreeList> freeListBuffer_;

		// エミッター
		ConstantBuffer<EmitterSphere> emitterSphere_;

		// 時間
		ConstantBuffer<PerFrame> perFrame_;

	private:

		/// <summary>
		/// パーティクルを発生させるコンピュートシェーダーを実行する
		/// </summary>
		void EmitParticleDispatch();

		/// <summary>
		/// パーティクルを更新するコンピュートシェーダーを実行する
		/// </summary>
		void UpdateParticleDispatch();

		/// <summary>
		/// バッファの状態を遷移させながら、発生と更新を順番に実行する
		/// </summary>
		void UpdateCompute();

	};
}

