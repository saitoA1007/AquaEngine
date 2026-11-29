#include "RQCommon.hlsli"

// インスタンス番号+1とプリミティブ番号を書き込む
uint2 main(float4 position : SV_POSITION, uint primitiveID : SV_PrimitiveID) : SV_Target0
{
    return uint2(gIndices.visibilityInstance + 1, primitiveID);
}
