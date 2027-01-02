#pragma once
#include "Graphics/Buffers/BufferRefManager.h"

namespace GameEngine {

	/// <summary>
	/// BufferRefManagerを参照するリソースの基底クラス
	/// </summary>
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