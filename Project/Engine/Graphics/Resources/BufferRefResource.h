#pragma once
#include "Graphics/Buffers/BufferRefManager.h"

namespace GameEngine {

	/// <summary>
	/// BufferRefManagerを参照するリソースの基底クラス
	/// </summary>
	class BufferRefResource {
	public:
		virtual ~BufferRefResource() = default;

		/// <summary>
		/// 参照用データの管理機能を設定する
		/// </summary>
		/// <param name="bufferRefManager">参照用データの管理機能</param>
		static void StaticInitialize(BufferRefManager* bufferRefManager) {
			sBufferRefManager = bufferRefManager;
		}

	protected:
		static BufferRefManager* sBufferRefManager;
	};
}