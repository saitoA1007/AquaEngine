#pragma once

namespace GameEngine {

	/// <summary>
	/// 氷の光の吸収の設定
	/// </summary>
	struct IceAbsorptionSettings {
		float strength = 1.0f; // 吸収係数の倍率。0で吸収しない
	};
}
