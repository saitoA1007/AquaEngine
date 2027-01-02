#pragma once
#include"Math/Vector3.h"
#include"Math/Quaternion.h"

/// <summary>
/// 拡縮、回転、移動のデータ
/// </summary>
struct Transform {
	Vector3 scale;
	Vector3 rotate;
	Vector3 translate;
};

/// <summary>
/// 回転をクォータニオンで持つ、拡縮、回転、移動のデータ
/// </summary>
struct QuaternionTransform {
	Vector3 scale;
	Quaternion rotate;
	Vector3 translate;
};

/// <summary>
/// 回転をオイラー角で持つ、拡縮、回転、移動のデータ
/// </summary>
struct EulerTransform {
	Vector3 scale;
	Vector3 rotate;
	Vector3 translate;
};