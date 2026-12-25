#ifndef SHARED_CONSTANTS_HLSLI
#define SHARED_CONSTANTS_HLSLI

// 頂点1個のバイト数。C++のsizeof(VertexData)と同じ
#define VERTEX_STRIDE_BYTES 52

// スキニングのスレッドグループサイズ
#define SKINNING_GROUP_SIZE 1024

// GPUパーティクルの最大数
#define GPU_PARTICLE_MAX 1024

// RayQueryのスレッドグループサイズ
#define RQ_TRACE_GROUP_SIZE 8  // 8x8
#define RQ_SHADE_GROUP_SIZE 64 // 64x1

// レイの最大の再帰数。この段数に達したヒットは背景で代用する
#define RAY_MAX_RECURSION 4

// レイの距離の範囲
#define RAY_TMIN 0.001f
#define RAY_TMAX 100000.0f

// レイのフィルタリングに使うインスタンスマスク
#define RAY_MASK_OPAQUE 0x01 // 不透明。影レイを完全に遮る
#define RAY_MASK_ICE    0x02 // 氷などの透過物。影レイを一部だけ遮る
#define RAY_MASK_ALL    0xFF // 全てのインスタンス

#endif
