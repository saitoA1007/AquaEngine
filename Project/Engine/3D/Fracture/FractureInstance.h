#pragma once
#include "Math/Matrix4x4.h"
#include "Math/Transform.h"
#include "Graphics/Buffers/ConstantBuffer.h"
#include "Graphics/Buffers/StructuredBuffer.h"
#include "3D/Model/PackedGeometryBuffer.h"
#include "3D/Fracture/RuntimeFractureBuffer.h"

namespace GameEngine {

	// CPU側で各破片の状態を管理
	struct FractureChunkState {
		Transform transform;
		Vector3 velocity;

		Vector3 crackVelocity;         // 位置ばねの速度
		Vector3 crackAngularVelocity;  // 回転ばねの速度
		Vector3 crackRestOffset;	   // ばねの収束目標位置

		Vector3 pivot;                 // 破片の中心のローカル座標で回転の中心
		float bottomOffset;            // 中心から破片の底までの高さ
		Vector3 angularVelocity;       // 落下中の回転速度
		bool isGroundActive;           // 地面との判定を行うか
		bool isSleeping;               // 地面の上で止まったか
	};

	/// <summary>
	/// GPUに送る破片1つ分のデータ
	/// </summary>
	struct FractureForGPU {
		Matrix4x4 world;
		Matrix4x4 worldInverseTranspose;

		uint32_t vertexOffset; // PackedGeometryBuffer内でのチャンクの頂点開始位置
		uint32_t indexOffset; // PackedGeometryBuffer内でのチャンクのインデックス開始位置
		uint32_t indexCount;
		uint32_t chunkId; // シェーダー側でgParticleを引くためのID
	};

	// ExecuteIndirect用の引数
	struct FractureIndirectCommand {
		D3D12_DRAW_INDEXED_ARGUMENTS drawArguments;
	};

	/// <summary>
	/// 破壊オブジェクトの破片ごとの状態と、描画用のデータを管理するクラス
	/// </summary>
	class FractureInstance {
	public:
		FractureInstance() = default;

		/// <summary>
		/// デストラクタ
		/// </summary>
		~FractureInstance();

		/// <summary>
		/// 初期化
		/// </summary>
		/// <param name="transform"></param>
		void Initialize(const std::vector<uint32_t>& chunkIds, const PackedGeometryBuffer& geometryBuffer);

		/// <summary>
		/// SRTを適応
		/// </summary>
		void Update();

	public:

		// GeometryRangeを直接渡して初期化
		void InitializeFromRanges(const std::vector<GeometryRange>& ranges);

		// 指定メッシュを衝撃点周りでランタイムカットし、その結果でこのインスタンスを構築する
		void ApplyRuntimeCut(const Fragment& source, const Vector3& impactPos, float craterRadius, int numSites,int planeCount);

		/// <summary>
		/// インスタンスデータのGPU用SRVハンドルを取得
		/// </summary>
		CD3DX12_GPU_DESCRIPTOR_HANDLE GetInstancingSrvGPU() const { return buffer_.GetSrvGpuHandle(); }

		/// <summary>
		/// 描画するモデルの数
		/// </summary>
		/// <returns></returns>
		const uint32_t GetNumInstance() { return numInstance_; }

		// 描画すべきインスタンスを1つ以上持っているか
		bool HasInstances() const { return numInstance_ > 0; }

		// インスタンスを空にする
		void Clear() { numInstance_ = 0; }

		// ラスタライズ描画で使用する親行列
		void SetParentWorldMatrix(const Matrix4x4& worldMatrix) { parentWorldMatrix_ = worldMatrix; }

		// トランスフォーム
		std::vector<FractureChunkState>& GetTransformDatas() { return transformData_; }

		// 回転の中心と、中心から底までの高さを設定する
		void SetPivot(uint32_t index, const Vector3& pivot, float bottomOffset) {
			transformData_[index].pivot = pivot;
			transformData_[index].bottomOffset = bottomOffset;
		}

		/// <summary>
		/// 破片ごとのインスタンスデータのバッファを取得
		/// </summary>
		StructuredBuffer<FractureForGPU>& GetBuffer() { return buffer_; }

		/// <summary>
		/// ExecuteIndirectで使う描画引数のバッファを取得
		/// </summary>
		ConstantBuffer<FractureIndirectCommand>& GetArgumentBuffer() { return argumentBuffer_; }

		// インスタンス番号(0～numInstance-1)を持つ、インスタンス単位の頂点バッファ
		const D3D12_VERTEX_BUFFER_VIEW& GetInstanceIndexBufferView() const { return instanceIndexBufferView_; }

		// ランタイムカットで構築された場合のみ有効
		bool HasRuntimeGeometry() const { return runtimeBuffer_ != nullptr; }

		/// <summary>
		/// ランタイムカットで作った形状の頂点バッファビューを取得。HasRuntimeGeometryがtrueの時だけ使用できる
		/// </summary>
		const D3D12_VERTEX_BUFFER_VIEW& GetRuntimeVertexBufferView() const { return runtimeBuffer_->GetVertexBufferView(); }

		/// <summary>
		/// ランタイムカットで作った形状のインデックスバッファビューを取得。HasRuntimeGeometryがtrueの時だけ使用できる
		/// </summary>
		const D3D12_INDEX_BUFFER_VIEW& GetRuntimeIndexBufferView() const { return runtimeBuffer_->GetIndexBufferView(); }

		// レイトレのTLASインスタンス行列に使う、チャンク単体のワールド行列
		const Matrix4x4& GetChunkWorldMatrix(uint32_t index) const { return instancingData_[index].world; }

		/// <summary>
		/// 指定したインスタンスのチャンクのIDを取得
		/// </summary>
		/// <param name="index">インスタンスの番号</param>
		uint32_t GetChunkId(uint32_t index) const { return instancingData_[index].chunkId; }

	private:
		// コピー禁止
		FractureInstance(const FractureInstance&) = delete;
		FractureInstance& operator=(const FractureInstance&) = delete;

		// インスタンスが持つsrvインデックス
		uint32_t srvIndex_ = 0;

		// transformData配列数
		uint32_t numInstance_ = 0;

		// リソース
		StructuredBuffer<FractureForGPU> buffer_;
		FractureForGPU* instancingData_ = nullptr;

		std::vector<FractureChunkState> transformData_;

		// SetParentWorldMatrixで設定される、生成元オブジェクトのワールド行列
		Matrix4x4 parentWorldMatrix_ = Matrix4x4::MakeIdentity();

		// ExecuteIndirect用の間接描画引数バッファ
		ConstantBuffer<FractureIndirectCommand> argumentBuffer_;
		FractureIndirectCommand* argumentData_ = nullptr;

		// インスタンス番号の頂点バッファ
		ConstantBuffer<uint32_t> instanceIndexBuffer_;
		D3D12_VERTEX_BUFFER_VIEW instanceIndexBufferView_{};

		// これ未満の三角形数になった破片はそれ以上分割しない
		static constexpr size_t kMinTriangleCount = 12;

		// ランタイム分割
		std::unique_ptr<RuntimeFractureBuffer> runtimeBuffer_;

	private:

		/// <summary>
		/// 指定した数のインスタンスに必要なバッファを確保する。0の場合はバッファを持たない状態にする
		/// </summary>
		/// <param name="count">インスタンスの数</param>
		void AllocateBuffers(uint32_t count);

		// 破片の状態を初期値に戻す
		void ResetState(FractureChunkState& state);

		/// <summary>
		/// 指定した番号のインスタンスに、描画範囲とチャンクのIDを書き込む
		/// </summary>
		/// <param name="index">インスタンスの番号</param>
		/// <param name="range">頂点とインデックスの描画範囲</param>
		/// <param name="chunkId">チャンクのID</param>
		void WriteInstance(uint32_t index, const GeometryRange& range, uint32_t chunkId);
	};
}

