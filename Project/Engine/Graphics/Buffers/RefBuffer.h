#pragma once
#include "Graphics/Resources/BufferRefResource.h"
#include "Graphics/Buffers/BufferRefManager.h"

namespace GameEngine {

	// ヒットグループの番号
	// RaytracingPipeline::CreateShaderTableでレコードを追加する順番と揃える
	enum class HitGroupIndex : uint32_t {
		kDefaultModel, // 標準
		kIceModel,     // 氷
	};

	/// <summary>
	/// レイトレで使用する参照したいバッファのハンドルを持つ構造体を作成する
	/// </summary>
	class RefBuffer : public BufferRefResource {
	public:
		/// <summary>
		/// 確保した参照用データのインデックスを返却する
		/// </summary>
		~RefBuffer() {
			// bufferRefの解放
			if (isCreated_) {
				sBufferRefManager->ReleaseIndex(refIndex_);
			}
		}

		/// <summary>
		/// データを作成
		/// </summary>
		/// <param name="type">バッファのタイプを設定</param>
		void Create() {
			// 参照用データを作成
			refIndex_ = sBufferRefManager->AllocateIndex();
			refData_ = sBufferRefManager->GetBufferRef(refIndex_);
			isCreated_ = true;
		}

		// アクセス用のsrvインデックス
		const uint32_t& GetRefIndex() const { return refIndex_; }

		/// <summary>
		/// GPUに送る参照用データを取得
		/// </summary>
		BufferRef* GetRefData() const { return refData_; }

		// 使用するタイプを設定
		void SetType(const uint32_t& type) {
			refData_->type = type;
		}

		// 使用するタイプとマテリアルのSRVインデックスを設定
		void SetBufferMaterial(const uint32_t& type,const uint32_t& materialSrvIndex) {
			refData_->type = type;
			// ResourceDescriptorHeapで参照するため、ヒープの絶対インデックスを保持する
			refData_->materialIndex = materialSrvIndex;
		}

		// モデル情報を設定する
		void SetModelData(const uint32_t& vertexHandle, const uint32_t& indexHandle, uint32_t vertexOffset = 0, uint32_t indexOffset = 0) {
			refData_->indexHandle = indexHandle;
			refData_->vertexHandle = vertexHandle;
			refData_->vertexOffset = vertexOffset;
			refData_->indexOffset = indexOffset;
		}

		// 使用するヒットグループを設定
		void SetHitGroupIndex(uint32_t index) {
			useHitGroupIndex_ = index;
		}

		// 使用するヒットグループを取得
		uint32_t GetUseHitGroupIndex() const { return useHitGroupIndex_; }

		// レイキャスト時のフィルタリング用マスクを設定する
		void SetInstanceMask(uint32_t mask) {
			instanceMask_ = mask;
		}

		// レイキャスト時のフィルタリング用マスクを取得
		uint32_t GetInstanceMask() const { return instanceMask_; }

	private:
		uint32_t refIndex_ = 0;
		BufferRef* refData_ = nullptr;

		// 使用するヒットグループ
		uint32_t useHitGroupIndex_ = 0;

		// レイキャスト時のフィルタリング用マスク
		uint32_t instanceMask_ = 0x01;

		bool isCreated_ = false;
	};
}