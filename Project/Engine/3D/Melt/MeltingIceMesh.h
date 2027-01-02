#pragma once
#include <memory>
#include <vector>
#include "Graphics/Buffers/VertexBuffer.h"
#include "Graphics/Buffers/IndexBuffer.h"
#include "3D/Model/VertexData.h"
#include "Graphics/Raytracing/BLAS.h"
#include "Graphics/Buffers/RefBuffer.h"

namespace GameEngine {

	/// <summary>
	/// 溶けて形が変わる氷のメッシュ。形が変わるたびに頂点、インデックス、BLASを作り直してレイトレで描画する
	/// </summary>
	class MeltingIceMesh {
	public:
		MeltingIceMesh() = default;
		~MeltingIceMesh() = default;

		// BLASの構築に使うコマンドリストを設定
		static void StaticInitialize(ID3D12GraphicsCommandList4* commandList) { sCommandList = commandList; }

		// 参照用のデータを作る
		void Initialize();

		// レイトレで使用するマテリアルとインスタンスマスクを設定
		void SetMaterial(uint32_t materialSrvIndex, uint32_t instanceMask);

		/// <summary>
		/// 新しい形を設定する。GPU側への反映はFlushIfDirty()で行う
		/// </summary>
		void SetGeometry(std::vector<VertexData>&& vertices, std::vector<uint32_t>&& indices);

		// 形が変わっていれば、頂点、インデックス、BLASを作り直す。コマンドリストを記録できる描画処理の中で呼ぶ
		void FlushIfDirty();

		// 描画する三角形を持っているか
		bool HasGeometry() const { return blas_ != nullptr && indexCount_ > 0; }

		/// <summary>
		/// 溶ける氷のBLASを取得
		/// </summary>
		BLAS* GetBLAS() const { return blas_.get(); }

		/// <summary>
		/// レイトレの参照用データのインデックスを取得
		/// </summary>
		uint32_t GetRefIndex() const { return refBuffer_.GetRefIndex(); }

		/// <summary>
		/// レイトレのインスタンスマスクを取得
		/// </summary>
		uint32_t GetInstanceMask() const { return refBuffer_.GetInstanceMask(); }

		// 今の三角形の数
		uint32_t GetTriangleCount() const { return indexCount_ / 3; }

	private:
		// コピー禁止
		MeltingIceMesh(const MeltingIceMesh&) = delete;
		MeltingIceMesh& operator=(const MeltingIceMesh&) = delete;

		static ID3D12GraphicsCommandList4* sCommandList;

		// GPUへ反映待ちの形
		std::vector<VertexData> pendingVertices_;
		std::vector<uint32_t> pendingIndices_;
		bool isDirty_ = false;

		std::unique_ptr<VertexBuffer<VertexData>> vertexBuffer_;
		std::unique_ptr<IndexBuffer> indexBuffer_;
		std::unique_ptr<BLAS> blas_;
		uint32_t indexCount_ = 0;

		// シェーダー側から頂点、インデックス、マテリアルを引くための参照
		RefBuffer refBuffer_;
	};
}
