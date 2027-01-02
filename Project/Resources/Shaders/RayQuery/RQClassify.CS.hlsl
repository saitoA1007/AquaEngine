#include "RQCommon.hlsli"

// レイと三角形の交差から重心座標と距離を求める
void IntersectTriangle(RayDesc ray, float3 p0, float3 p1, float3 p2, out float2 barys, out float t)
{
    // Möller-Trumbore法で、レイと三角形の交点を重心座標と距離で求める
    float3 e1 = p1 - p0;
    float3 e2 = p2 - p0;
    float3 pv = cross(ray.Direction, e2);
    float det = dot(e1, pv);

    barys = float2(1.0f / 3.0f, 1.0f / 3.0f);
    t = -1.0f;
    if (abs(det) > 1e-12f)
    {
        float invDet = 1.0f / det;
        float3 tv = ray.Origin - p0;
        float3 qv = cross(tv, e1);
        barys = float2(dot(tv, pv), dot(ray.Direction, qv)) * invDet;
        t = dot(e2, qv) * invDet;
    }

    // 三角形の内側に収める
    barys = saturate(barys);
    float sum = barys.x + barys.y;
    if (sum > 1.0f)
    {
        barys /= sum;
    }

    // 三角形を真横から見ている場合などは、収めた位置までの距離を使う
    if (t <= 0.0f)
    {
        float3 position = p0 + barys.x * e1 + barys.y * e2;
        t = max(dot(position - ray.Origin, ray.Direction), RAY_TMIN);
    }
}

[numthreads(RQ_TRACE_GROUP_SIZE, RQ_TRACE_GROUP_SIZE, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= gIndices.width || id.y >= gIndices.height)
    {
        return;
    }

    RayDesc ray = GeneratePrimaryRay(id.xy);
    uint2 visibility = GetVisibility()[id.xy];

    if (visibility.x == 0)
    {
        // 何も描かれていないピクセルはここで背景を書いて終わる
        GetOutput()[id.xy] = float4(SampleEnvironment(ray.Direction), 1.0f);
        GetDepthOutput()[id.xy] = 1.0f;
        RQHit missHit = (RQHit) 0;
        missHit.instanceID = RQ_INVALID_ID;
        GetHitBuffer()[id.y * gIndices.width + id.x] = missHit;
        return;
    }

    // 0は何も描かれていないことを表すため、番号は1を引いて使う
    uint instanceIndex = visibility.x - 1;
    uint primitiveIndex = visibility.y;
    uint instanceID = LoadInstanceID(instanceIndex);
    BufferRef ref = GetBufferRefs()[instanceID];

    // 三角形の頂点をワールド空間で求める
    float3x4 objectToWorld = LoadObjectToWorld(instanceIndex);
    float3 p[3];
    [unroll]
    for (uint i = 0; i < 3; ++i)
    {
        p[i] = mul(objectToWorld, float4(LoadVertexPosition(ref, primitiveIndex * 3 + i), 1.0f));
    }

    RQHit hit;
    hit.instanceIndex = instanceIndex;
    hit.instanceID = instanceID;
    hit.primitiveIndex = primitiveIndex;
    IntersectTriangle(ray, p[0], p[1], p[2], hit.barys, hit.t);
    // DXRのヒットグループ番号をそのままマテリアル番号として使う
    uint material = min(LoadHitGroupIndex(instanceIndex), RQ_MATERIAL_COUNT - 1);
    hit.material = material;
    hit.pad = 0;

    // ヒット情報を保存
    GetHitBuffer()[id.y * gIndices.width + id.x] = hit;

    // 深度を書き込む
    GetDepthOutput()[id.xy] = WriteDepthFromWorld(ray.Origin + ray.Direction * hit.t);

    // マテリアルのピクセルリストに追加
    RWStructuredBuffer<uint> counter = GetCounter();
    uint slot;
    InterlockedAdd(counter[material], 1, slot);
    GetPixelList()[material * GetPixelCount() + slot] = id.x | (id.y << 16);
}
