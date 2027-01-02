#pragma once
#include "Math/Vector4.h"
#include "Math/Vector3.h"
#include "Math/Vector2.h"
#include "Math/Matrix4x4.h"
#include "Math/Transform.h"
#include "Math/Geometry.h"
#include "3D/Fracture/FractureData.h"

#include <iostream>
#include <vector>
#include <unordered_map>
#include <array>
#include <map>
#include <optional>
#include <span>

/// <summary>
/// モデルの1頂点分のデータ
/// </summary>
struct VertexData {
	Vector4 position;
	Vector2 texcoord;
	Vector3 normal;
	Vector4 tangent;
};

/// <summary>
/// モデルファイルから読み込んだマテリアルのデータ
/// </summary>
struct LoadMaterialData {
	std::string textureFilePath;
	Vector4 color = { 1.0f,1.0f,1.0f,1.0f };
	Vector3 specularColor = { 1.0f,1.0f,1.0f };
	float shininess = 0.0f;
	std::string name;
};

/// <summary>
/// モデルの階層構造を表すノード
/// </summary>
struct Node {
	QuaternionTransform transform;
	Matrix4x4 localMatrix;
	std::string name;
	std::vector<Node> children;
};

/// <summary>
/// 1つのメッシュの頂点とインデックスのデータ
/// </summary>
struct MeshData {
	std::vector<VertexData> vertices;
	std::vector<uint32_t> indices;
	std::string materialName; // 使用するマテリアル名
	std::optional<GameEngine::FractureChunkInfo> fractureInfo; // 事前分割チャンク情報
};

// ランタイムカットで作成した1個の破片
struct Fragment {
	std::vector<VertexData> vertices;
	std::vector<uint32_t> indices;
};

/// <summary>
/// ジョイントが影響を与える頂点の番号と重み
/// </summary>
struct VertexWeightData {
	float weight;
	uint32_t vertexIndex;
};

/// <summary>
/// 1つのジョイントのバインドポーズの逆行列と、影響を与える頂点の一覧
/// </summary>
struct JointWeightData {
	Matrix4x4 inverseBindPoseMatrix;
	std::vector<VertexWeightData> vertexWeights;
};

/// <summary>
/// モデルファイルから読み込んだモデル全体のデータ
/// </summary>
struct ModelData {
	std::vector<MeshData> meshes;
	std::vector<LoadMaterialData> materials;
	Node rootNode;
	std::vector<std::unordered_map<std::string, JointWeightData>> skinClusterData;
	bool isAnimation = false;
	bool isSkeleton = false;
};

/// <summary>
/// グリッド描画用の1頂点分のデータ
/// </summary>
struct GridVertexData {
	Vector4 position;
};

/// <summary>
/// 骨の関節1つ分のデータ
/// </summary>
struct Joint {
	QuaternionTransform transform; // Transform情報
	Matrix4x4 localMatrix; /// localMatrix
	Matrix4x4 skeletonSpaceMatrix; // skeletonSpaceでの変換行列
	std::string name; // 名前
	std::vector<int32_t> children; // 子JointのIndexのリスト。いなければ空
	int32_t index; // 自身のIndex
	std::optional<int32_t> parent; // 親JointのIndex。いなければnullptr
};

/// <summary>
/// 全てのジョイントをまとめた骨全体のデータ
/// </summary>
struct SkeletonData {
	int32_t root; // RootJointのIndex
	std::map<std::string, int32_t> jointMap; // Joint名とIndexとの辞書
	std::vector<Joint> joints; // 所属しているジョイント
};

/// <summary>
/// 頂点を囲むAABBを求める
/// </summary>
/// <param name="vertices">頂点</param>
/// <returns>頂点が空なら原点だけのAABB</returns>
inline AABB ComputeAABB(std::span<const VertexData> vertices) {
	AABB aabb{};
	if (vertices.empty()) { return aabb; }

	const Vector4& first = vertices.front().position;
	aabb.min = { first.x, first.y, first.z };
	aabb.max = aabb.min;
	for (const VertexData& vertex : vertices) {
		ExpandAABB(aabb, { vertex.position.x, vertex.position.y, vertex.position.z });
	}
	return aabb;
}


