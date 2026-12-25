#include "pch.h"
#include "Graphics/Resources/SrvResource.h"
#include <cstring>
#include "Graphics/DirectX/CreateBufferResource.h"

using namespace GameEngine;

SrvManager* SrvResource::srvManager_ = nullptr;

void SrvResource::CreateStructuredSrv(uint32_t numElements, uint32_t stride, SrvHeapType type) {
	srvIndex_ = srvManager_->AllocateSrvIndex(type);

	D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc{};
	srvDesc.Format = DXGI_FORMAT_UNKNOWN;
	srvDesc.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
	srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	srvDesc.Buffer.FirstElement = 0;
	srvDesc.Buffer.NumElements = numElements;
	srvDesc.Buffer.StructureByteStride = stride;
	srvDesc.Buffer.Flags = D3D12_BUFFER_SRV_FLAG_NONE;

	srvCpuHandle_ = srvManager_->GetCPUHandle(srvIndex_);
	srvGpuHandle_ = srvManager_->GetGPUHandle(srvIndex_);
	device_->CreateShaderResourceView(resource_.Get(), &srvDesc, srvCpuHandle_);
}

uint32_t SrvResource::CreateStructuredUav(uint32_t numElements, uint32_t stride, SrvHeapType type) {
	const uint32_t uavIndex = srvManager_->AllocateSrvIndex(type);

	D3D12_UNORDERED_ACCESS_VIEW_DESC uavDesc{};
	uavDesc.Format = DXGI_FORMAT_UNKNOWN;
	uavDesc.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
	uavDesc.Buffer.FirstElement = 0;
	uavDesc.Buffer.NumElements = numElements;
	uavDesc.Buffer.StructureByteStride = stride;
	uavDesc.Buffer.CounterOffsetInBytes = 0;
	uavDesc.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_NONE;

	device_->CreateUnorderedAccessView(resource_.Get(), nullptr, &uavDesc, srvManager_->GetCPUHandle(uavIndex));
	return uavIndex;
}

void SrvResource::UploadToDefaultHeap(ID3D12GraphicsCommandList* cmdList, const void* data, size_t sizeInBytes) {
	// DEFAULTヒープのリソースを作成
	resource_ = CreateBufferResource(
		device_,
		sizeInBytes,
		D3D12_HEAP_TYPE_DEFAULT,
		D3D12_RESOURCE_STATE_COPY_DEST, // コピーを待つ状態
		D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS
	);

	// UPLOADヒープのステージングバッファを作成
	Microsoft::WRL::ComPtr<ID3D12Resource> stagingBuffer = CreateBufferResource(
		device_,
		sizeInBytes,
		D3D12_HEAP_TYPE_UPLOAD,
		D3D12_RESOURCE_STATE_GENERIC_READ,
		D3D12_RESOURCE_FLAG_NONE
	);

	// ステージングバッファにCPUデータをコピー
	void* mappedData = nullptr;
	stagingBuffer->Map(0, nullptr, &mappedData);
	std::memcpy(mappedData, data, sizeInBytes);
	stagingBuffer->Unmap(0, nullptr);

	// GPU側でコピーコマンドを発行
	cmdList->CopyBufferRegion(resource_.Get(), 0, stagingBuffer.Get(), 0, sizeInBytes);

	// リソースの状態を遷移
	TransitionResource(cmdList, resource_.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);

	// リソースの破棄を登録する
	ResourceGarbageCollector::GetInstance().Add(stagingBuffer);
}
