#pragma once
#include <algorithm>
#include"Math/Vector3.h"

/// <summary>
/// 平面
/// </summary>
struct Plane {
	Vector3 normal; // 法線
	float distance; // 距離
};

// 直線(無限に続く)
struct Line {
	Vector3 origin; // 始点
	Vector3 diff; // 終点への差分ベクトル
};

// 半直線(始点から無限に続く)
struct Ray {
	Vector3 origin; // 始点
	Vector3 diff; // 終点への差分ベクトル
};

// 線分(始点から終点まで)
struct Segment {
	Vector3 origin; // 始点
	Vector3 diff; // 終点への差分ベクトル
};

/// <summary>
/// 三角形
/// </summary>
struct Triangle {
	Vector3 vertices[3]; // 頂点
};

/// <summary>
/// 球
/// </summary>
struct Sphere {
	Vector3 center; // 中心
	float radius;   // 半径
};

/// <summary>
/// 座標軸に平行な直方体
/// </summary>
struct AABB {
	Vector3 min; // 最小点
	Vector3 max; // 最大点
};

/// <summary>
/// 回転した直方体
/// </summary>
struct OBB {
	Vector3 center; // 中心点
	Vector3 orientations[3]; // 座標軸
	Vector3 size; // 座標軸方向の長さの半分。中心から面までの距離
};

/// <summary>
/// 8つの頂点で表した箱
/// </summary>
struct Box {
	Vector3 vertices[8]; // 頂点
};

/// <summary>
/// 点を含むようにAABBを広げる
/// </summary>
/// <param name="aabb">広げるAABB</param>
/// <param name="point">含める点</param>
inline void ExpandAABB(AABB& aabb, const Vector3& point) {
	aabb.min = { std::min(aabb.min.x, point.x), std::min(aabb.min.y, point.y), std::min(aabb.min.z, point.z) };
	aabb.max = { std::max(aabb.max.x, point.x), std::max(aabb.max.y, point.y), std::max(aabb.max.z, point.z) };
}
