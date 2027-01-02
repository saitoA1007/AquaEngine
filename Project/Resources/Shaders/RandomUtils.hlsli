#ifndef RANDOM_HLSLI
#define RANDOM_HLSLI

float Rand3dTo1d(float3 value, float3 dotDir = float3(12.9898, 78.233, 37.719))
{
    // 大きな値でも精度が落ちないようsinで小さくしてから、内積で1つの値にまとめる
    float3 smallValue = sin(value);
    float random = dot(smallValue, dotDir);
    random = frac(sin(random) * 143758.5453);
    return random;
}

float3 Rand3dTo3d(float3 value)
{
    // 成分ごとに異なる係数を使い、3つの乱数を作る
    return float3(
        Rand3dTo1d(value, float3(12.989, 78.233, 37.719)),
        Rand3dTo1d(value, float3(39.346, 11.135, 83.155)),
        Rand3dTo1d(value, float3(73.156, 52.235, 09.151))
    );
}

class RandomGenerator
{
    float3 seed;
    
    float3 Generate3d()
    {
        seed = Rand3dTo3d(seed);
        return seed;
    }
    
    float Generate1d()
    {
        // 結果を次の種に使い、呼ぶたびに違う値が出るようにする
        float result = Rand3dTo1d(seed);
        seed.x = result;
        return result;
    }  
};
#endif