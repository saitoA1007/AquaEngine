#ifndef ICE_CONSTANTS_HLSLI
#define ICE_CONSTANTS_HLSLI

// RGBでの吸収係数
#define ICE_ABSORPTION_RGB_VALUES 0.80f, 0.25f, 0.04f

// 粗さによって吸収が弱まる割合
#define ICE_ROUGHNESS_ABSORPTION_FADE 0.6f

// 氷が落とす影の濃さ
#define ICE_SHADOW_DENSITY 0.25f

// 影の中の氷にかける色
#define ICE_SHADOW_TINT float3(0.80f, 0.87f, 1.00f)

// 反射率の下限。実際の氷(ior1.31で約1.8%)ではほぼ映らないため、見た目を優先して上げている
#define ICE_MIN_REFLECTANCE 0.3f

// 氷の垂直入射での反射率
#define ICE_F0 float3(0.02f, 0.02f, 0.02f)

// 近似SSSの強さ。粗さに掛ける
#define ICE_SSS_STRENGTH 0.4f

// 内部の気泡
#define ICE_BUBBLE_DIFFUSE 0.4f                          // 拡散光の強さ
#define ICE_BUBBLE_SPECULAR_POWER 48.0f                  // ハイライトの鋭さ
#define ICE_BUBBLE_RIM_POWER 3.0f                        // 縁の光の鋭さ
#define ICE_BUBBLE_RIM_STRENGTH 0.3f                     // 縁の光の強さ
#define ICE_BUBBLE_ABSORPTION float3(0.15f, 0.05f, 0.02f) // 気泡までの吸収係数

#endif
