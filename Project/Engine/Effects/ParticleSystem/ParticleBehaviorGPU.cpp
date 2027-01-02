#include "pch.h"
#include "Effects/ParticleSystem/ParticleBehaviorGPU.h"
#include "Graphics/PSO/PSOManager.h"
#include "Common/FpsCounter.h"
// シェーダーと共有する値
#include "Resources/Shaders/SharedConstants.hlsli"
using namespace GameEngine;

ID3D12GraphicsCommandList4* ParticleBehaviorGPU::sCommandList = nullptr;
ID3D12RootSignature* ParticleBehaviorGPU::sEmitRootSignature = nullptr;
ID3D12PipelineState* ParticleBehaviorGPU::sEmitPipelineState = nullptr;

ID3D12RootSignature* ParticleBehaviorGPU::sUpdateRootSignature = nullptr;
ID3D12PipelineState* ParticleBehaviorGPU::sUpdatePipelineState = nullptr;

void ParticleBehaviorGPU::StaticInitialize(ID3D12GraphicsCommandList4* commandList, PSOManager* psoManager) {
	sCommandList = commandList;

	auto psoData = psoManager->GetDrawPsoData("EmitComputeParticle");
	sEmitPipelineState = psoData.graphicsPipelineState;
	sEmitRootSignature = psoData.rootSignature;

	auto updatePsoData = psoManager->GetDrawPsoData("UpdateComputeParticle");
	sUpdateRootSignature = updatePsoData.rootSignature;
	sUpdatePipelineState = updatePsoData.graphicsPipelineState;
}

ParticleBehaviorGPU::ParticleBehaviorGPU(const std::string& name, uint32_t maxNum, Model* model) {
	assert(maxNum == GPU_PARTICLE_MAX && "シェーダーの最大数と合わせること");

	name_ = name;
	model_ = model;
	maxNum_ = maxNum;

	// パーティクルの数
	std::vector<ParticleCS> particleData;
	particleData.resize(maxNum);

	// パーティクルデータを作成
	particleBuffer_.Create(sCommandList, particleData);

	// 空き番号リストの末尾を指すカウンターを作成。最初は全て空いているので最後の番号にする
	std::vector<FreeListIndex> freeCounterData;
	freeCounterData.resize(1);
	freeCounterData[0].count = maxNum - 1;
	freeListIndexBuffer_.Create(sCommandList, freeCounterData);

	// 空き番号リストを作成。最初は全ての番号を順番に入れておく
	std::vector<FreeList> freeListData;
	freeListData.resize(maxNum);
	for (uint32_t i = 0; i < maxNum; ++i) {
		freeListData[i].index = i;
	}
	freeListBuffer_.Create(sCommandList, freeListData);

	// エミッターを作成
	emitterSphere_.Create();
	auto* emitData = emitterSphere_.GetData();
	emitData->count = 10;
	emitData->frequency = 0.5f;
	emitData->frequencyTime = 0.0f;
	emitData->translate = Vector3(0, 0, 0);
	emitData->radius = 0.5f;
	emitData->emit = 0;

	// 時間を作成
	perFrame_.Create();
	perFrame_.GetData()->deltaTime = 0.0f;
	perFrame_.GetData()->time = 0.0f;
}

void ParticleBehaviorGPU::Initialize() {

}

void ParticleBehaviorGPU::Update() {

	// エミッター
	auto* emitData = emitterSphere_.GetData();
	emitData->frequencyTime += FpsCounter::GetGameDeltaTime();
	// 射出間隔を上回ったら射出許可を出して時間を調整
	if (emitData->frequency <= emitData->frequencyTime) {
		emitData->frequencyTime -= emitData->frequency;
		emitData->emit = 1;
	} else {
		emitData->emit = 0;
	}

	// 発射位置を更新
	emitData->translate = emitPos_;

	// 時間
	perFrame_.GetData()->deltaTime = FpsCounter::GetGameDeltaTime();
	perFrame_.GetData()->time += FpsCounter::GetGameDeltaTime();

	// コンピュートシェーダーを更新
	UpdateCompute();
}

void ParticleBehaviorGPU::Draw() {

	// パーティクルを描画
	GetRenderQueue()->SubmitParticleCS(model_, maxNum_, &particleBuffer_, 0.0f);
}

void ParticleBehaviorGPU::UpdateCompute() {
	// uavに遷移
	particleBuffer_.TransitionUAV(sCommandList);

	// エミッター
	EmitParticleDispatch();

	// uavの実行順序を設定
	particleBuffer_.BarrierUAVForUAV(sCommandList);

	// 更新
	UpdateParticleDispatch();

	// srvに遷移
	particleBuffer_.TransitionSRV(sCommandList);
}

void ParticleBehaviorGPU::EmitParticleDispatch() {
	sCommandList->SetComputeRootSignature(sEmitRootSignature);
	sCommandList->SetPipelineState(sEmitPipelineState);

	sCommandList->SetComputeRootDescriptorTable(0, particleBuffer_.GetUAVGpuHandle());
	sCommandList->SetComputeRootDescriptorTable(1, freeListIndexBuffer_.GetUAVGpuHandle());
	sCommandList->SetComputeRootDescriptorTable(2, freeListBuffer_.GetUAVGpuHandle());
	sCommandList->SetComputeRootConstantBufferView(3, emitterSphere_.GetGpuVirtualAddress());
	sCommandList->SetComputeRootConstantBufferView(4, perFrame_.GetGpuVirtualAddress());
	sCommandList->Dispatch(1, 1, 1);
}

void ParticleBehaviorGPU::UpdateParticleDispatch() {
	sCommandList->SetComputeRootSignature(sUpdateRootSignature);
	sCommandList->SetPipelineState(sUpdatePipelineState);

	sCommandList->SetComputeRootDescriptorTable(0, particleBuffer_.GetUAVGpuHandle());
	sCommandList->SetComputeRootDescriptorTable(1, freeListIndexBuffer_.GetUAVGpuHandle());
	sCommandList->SetComputeRootDescriptorTable(2, freeListBuffer_.GetUAVGpuHandle());
	sCommandList->SetComputeRootConstantBufferView(3, perFrame_.GetGpuVirtualAddress());
	sCommandList->Dispatch(1, 1, 1);
}