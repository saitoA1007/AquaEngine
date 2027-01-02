#pragma once
#include"Math/Matrix4x4.h"
#include"Math/Vector4.h"
#include"Math/Vector3.h"
#include<cstdint>

/// <summary>
/// GPUに送るワールド行列のデータ
/// </summary>
struct TransformationMatrix {
	Matrix4x4 world;
	Matrix4x4 worldInverseTranspose;
};

/// <summary>
/// GPUに送るパーティクル1つ分のデータ
/// </summary>
struct alignas(16) ParticleForGPU {
	Matrix4x4 world;
	Vector4 color;
	uint32_t textureHandle;
	float padding[3];
};

/// <summary>
/// GPUに送るカメラのデータ
/// </summary>
struct CameraForGPU {
	Vector3 worldPosition;
	float pad;
	Matrix4x4 vpMatrix;
	Matrix4x4 mtxViewInv; // ビュー逆行列
	Matrix4x4 mtxProjInv; // プロジェクション逆行列
	Matrix4x4 viewMatrix;
	Matrix4x4 projectionMatrix;
};