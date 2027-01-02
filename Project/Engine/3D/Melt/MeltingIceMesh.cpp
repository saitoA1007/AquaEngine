#include "pch.h"
#include "3D/Melt/MeltingIceMesh.h"
using namespace GameEngine;

ID3D12GraphicsCommandList4* MeltingIceMesh::sCommandList = nullptr;

void MeltingIceMesh::Initialize() {
	refBuffer_.Create();
}

void MeltingIceMesh::SetMaterial(uint32_t materialSrvIndex, uint32_t instanceMask) {
	refBuffer_.SetBufferMaterial(0, materialSrvIndex);
	refBuffer_.SetInstanceMask(instanceMask);
}

void MeltingIceMesh::SetGeometry(std::vector<VertexData>&& vertices, std::vector<uint32_t>&& indices) {
	// ここではデータを受け取るだけにし、GPUリソースの作成は描画前におこなう
	pendingVertices_ = std::move(vertices);
	pendingIndices_ = std::move(indices);
	isDirty_ = true;
}

void MeltingIceMesh::FlushIfDirty() {
	if (!isDirty_) {
		return;
	}
	isDirty_ = false;

	// 毎フレームGPUの完了を待っているため、前フレームで使っていたバッファはここで作り直してよい
	indexCount_ = static_cast<uint32_t>(pendingIndices_.size());
	if (indexCount_ == 0 || pendingVertices_.empty()) {
		indexCount_ = 0;
		vertexBuffer_.reset();
		indexBuffer_.reset();
		blas_.reset();
		return;
	}

	vertexBuffer_ = std::make_unique<VertexBuffer<VertexData>>();
	vertexBuffer_->Create(pendingVertices_);
	indexBuffer_ = std::make_unique<IndexBuffer>();
	indexBuffer_->Create(pendingIndices_);

	blas_ = std::make_unique<BLAS>();
	blas_->Create(sCommandList, vertexBuffer_->GetView(), indexBuffer_->GetView(),
		vertexBuffer_->GetTotalVertices(), indexCount_, false);

	refBuffer_.SetModelData(vertexBuffer_->GetSrvIndex(), indexBuffer_->GetSrvIndex(), 0, 0);

	pendingVertices_.clear();
	pendingIndices_.clear();
}
