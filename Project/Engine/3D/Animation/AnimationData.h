#pragma once
#include"Math/Vector4.h"
#include"Math/Vector3.h"
#include"Math/Vector2.h"
#include"Math/Matrix4x4.h"
#include"3D/Model/VertexData.h"

#include<vector>
#include<map>

#include <d3d12.h>

#include "Graphics/Buffers/VertexBuffer.h"
#include "Graphics/Buffers/StructuredBuffer.h"

/// <summary>
/// 1つのキーフレームのデータ
/// </summary>
template <typename tValue>
struct Keyframe {
	float time;  // キーフレームの時刻
	tValue value;  // キーフレームの値
};

using KeyframeVector3 = Keyframe<Vector3>;
using KeyframeQuaternion = Keyframe<Quaternion>;

/// <summary>
/// 1つのノードが持つ移動、回転、拡縮のキーフレーム
/// </summary>
struct NodeAnimation {
	std::vector<KeyframeVector3> translate;
	std::vector<KeyframeQuaternion> rotate;
	std::vector<KeyframeVector3> scale;
};

// アニメーションのデータの持ち方を変えた方が良いかも
// NodeAnimationの方に float durationを持たせた方がよい。そしてtimerはけしてもいいかも
/// <summary>
/// 1つのアニメーション全体のデータ
/// </summary>
struct AnimationData {
	float duration;  // アニメーション全体の尺
	float timer = 0.0f; // 使わないので後で消す
	// NodeAnimationの集合体。Node名でひらけるようにしておく
	std::map<std::string, NodeAnimation> nodeAnimations;
};

//======================================================-

// 影響を受けるJointの数
const uint32_t kNumMaxInfluence = 4;
/// <summary>
/// 1つの頂点が影響を受けるジョイントの番号と重み
/// </summary>
struct VertexInfluence {
	std::array<float, kNumMaxInfluence> weights;
	std::array<int32_t, kNumMaxInfluence> jointIndices;
};

/// <summary>
/// GPUに送る1ジョイント分のスキニング行列
/// </summary>
struct WellForGPU {
	Matrix4x4 skeletonSpaceMatrix; // 位置用
	Matrix4x4 skeletonSpaceInverseTransposeMatrix; // 法線用
};

/// <summary>
/// スキニングに使用するバインドポーズの逆行列と行列パレット
/// </summary>
struct SkinCluster {
	std::vector<Matrix4x4> inverseBindPoseMatrices;

	GameEngine::StructuredBuffer<WellForGPU> wellBuffer;
	std::span<WellForGPU> mappedPalette;
};