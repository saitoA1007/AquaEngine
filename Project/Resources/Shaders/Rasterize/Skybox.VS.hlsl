#include"Skybox.hlsli"

struct TransformationMatrix
{
    float32_t4x4 World;
    float32_t4x4 WorldInverseTranspose;
};
ConstantBuffer<TransformationMatrix> gTransformationMatrix : register(b0);

struct Camera
{
    float32_t3 worldPosition;
    float32_t4x4 vpMatrix;
};
ConstantBuffer<Camera> gCamera : register(b1);

struct VertexShaderInput
{
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
    float4 tangent : TANGENT0;
};

VertexShaderOutput main(VertexShaderInput input)
{
    VertexShaderOutput output;
    float32_t4 worldPos = mul(input.position, gTransformationMatrix.World);
    // 深度が常に一番奥の1.0になるよう、zにwを入れる
    output.position = mul(worldPos, gCamera.vpMatrix).xyww;
    // キューブマップは中心からの向きで参照するため、頂点の位置をそのまま渡す
    output.texcoord = input.position.xyz;
    return output;
}