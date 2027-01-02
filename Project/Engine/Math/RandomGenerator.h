#pragma once
#include <random>
#include"Math/Vector3.h"

/// <summary>
/// 乱数を生成するクラス
/// </summary>
class RandomGenerator {
public:

	/// <summary>
	/// 初期化処理(シーンで1回だけ処理)
	/// </summary>
	static void Initialize();

	// 指定した型のランダム値を取得
	template <typename T>
	static T Get(T min, T max) {
		// 整数と小数で使う分布の種類を切り替える
		if constexpr (std::is_integral_v<T>) {
			std::uniform_int_distribution<T> dist(min, max);
			return dist(sRandomEngine);
		} else if constexpr (std::is_floating_point_v<T>) {
			std::uniform_real_distribution<T> dist(min, max);
			return dist(sRandomEngine);
		} else {
			static_assert(std::is_arithmetic_v<T>, "RandomGenerator::Get は数値型のみ対応しています");
		}
	}

	static Vector3 GetVector3(float min, float max);

	/// <summary>
	/// 成分ごとに異なる範囲を指定して、Vector3のランダム値を取得
	/// </summary>
	/// <param name="min">成分ごとの最小値</param>
	/// <param name="max">成分ごとの最大値</param>
	static Vector3 GetVector3(const Vector3& min, const Vector3& max);

private:

	static std::mt19937 sRandomEngine;
};