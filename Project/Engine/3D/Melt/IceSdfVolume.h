#pragma once
#include <cstdint>
#include <vector>
#include "Math/Vector3.h"
#include "3D/Model/VertexData.h"

namespace GameEngine {

	/// <summary>
	/// 氷の形をSDFの格子で持ち、溶けた形をメッシュとして取り出す
	/// </summary>
	class IceSdfVolume {
	public:

		// 溶け方の偏り
		struct MeltShape {
			float topBias = 1.5f;      // 上を向いた面ほど速く溶ける強さ
			float heightBias = 0.6f;   // 高い所ほど速く溶ける強さ
			float noiseAmount = 0.35f; // 場所ごとの溶け方のむら
			float noiseScale = 0.5f;   // むらの大きさ
			float roundRatio = 0.12f;  // 角の丸まり方。形の厚みに対する、ぼかす半径の割合
			float roundUntil = 0.3f;   // この溶けた割合までに、角が丸まりきる
		};

	public:

		/// <summary>
		/// 三角形からSDFを作る。閉じたメッシュであること
		/// </summary>
		/// <param name="positions">頂点の位置(ローカル座標)</param>
		/// <param name="indices">三角形のインデックス</param>
		/// <param name="resolution">一番長い辺を何セルに分けるか</param>
		void Bake(const std::vector<Vector3>& positions, const std::vector<uint32_t>& indices, uint32_t resolution);

		/// <summary>
		/// 格子の点ごとの溶ける速さを作り直す。溶け方を変えたときに呼ぶ
		/// </summary>
		void BuildMeltWeights(const MeltShape& shape);

		/// <summary>
		/// 溶けた割合の形をSurface Netsでメッシュにする
		/// </summary>
		/// <param name="meltAmount">溶けた割合(0~1)。1で全て溶ける</param>
		/// <param name="keepOnGround">底面が溶けて浮かないよう、元の底面の高さへ下ろすか</param>
		void Extract(float meltAmount, bool keepOnGround, std::vector<VertexData>& vertices, std::vector<uint32_t>& indices) const;

		// SDFを作れたか
		bool IsValid() const { return !phi_.empty(); }

		// 格子の点の数
		uint32_t GetCellCount() const { return static_cast<uint32_t>(phi_.size()); }

	private:

		// 格子の点の番号
		int Index(int i, int j, int k) const { return (k * ny_ + j) * nx_ + i; }

		// 格子の点のローカル座標
		Vector3 GridPosition(float i, float j, float k) const;

		// 格子の点でのvaluesの傾き(中心差分)
		Vector3 GridGradient(const std::vector<float>& values, int i, int j, int k) const;

		// 3軸それぞれに箱型のぼかしを掛ける(3回でガウスぼかしに近くなる)
		void BoxBlur(std::vector<float>& values, int radius) const;

	private:
		// 格子の点の数
		int nx_ = 0;
		int ny_ = 0;
		int nz_ = 0;
		// 格子の原点と、セル1個の大きさ
		Vector3 origin_ = { 0.0f,0.0f,0.0f };
		float cellSize_ = 1.0f;

		// 元の形の符号付き距離。内側が負
		std::vector<float> phi_;
		// 距離をぼかしたもの。出っ張った角ほど値が上がり、丸く削れた形になる
		std::vector<float> phiSmooth_;
		// 角が丸まりきる溶けた割合
		float roundUntil_ = 0.3f;
		// モデルの一番長い辺
		float maxExtent_ = 1.0f;
		// 格子の点ごとの溶ける速さの重み
		std::vector<float> meltWeight_;
		// 溶けた割合が1のとき、表面を内側へ下げる距離。全ての点が外側になる深さ
		float meltDepth_ = 0.0f;

		// 元のモデルの底面と高さ
		float bottomY_ = 0.0f;
		float height_ = 1.0f;
		// 三角形の向き
		bool isOutwardCross_ = true;
	};
}
