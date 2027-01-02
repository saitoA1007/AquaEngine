#pragma once

/// <summary>
/// 経過時間を計測するタイマー
/// </summary>
class Timer {
public:

	/// <summary>
	/// 時間の計測を開始、停止する。停止しても経過時間は残る
	/// </summary>
	void Start();
	void Stop();

	/// <summary>
	/// 経過時間を0に戻す
	/// </summary>
	void Reset();

	/// <summary>
	/// 計測中であれば、経過時間を進める
	/// </summary>
	void Update();

public:

	/// <summary>
	/// 経過時間を秒単位で取得
	/// </summary>
	float GetTimer()const { return timer_; }

private:
	float timer_ = 0.0f;
	bool isActive_ = false;
};