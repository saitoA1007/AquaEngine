#pragma once
#include "Graphics/Buffers/BufferRefManager.h"

namespace GameEngine {

	class BufferRefResource {
	public:
		virtual ~BufferRefResource() = default;

		static void StaticInitialize(BufferRefManager* bufferRefManager) {
			sBufferRefManager = bufferRefManager;
		}

	protected:
		static BufferRefManager* sBufferRefManager;
	};
}