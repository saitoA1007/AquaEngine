#pragma once
#include <string>
#include "Objects/GameObject.h"
#include "3D/Model/Model.h"
#include "3D/Transform/WorldTransform.h"
#include "3D/Material/IceMaterial.h"
#include "3D/Melt/IceSdfVolume.h"
#include "3D/Melt/MeltingIceMesh.h"

namespace GameEngine {

	/// <summary>
	/// SDFで形を持ち、溶けて角が丸くなりながら小さくなっていく氷
	/// </summary>
	class MeltingIceObject : public GameObject {
	public:
		/// <summary>
		/// モデルの全メッシュからSDFを作る
		/// </summary>
		/// <param name="name">名前</param>
		/// <param name="model">閉じた形のモデル</param>
		/// <param name="resolution">SDFの格子の細かさ。一番長い辺を何セルに分けるか</param>
		MeltingIceObject(const std::string& name, Model* model, uint32_t resolution = 48);
		~MeltingIceObject() = default;

		/// <summary>
		/// ワールド行列を更新する
		/// </summary>
		void Initialize() override;

		/// <summary>
		/// 溶ける進行を進め、形が変わる時はメッシュを作り直す
		/// </summary>
		void Update() override;

		/// <summary>
		/// 作り直した形をGPUへ反映し、レイトレの描画を登録する
		/// </summary>
		void Draw() override;

	public:

		/// <summary>
		/// 溶け始める。今の溶けた割合から続けて溶けていく
		/// </summary>
		/// <param name="duration">溶け始めから溶けきるまでの秒数</param>
		void StartMelt(float duration);

		// 溶けるのを止める。溶けた割合はそのまま残る
		void StopMelt() { isMelting_ = false; }

		// 溶ける前の形に戻す
		void ResetMelt();

		// 溶けた割合を直接設定する
		void SetMeltAmount(float amount);

		/// <summary>
		/// 溶けた割合を0~1の範囲で取得
		/// </summary>
		float GetMeltAmount() const { return meltAmount_; }

		/// <summary>
		/// 溶けている途中か
		/// </summary>
		/// <returns>溶けている途中ならtrue</returns>
		bool IsMelting() const { return isMelting_; }

		/// <summary>
		/// 溶けきったか
		/// </summary>
		/// <returns>溶けきっていればtrue</returns>
		bool IsMelted() const { return meltAmount_ >= 1.0f; }

		// 溶け方を変えたら呼ぶ。SDFの点ごとの溶ける速さを作り直す
		void ApplyMeltShape();

		// 今の三角形の数
		uint32_t GetTriangleCount() const { return mesh_.GetTriangleCount(); }

		// SDFの格子の点の数
		uint32_t GetSdfCellCount() const { return volume_.GetCellCount(); }

		// 作成時にSDFを作るのにかかった時間(ミリ秒)
		float GetBakeMilliseconds() const { return bakeMilliseconds_; }

		// 最後にメッシュを作り直すのにかかった時間(ミリ秒)
		float GetExtractMilliseconds() const { return extractMilliseconds_; }

	public:

		// ワールド行列
		WorldTransform worldTransform_;

		// 氷のマテリアル
		IceMaterial iceMaterial_;

		// 溶け方の偏り
		IceSdfVolume::MeltShape meltShape_;

		// 底面が溶けて浮かないよう、元の底面の高さへ下ろすか
		bool keepOnGround_ = true;

		// 溶ける途中で1秒間にメッシュを作り直す回数
		static constexpr float kRebuildFps = 30.0f;
		// メッシュを作り直す間隔。溶ける途中は毎フレーム作り直さず、この間隔で作り直す
		float rebuildInterval_ = 1.0f / kRebuildFps;

		std::string name_;

		// 元の形のSDF
		IceSdfVolume volume_;
		// 溶けた形のメッシュ
		MeltingIceMesh mesh_;

		// 溶けた割合
		float meltAmount_ = 0.0f;
		// 溶けている途中か
		bool isMelting_ = false;
		// 溶け始めから溶けきるまでの秒数
		float meltDuration_ = 8.0f;
		// 水の流れを動かすための経過時間
		float meltTime_ = 0.0f;

		// メッシュにした時の溶けた割合。負ならまだ作っていない
		float builtAmount_ = -1.0f;
		// 前にメッシュを作り直してからの時間
		float rebuildTimer_ = 0.0f;

		// 計測
		float bakeMilliseconds_ = 0.0f;
		float extractMilliseconds_ = 0.0f;

	private:

		// 今の溶けた割合でメッシュを作り直す
		void RebuildMesh();
	};
}
