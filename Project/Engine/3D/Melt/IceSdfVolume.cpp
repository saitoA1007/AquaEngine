#include "pch.h"
#define NOMINMAX
#include "3D/Melt/IceSdfVolume.h"
#include <algorithm>
#include <cmath>
#include "Math/Geometry.h"
using namespace GameEngine;

namespace {

	/// <summary>
	/// ベクトルの内積
	/// </summary>
	/// <param name="a">1つ目のベクトル</param>
	/// <param name="b">2つ目のベクトル</param>
	float Dot(const Vector3& a, const Vector3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

	/// <summary>
	/// ベクトルの外積
	/// </summary>
	/// <param name="a">1つ目のベクトル</param>
	/// <param name="b">2つ目のベクトル</param>
	Vector3 Cross(const Vector3& a, const Vector3& b) {
		return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
	}

	/// <summary>
	/// ベクトルの加算、減算
	/// </summary>
	/// <param name="a">1つ目のベクトル</param>
	/// <param name="b">2つ目のベクトル</param>
	Vector3 Add(const Vector3& a, const Vector3& b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
	Vector3 Sub(const Vector3& a, const Vector3& b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }

	/// <summary>
	/// ベクトルのスカラー倍
	/// </summary>
	/// <param name="a">ベクトル</param>
	/// <param name="s">倍率</param>
	Vector3 Scale(const Vector3& a, float s) { return { a.x * s, a.y * s, a.z * s }; }

	/// <summary>
	/// ベクトルの長さ
	/// </summary>
	/// <param name="a">ベクトル</param>
	float Length(const Vector3& a) { return std::sqrt(Dot(a, a)); }

	/// <summary>
	/// 正規化する。長さがほぼ0の場合はfallbackを返す
	/// </summary>
	/// <param name="a">正規化するベクトル</param>
	/// <param name="fallback">正規化できない時に返すベクトル</param>
	Vector3 SafeNormalize(const Vector3& a, const Vector3& fallback) {
		float len = Length(a);
		return len > 1e-8f ? Scale(a, 1.0f / len) : fallback;
	}

	// 点から三角形までの最も近い点
	Vector3 ClosestPointOnTriangle(const Vector3& p, const Vector3& a, const Vector3& b, const Vector3& c) {
		// ボロノイ領域による最近点の判定。点が頂点aの領域にあるか調べる
		Vector3 ab = Sub(b, a);
		Vector3 ac = Sub(c, a);
		Vector3 ap = Sub(p, a);
		float d1 = Dot(ab, ap);
		float d2 = Dot(ac, ap);
		if (d1 <= 0.0f && d2 <= 0.0f) { return a; }

		Vector3 bp = Sub(p, b);
		float d3 = Dot(ab, bp);
		float d4 = Dot(ac, bp);
		if (d3 >= 0.0f && d4 <= d3) { return b; }

		float vc = d1 * d4 - d3 * d2;
		if (vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f) {
			float v = d1 / (d1 - d3);
			return Add(a, Scale(ab, v));
		}

		Vector3 cp = Sub(p, c);
		float d5 = Dot(ab, cp);
		float d6 = Dot(ac, cp);
		if (d6 >= 0.0f && d5 <= d6) { return c; }

		float vb = d5 * d2 - d1 * d6;
		if (vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f) {
			float w = d2 / (d2 - d6);
			return Add(a, Scale(ac, w));
		}

		float va = d3 * d6 - d5 * d4;
		if (va <= 0.0f && (d4 - d3) >= 0.0f && (d5 - d6) >= 0.0f) {
			float w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
			return Add(b, Scale(Sub(c, b), w));
		}

		float denom = 1.0f / (va + vb + vc);
		float v = vb * denom;
		float w = vc * denom;
		return Add(a, Add(Scale(ab, v), Scale(ac, w)));
	}

	/// <summary>
	/// 点から三角形までの最短距離
	/// </summary>
	/// <param name="p">点</param>
	/// <param name="a">三角形の頂点</param>
	/// <param name="b">三角形の頂点</param>
	/// <param name="c">三角形の頂点</param>
	float PointTriangleDistance(const Vector3& p, const Vector3& a, const Vector3& b, const Vector3& c) {
		return Length(Sub(p, ClosestPointOnTriangle(p, a, b, c)));
	}

	// シェーダーのNoiseUtils.hlsliと同じハッシュとバリューノイズ
	float Frac(float x) { return x - std::floor(x); }
	float Hash3Dto1(float x, float y, float z) {
		// 座標を混ぜ合わせて、0から1の疑似乱数を作る
		x = Frac(x * 0.1031f);
		y = Frac(y * 0.1030f);
		z = Frac(z * 0.0973f);
		float d = x * (y + 33.33f) + y * (x + 33.33f) + z * (z + 33.33f);
		x += d; y += d; z += d;
		return Frac((x + y) * z);
	}
	float ValueNoise3D(float x, float y, float z) {
		// 格子の番号と格子内の位置に分け、格子の境目が滑らかに繋がるよう補間係数を3次曲線にする
		float ix = std::floor(x), iy = std::floor(y), iz = std::floor(z);
		float fx = x - ix, fy = y - iy, fz = z - iz;
		float ux = fx * fx * (3.0f - 2.0f * fx);
		float uy = fy * fy * (3.0f - 2.0f * fy);
		float uz = fz * fz * (3.0f - 2.0f * fz);
		auto n = [&](float a, float b, float c) { return Hash3Dto1(ix + a, iy + b, iz + c); };
		auto lerp = [](float a, float b, float t) { return a + (b - a) * t; };
		return lerp(
			lerp(lerp(n(0, 0, 0), n(1, 0, 0), ux), lerp(n(0, 1, 0), n(1, 1, 0), ux), uy),
			lerp(lerp(n(0, 0, 1), n(1, 0, 1), ux), lerp(n(0, 1, 1), n(1, 1, 1), ux), uy), uz);
	}

	/// <summary>
	/// バリューノイズを2段階重ねたfBmノイズ。シェーダー側と計算を合わせる
	/// </summary>
	/// <param name="x">X座標</param>
	/// <param name="y">Y座標</param>
	/// <param name="z">Z座標</param>
	float FBMNoise(float x, float y, float z) {
		return (0.5f * ValueNoise3D(x, y, z) + 0.25f * ValueNoise3D(x * 2.0f, y * 2.0f, z * 2.0f)) / 0.75f;
	}
}

Vector3 IceSdfVolume::GridPosition(float i, float j, float k) const {
	return { origin_.x + i * cellSize_, origin_.y + j * cellSize_, origin_.z + k * cellSize_ };
}

Vector3 IceSdfVolume::GridGradient(const std::vector<float>& values, int i, int j, int k) const {
	// 端では片側の差分にする
	int i0 = std::max(i - 1, 0), i1 = std::min(i + 1, nx_ - 1);
	int j0 = std::max(j - 1, 0), j1 = std::min(j + 1, ny_ - 1);
	int k0 = std::max(k - 1, 0), k1 = std::min(k + 1, nz_ - 1);
	return {
		(values[Index(i1, j, k)] - values[Index(i0, j, k)]) / (static_cast<float>(i1 - i0) * cellSize_),
		(values[Index(i, j1, k)] - values[Index(i, j0, k)]) / (static_cast<float>(j1 - j0) * cellSize_),
		(values[Index(i, j, k1)] - values[Index(i, j, k0)]) / (static_cast<float>(k1 - k0) * cellSize_),
	};
}

void IceSdfVolume::BoxBlur(std::vector<float>& values, int radius) const {
	if (radius <= 0) {
		return;
	}
	// 3次元のぼかしを、軸ごとの1次元のぼかし3回に分けて計算量を減らす
	const int dims[3] = { nx_, ny_, nz_ };
	std::vector<float> line;
	std::vector<float> result;
	for (int axis = 0; axis < 3; ++axis) {
		const int length = dims[axis];
		// この軸に沿った1本の並びごとにぼかす
		const int a1 = (axis + 1) % 3;
		const int a2 = (axis + 2) % 3;
		line.resize(length);
		result.resize(length);
		for (int v = 0; v < dims[a2]; ++v) {
			for (int u = 0; u < dims[a1]; ++u) {
				int c[3] = {};
				c[a1] = u;
				c[a2] = v;
				for (int t = 0; t < length; ++t) {
					c[axis] = t;
					line[t] = values[Index(c[0], c[1], c[2])];
				}
				// 端の外は端の値が続いているとみなし、累積和で半径radiusの平均を取る
				float sum = 0.0f;
				for (int t = -radius; t <= radius; ++t) {
					sum += line[std::clamp(t, 0, length - 1)];
				}
				const float inv = 1.0f / static_cast<float>(radius * 2 + 1);
				// 1つ進むごとに、窓に入る値を足して出る値を引く
				for (int t = 0; t < length; ++t) {
					result[t] = sum * inv;
					sum += line[std::min(t + radius + 1, length - 1)] - line[std::max(t - radius, 0)];
				}
				for (int t = 0; t < length; ++t) {
					c[axis] = t;
					values[Index(c[0], c[1], c[2])] = result[t];
				}
			}
		}
	}
}

void IceSdfVolume::Bake(const std::vector<Vector3>& positions, const std::vector<uint32_t>& indices, uint32_t resolution) {
	phi_.clear();
	meltWeight_.clear();
	if (positions.empty() || indices.size() < 3) {
		return;
	}

	// モデルのAABB
	AABB bounds = { positions[0], positions[0] };
	for (const Vector3& p : positions) {
		ExpandAABB(bounds, p);
	}
	Vector3 extent = Sub(bounds.max, bounds.min);
	float maxExtent = std::max({ extent.x, extent.y, extent.z, 1e-4f });
	maxExtent_ = maxExtent;
	bottomY_ = bounds.min.y;
	height_ = std::max(extent.y, 1e-4f);

	// 外側が必ず格子の端に入るよう、周りに数セルの余白を取る
	resolution = std::max(resolution, 8u);
	const int kPadding = 3;
	cellSize_ = maxExtent / static_cast<float>(resolution);
	// 箱のような面が格子の点にちょうど重なると距離が0になり、内外が決まらず穴が空く。
	// そうならないよう、格子をセルの半端な量だけずらす
	const float kGridShift = 0.37f;
	const float offset = (kPadding + kGridShift) * cellSize_;
	origin_ = Sub(bounds.min, { offset, offset, offset });
	nx_ = static_cast<int>(std::ceil(extent.x / cellSize_)) + 2 + kPadding * 2;
	ny_ = static_cast<int>(std::ceil(extent.y / cellSize_)) + 2 + kPadding * 2;
	nz_ = static_cast<int>(std::ceil(extent.z / cellSize_)) + 2 + kPadding * 2;

	const size_t cellCount = static_cast<size_t>(nx_) * ny_ * nz_;
	const float farDistance = static_cast<float>(nx_ + ny_ + nz_) * cellSize_;
	phi_.assign(cellCount, farDistance);
	// 格子の点ごとに一番近い三角形
	std::vector<int> closestTriangle(cellCount, -1);
	// 格子の点ごとに、z方向へ進んでそこまでに面を横切った回数
	std::vector<int> crossingCount(cellCount, 0);

	const int triangleCount = static_cast<int>(indices.size() / 3);
	auto triangle = [&](int t, Vector3& a, Vector3& b, Vector3& c) {
		a = positions[indices[t * 3 + 0]];
		b = positions[indices[t * 3 + 1]];
		c = positions[indices[t * 3 + 2]];
	};
	// 格子の座標(セル単位)
	auto toGrid = [&](const Vector3& p) { return Scale(Sub(p, origin_), 1.0f / cellSize_); };

	// 三角形の向きを調べる。外向きの法線を、どちらの巻き順で作っているか
	{
		Vector3 center = Scale(Add(bounds.min, bounds.max), 0.5f);
		float orientation = 0.0f;
		for (int t = 0; t < triangleCount; ++t) {
			Vector3 a, b, c;
			triangle(t, a, b, c);
			Vector3 n = Cross(Sub(b, a), Sub(c, a));
			Vector3 centroid = Scale(Add(Add(a, b), c), 1.0f / 3.0f);
			orientation += Dot(n, Sub(centroid, center));
		}
		isOutwardCross_ = orientation >= 0.0f;
	}

	for (int t = 0; t < triangleCount; ++t) {
		Vector3 a, b, c;
		triangle(t, a, b, c);
		Vector3 ga = toGrid(a), gb = toGrid(b), gc = toGrid(c);

		// 三角形の近く(1セル)だけは正確な距離を入れる
		const int kExactBand = 1;
		int i0 = std::clamp(static_cast<int>(std::floor(std::min({ ga.x, gb.x, gc.x }))) - kExactBand, 0, nx_ - 1);
		int i1 = std::clamp(static_cast<int>(std::ceil(std::max({ ga.x, gb.x, gc.x }))) + kExactBand, 0, nx_ - 1);
		int j0 = std::clamp(static_cast<int>(std::floor(std::min({ ga.y, gb.y, gc.y }))) - kExactBand, 0, ny_ - 1);
		int j1 = std::clamp(static_cast<int>(std::ceil(std::max({ ga.y, gb.y, gc.y }))) + kExactBand, 0, ny_ - 1);
		int k0 = std::clamp(static_cast<int>(std::floor(std::min({ ga.z, gb.z, gc.z }))) - kExactBand, 0, nz_ - 1);
		int k1 = std::clamp(static_cast<int>(std::ceil(std::max({ ga.z, gb.z, gc.z }))) + kExactBand, 0, nz_ - 1);
		for (int k = k0; k <= k1; ++k) {
			for (int j = j0; j <= j1; ++j) {
				for (int i = i0; i <= i1; ++i) {
					Vector3 p = GridPosition(static_cast<float>(i), static_cast<float>(j), static_cast<float>(k));
					float d = PointTriangleDistance(p, a, b, c);
					int index = Index(i, j, k);
					if (d < phi_[index]) {
						phi_[index] = d;
						closestTriangle[index] = t;
					}
				}
			}
		}

		// 内外の判定用に、格子の点を通るz方向の直線と三角形の交点を数える
		// 直線が三角形の辺や頂点をちょうど通らないよう、わずかにずらした位置で調べる
		const float kJitterX = 0.000137f;
		const float kJitterY = 0.000213f;
		// 三角形のxy平面上の範囲にある格子の列だけを調べる
		int ci0 = std::clamp(static_cast<int>(std::ceil(std::min({ ga.x, gb.x, gc.x }))), 0, nx_ - 1);
		int ci1 = std::clamp(static_cast<int>(std::floor(std::max({ ga.x, gb.x, gc.x }))), 0, nx_ - 1);
		int cj0 = std::clamp(static_cast<int>(std::ceil(std::min({ ga.y, gb.y, gc.y }))), 0, ny_ - 1);
		int cj1 = std::clamp(static_cast<int>(std::floor(std::max({ ga.y, gb.y, gc.y }))), 0, ny_ - 1);
		float area = (gb.x - ga.x) * (gc.y - ga.y) - (gc.x - ga.x) * (gb.y - ga.y);
		if (std::abs(area) < 1e-12f) {
			continue; // z方向から見て潰れた三角形は横切らない
		}
		for (int j = cj0; j <= cj1; ++j) {
			for (int i = ci0; i <= ci1; ++i) {
				float px = static_cast<float>(i) + kJitterX;
				float py = static_cast<float>(j) + kJitterY;
				// 2Dの重心座標
				float wa = ((gb.x - px) * (gc.y - py) - (gc.x - px) * (gb.y - py)) / area;
				float wb = ((gc.x - px) * (ga.y - py) - (ga.x - px) * (gc.y - py)) / area;
				float wc = 1.0f - wa - wb;
				if (wa < 0.0f || wb < 0.0f || wc < 0.0f) {
					continue;
				}
				float z = wa * ga.z + wb * gb.z + wc * gc.z;
				// 交点より奥の格子の点から数える
				int k = std::max(static_cast<int>(std::ceil(z)), 0);
				if (k < nz_) {
					crossingCount[Index(i, j, k)]++;
				}
			}
		}
	}

	// 近くの格子の点が知っている三角形を使って、遠くの点まで距離を広げる
	// Fast Sweeping法で、8方向から順に走査して最近の三角形を隣へ伝える。取りこぼしを減らすため2周する
	for (int pass = 0; pass < 2; ++pass) {
		for (int dk = -1; dk <= 1; dk += 2) {
			for (int dj = -1; dj <= 1; dj += 2) {
				for (int di = -1; di <= 1; di += 2) {
					int startI = di > 0 ? 1 : nx_ - 2, endI = di > 0 ? nx_ : -1;
					int startJ = dj > 0 ? 1 : ny_ - 2, endJ = dj > 0 ? ny_ : -1;
					int startK = dk > 0 ? 1 : nz_ - 2, endK = dk > 0 ? nz_ : -1;
					for (int k = startK; k != endK; k += dk) {
						for (int j = startJ; j != endJ; j += dj) {
							for (int i = startI; i != endI; i += di) {
								int index = Index(i, j, k);
								Vector3 p = GridPosition(static_cast<float>(i), static_cast<float>(j), static_cast<float>(k));
								// 進んできた側の7個の隣を調べる
								const int neighbors[7][3] = {
									{ i - di, j, k }, { i, j - dj, k }, { i, j, k - dk },
									{ i - di, j - dj, k }, { i - di, j, k - dk }, { i, j - dj, k - dk },
									{ i - di, j - dj, k - dk } };
								for (const auto& n : neighbors) {
									int t = closestTriangle[Index(n[0], n[1], n[2])];
									if (t < 0 || t == closestTriangle[index]) {
										continue;
									}
									Vector3 a, b, c;
									triangle(t, a, b, c);
									float d = PointTriangleDistance(p, a, b, c);
									if (d < phi_[index]) {
										phi_[index] = d;
										closestTriangle[index] = t;
									}
								}
							}
						}
					}
				}
			}
		}
	}

	// z方向へ進んで面を奇数回横切っていれば内側
	for (int j = 0; j < ny_; ++j) {
		for (int i = 0; i < nx_; ++i) {
			int total = 0;
			for (int k = 0; k < nz_; ++k) {
				int index = Index(i, j, k);
				total += crossingCount[index];
				if (total % 2 == 1) {
					phi_[index] = -phi_[index];
				}
			}
		}
	}

	// 溶け方の重みは呼び出し側でBuildMeltWeights()を呼んで作る
	// 呼ばれる前でも使えるよう、均一に溶ける重みで初期化しておく
	meltWeight_.assign(phi_.size(), 1.0f);
	phiSmooth_ = phi_;
}

void IceSdfVolume::BuildMeltWeights(const MeltShape& shape) {
	if (!IsValid()) {
		return;
	}

	meltWeight_.assign(phi_.size(), 1.0f);
	meltDepth_ = 0.0f;
	const float noiseScale = std::max(shape.noiseScale, 1e-3f);

	// 距離をぼかしておく。平らな面の近くでは距離が直線的に変わるのでぼかしても変わらず、
	// 出っ張った角の近くだけ外側の正の値が混ざって値が上がる。溶けるときにこれを混ぜると、角から丸く削れる
	// (実際の氷も、角は周りの多くの方向から熱を受けるので先に溶けて丸くなる)
	// ぼかす半径は形の厚み(一番深い内側の点までの距離の2倍)に合わせる。
	// 一番長い辺に合わせると、つららのような細い形は丸まる前に痩せきってしまう
	float maxInside = 0.0f;
	for (float value : phi_) {
		maxInside = std::max(maxInside, -value);
	}
	phiSmooth_ = phi_;
	const int blurRadius = static_cast<int>(std::round(shape.roundRatio * maxInside * 2.0f / cellSize_));
	for (int pass = 0; pass < 3; ++pass) {
		BoxBlur(phiSmooth_, blurRadius);
	}
	roundUntil_ = std::max(shape.roundUntil, 1e-3f);

	for (int k = 0; k < nz_; ++k) {
		for (int j = 0; j < ny_; ++j) {
			for (int i = 0; i < nx_; ++i) {
				int index = Index(i, j, k);
				Vector3 p = GridPosition(static_cast<float>(i), static_cast<float>(j), static_cast<float>(k));

				// 距離の傾きは一番近い表面の外向きの法線
				Vector3 n = SafeNormalize(GridGradient(phi_, i, j, k), { 0.0f,1.0f,0.0f });
				float h = std::clamp((p.y - bottomY_) / height_, 0.0f, 1.0f);

				// 上を向いた面と高い所ほど速く溶ける
				float w = 1.0f + shape.topBias * std::max(n.y, 0.0f) + shape.heightBias * h;
				// 場所ごとのむら
				float noise = FBMNoise(p.x / noiseScale, p.y / noiseScale, p.z / noiseScale);
				w *= 1.0f + shape.noiseAmount * (noise * 2.0f - 1.0f);
				w = std::max(w, 0.15f);
				meltWeight_[index] = w;

				// 溶けた割合が1(角は丸まりきっている)で、内側の全ての点が外側へ出る深さを求める
				if (phiSmooth_[index] < 0.0f) {
					meltDepth_ = std::max(meltDepth_, -phiSmooth_[index] / w);
				}
			}
		}
	}
	// 最後の1セル分の小さな塊も確実に消えるよう、少し余分に下げる
	meltDepth_ = meltDepth_ * 1.02f + cellSize_ * 0.5f;
}

void IceSdfVolume::Extract(float meltAmount, bool keepOnGround, std::vector<VertexData>& vertices, std::vector<uint32_t>& indices) const {
	vertices.clear();
	indices.clear();
	if (!IsValid()) {
		return;
	}

	// 溶けた形の距離。角を丸めた距離へ近づけながら、表面を重みの分だけ内側へ下げる
	const float m = std::clamp(meltAmount, 0.0f, 1.0f);
	const float depth = meltDepth_ * m;
	float t = std::clamp(m / roundUntil_, 0.0f, 1.0f);
	const float rounding = t * t * (3.0f - 2.0f * t);
	std::vector<float> values(phi_.size());
	for (size_t i = 0; i < phi_.size(); ++i) {
		float base = phi_[i] + (phiSmooth_[i] - phi_[i]) * rounding;
		values[i] = base + depth * meltWeight_[i];
	}

	// セルごとに頂点を1個置く(Surface Nets)
	const int cx = nx_ - 1, cy = ny_ - 1, cz = nz_ - 1;
	auto cellIndex = [&](int i, int j, int k) { return (k * cy + j) * cx + i; };
	std::vector<int> cellVertex(static_cast<size_t>(cx) * cy * cz, -1);

	// セルの8個の角と12本の辺
	static const int kCorners[8][3] = {
		{0,0,0},{1,0,0},{0,1,0},{1,1,0},{0,0,1},{1,0,1},{0,1,1},{1,1,1} };
	static const int kEdges[12][2] = {
		{0,1},{2,3},{4,5},{6,7}, {0,2},{1,3},{4,6},{5,7}, {0,4},{1,5},{2,6},{3,7} };

	for (int k = 0; k < cz; ++k) {
		for (int j = 0; j < cy; ++j) {
			for (int i = 0; i < cx; ++i) {
				float v[8];
				int insideMask = 0;
				for (int c = 0; c < 8; ++c) {
					v[c] = values[Index(i + kCorners[c][0], j + kCorners[c][1], k + kCorners[c][2])];
					// 内側の角をビットで記録する
					if (v[c] < 0.0f) { insideMask |= 1 << c; }
				}
				// 全て内側か全て外側なら表面は通らない
				if (insideMask == 0 || insideMask == 0xFF) {
					continue;
				}

				// 表面が横切る辺の交点を平均した位置に頂点を置く
				Vector3 sum = { 0.0f,0.0f,0.0f };
				int crossings = 0;
				for (const auto& e : kEdges) {
					float v0 = v[e[0]], v1 = v[e[1]];
					if ((v0 < 0.0f) == (v1 < 0.0f)) {
						continue;
					}
					// 両端の距離の比から、距離が0になる位置を線形補間で求める
					float crossT = v0 / (v0 - v1);
					const int* c0 = kCorners[e[0]];
					const int* c1 = kCorners[e[1]];
					sum = Add(sum, {
						c0[0] + (c1[0] - c0[0]) * crossT,
						c0[1] + (c1[1] - c0[1]) * crossT,
						c0[2] + (c1[2] - c0[2]) * crossT });
					++crossings;
				}
				Vector3 local = Scale(sum, 1.0f / static_cast<float>(crossings));

				// 法線は8個の角の傾きを、頂点の位置で線形補間する
				Vector3 g = { 0.0f,0.0f,0.0f };
				for (int c = 0; c < 8; ++c) {
					float wx = kCorners[c][0] ? local.x : 1.0f - local.x;
					float wy = kCorners[c][1] ? local.y : 1.0f - local.y;
					float wz = kCorners[c][2] ? local.z : 1.0f - local.z;
					Vector3 grad = GridGradient(values, i + kCorners[c][0], j + kCorners[c][1], k + kCorners[c][2]);
					g = Add(g, Scale(grad, wx * wy * wz));
				}
				Vector3 normal = SafeNormalize(g, { 0.0f,1.0f,0.0f });

				Vector3 position = GridPosition(i + local.x, j + local.y, k + local.z);

				// 法線に垂直な接線
				Vector3 helper = std::abs(normal.y) < 0.99f ? Vector3{ 0.0f,1.0f,0.0f } : Vector3{ 1.0f,0.0f,0.0f };
				Vector3 tangent = SafeNormalize(Cross(helper, normal), { 1.0f,0.0f,0.0f });

				VertexData vertex{};
				vertex.position = { position.x, position.y, position.z, 1.0f };
				vertex.normal = normal;
				vertex.texcoord = { position.x, -position.y };
				vertex.tangent = { tangent.x, tangent.y, tangent.z, 1.0f };

				cellVertex[cellIndex(i, j, k)] = static_cast<int>(vertices.size());
				vertices.push_back(vertex);
			}
		}
	}

	// 表面が横切る格子の辺ごとに、その辺を囲む4つのセルの頂点で四角形を作る
	auto addQuad = [&](int c0, int c1, int c2, int c3, bool flip) {
		int q[4] = { cellVertex[c0], cellVertex[c1], cellVertex[c2], cellVertex[c3] };
		if (q[0] < 0 || q[1] < 0 || q[2] < 0 || q[3] < 0) {
			return;
		}
		if (flip) {
			std::swap(q[1], q[3]);
		}
		indices.insert(indices.end(), {
			static_cast<uint32_t>(q[0]), static_cast<uint32_t>(q[1]), static_cast<uint32_t>(q[2]),
			static_cast<uint32_t>(q[0]), static_cast<uint32_t>(q[2]), static_cast<uint32_t>(q[3]) });
	};

	// 格子の辺ごとに、両端の内外が異なるかを調べて面を張る
	for (int k = 0; k < nz_; ++k) {
		for (int j = 0; j < ny_; ++j) {
			for (int i = 0; i < nx_; ++i) {
				bool inside0 = values[Index(i, j, k)] < 0.0f;
				// 四角形は軸の+方向がcross(b-a, c-a)になる順に並べてある
				// 内側から外側へ向かう辺なら外向きの法線は+方向
				auto needFlip = [&](bool insideStart) {
					bool outwardIsPositive = insideStart;
					return outwardIsPositive != isOutwardCross_;
				};
				// x方向の辺
				if (i < nx_ - 1 && j >= 1 && k >= 1 && j < ny_ - 1 && k < nz_ - 1) {
					bool inside1 = values[Index(i + 1, j, k)] < 0.0f;
					if (inside0 != inside1) {
						addQuad(cellIndex(i, j - 1, k - 1), cellIndex(i, j, k - 1), cellIndex(i, j, k), cellIndex(i, j - 1, k), needFlip(inside0));
					}
				}
				// y方向の辺
				if (j < ny_ - 1 && i >= 1 && k >= 1 && i < nx_ - 1 && k < nz_ - 1) {
					bool inside1 = values[Index(i, j + 1, k)] < 0.0f;
					if (inside0 != inside1) {
						addQuad(cellIndex(i - 1, j, k - 1), cellIndex(i - 1, j, k), cellIndex(i, j, k), cellIndex(i, j, k - 1), needFlip(inside0));
					}
				}
				// z方向の辺
				if (k < nz_ - 1 && i >= 1 && j >= 1 && i < nx_ - 1 && j < ny_ - 1) {
					bool inside1 = values[Index(i, j, k + 1)] < 0.0f;
					if (inside0 != inside1) {
						addQuad(cellIndex(i - 1, j - 1, k), cellIndex(i, j - 1, k), cellIndex(i, j, k), cellIndex(i - 1, j, k), needFlip(inside0));
					}
				}
			}
		}
	}

	// 底面も溶けて浮いた分だけ、元の底面の高さへ下ろす
	if (keepOnGround && !vertices.empty()) {
		float minY = vertices[0].position.y;
		for (const VertexData& vertex : vertices) {
			minY = std::min(minY, vertex.position.y);
		}
		float offset = bottomY_ - minY;
		if (offset < 0.0f) {
			for (VertexData& vertex : vertices) {
				vertex.position.y += offset;
			}
		}
	}
}
