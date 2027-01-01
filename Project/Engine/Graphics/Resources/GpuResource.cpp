#include "pch.h"
#include "Graphics/Resources/GpuResource.h"
#include "Graphics/Buffers/DynamicBuffer.h"

using namespace GameEngine;

ID3D12Device5* GpuResource::sDevice = nullptr;
std::weak_ptr<DynamicBufferRegistry> GpuResource::sDynamicBufferRegistry;

std::shared_ptr<DynamicBuffer> GpuResource::CreateDynamicBuffer(size_t sizeInBytes) {
	return std::make_shared<DynamicBuffer>(sDevice, sDynamicBufferRegistry, sizeInBytes);
}