#include "RQCommon.hlsli"

// TLASのインスタンスをBLASと同じ頂点でラスタライズする
float4 main(uint vertexID : SV_VertexID) : SV_POSITION
{
    // 描画中のインスタンスの番号から、頂点データの参照先を取得
    uint instanceIndex = gIndices.visibilityInstance;
    BufferRef ref = GetBufferRefs()[LoadInstanceID(instanceIndex)];

    float3 localPosition = LoadVertexPosition(ref, vertexID);
    float3 worldPosition = mul(LoadObjectToWorld(instanceIndex), float4(localPosition, 1.0f));
    return mul(float4(worldPosition, 1.0f), gCamera.vpMatrix);
}
