#pragma once
#include "Effects/ParticleSystem/ParticleModules.h"

namespace GameEngine {

	// 前方宣言
	class TextureManager;

	// テクスチャ
	class TextureModule : public ParticleModuleBase {
	public:
		~TextureModule() = default;

		/// <summary>
		/// テクスチャのパラメータを登録、解除する
		/// </summary>
		/// <param name="param">パラメータの登録先</param>
		void Register(DebugParameter* param) override {
			int index = 1;
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->Register("Texture", textureData_, index++, subGroup);
		}

		void Remove(DebugParameter* param) override {
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->RemoveItem("Texture", subGroup);
		}

		/// <summary>
		/// 生成時に使用するテクスチャを設定する
		/// </summary>
		/// <param name="particleData">対象のパーティクル</param>
		void Create(ParticleData& particleData) override {
			// テクスチャを設定
			particleData.textureHandle = textureData_.handle;
		}

		// 名前からテクスチャハンドルを取得
		void SetTexture(TextureManager* textureManager);

	private:
		TextureData textureData_;
	};

	// 速度の生成
	class VelocityEmitModule : public ParticleModuleBase {
	public:
		~VelocityEmitModule() = default;

		/// <summary>
		/// 初速のパラメータを登録、解除する
		/// </summary>
		/// <param name="param">パラメータの登録先</param>
		void Register(DebugParameter* param) override {
			int index = 1;
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->Register("RangeVelocity", velocityRange_, index++, subGroup);
		}

		void Remove(DebugParameter* param) override {
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->RemoveItem("RangeVelocity", subGroup);
		}

		/// <summary>
		/// 生成時の速度を範囲内からランダムに決める
		/// </summary>
		/// <param name="particleData">対象のパーティクル</param>
		void Create(ParticleData& particleData) override;

	private:
		Range3 velocityRange_;
	};

	// 方向を指定した速度の生成
	class DirectionEmitModule : public ParticleModuleBase {
	public:
		~DirectionEmitModule() = default;

		/// <summary>
		/// 発生方向のパラメータを登録、解除する
		/// </summary>
		/// <param name="param">パラメータの登録先</param>
		void Register(DebugParameter* param) override {
			int index = 1;
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->Register("Direction", direction_, index++, subGroup);
			param->Register("MinSpeed", minSpeed_, index++, subGroup);
			param->Register("MaxSpeed", maxSpeed_, index++, subGroup);
			param->Register("SpreadAngle", spreadAngle_, index++, subGroup);
		}

		void Remove(DebugParameter* param) override {
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->RemoveItem("Direction", subGroup);
			param->RemoveItem("MinSpeed", subGroup);
			param->RemoveItem("MaxSpeed", subGroup);
			param->RemoveItem("SpreadAngle", subGroup);
		}

		/// <summary>
		/// 基準方向から広がり角度の範囲で、生成時の移動方向をランダムに決める
		/// </summary>
		/// <param name="particleData">対象のパーティクル</param>
		void Create(ParticleData& particleData) override;

		// 外部から基準方向を設定する
		void SetDirection(const Vector3& direction) { direction_ = direction; }

	private:
		// 基準となる方向
		Vector3 direction_ = { 0.0f, 0.0f, 1.0f };
		// 速さの範囲
		float minSpeed_ = 1.0f;
		float maxSpeed_ = 1.0f;
		// 基準方向からのばらつき角度
		float spreadAngle_ = 0.0f;
	};

	// 回転の生成
	class RotateEmitModule : public ParticleModuleBase {
	public:
		~RotateEmitModule() = default;

		/// <summary>
		/// 回転のパラメータを登録、解除する
		/// </summary>
		/// <param name="param">パラメータの登録先</param>
		void Register(DebugParameter* param) override {
			int index = 1;
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->Register("RangeRotate", rotateRange_, index++, subGroup);
		}

		void Remove(DebugParameter* param) override {
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->RemoveItem("RangeRotate", subGroup);
		}

		/// <summary>
		/// 生成時の回転を範囲内からランダムに決める
		/// </summary>
		/// <param name="particleData">対象のパーティクル</param>
		void Create(ParticleData& particleData) override;

	private:
		Range3 rotateRange_;
	};

	// サイズの生成
	class ScaleEmitModule : public ParticleModuleBase {
	public:
		~ScaleEmitModule() = default;

		/// <summary>
		/// 大きさのパラメータを登録、解除する
		/// </summary>
		/// <param name="param">パラメータの登録先</param>
		void Register(DebugParameter* param) override {
			int index = 1;
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->Register("SeparateAxes", separateAxes_, index++, subGroup);
			param->Register("RangeScale", scaleRange_, index++, subGroup);
		}

		void Remove(DebugParameter* param) override {
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->RemoveItem("SeparateAxes", subGroup);
			param->RemoveItem("RangeScale", subGroup);
		}

		/// <summary>
		/// 生成時の大きさを範囲内からランダムに決める
		/// </summary>
		/// <param name="particleData">対象のパーティクル</param>
		void Create(ParticleData& particleData) override;

	private:
		Range3 scaleRange_;
		bool separateAxes_ = false;
	};

	// 回転速度
	class RotateVelocityEmitModule : public ParticleModuleBase {
	public:
		~RotateVelocityEmitModule() = default;

		/// <summary>
		/// 回転速度のパラメータを登録、解除する
		/// </summary>
		/// <param name="param">パラメータの登録先</param>
		void Register(DebugParameter* param) override {
			int index = 1;
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->Register("RangeRotateVelocity", velocityRange_, index++, subGroup);
		}

		void Remove(DebugParameter* param) override {
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->RemoveItem("RangeRotateVelocity", subGroup);
		}

		/// <summary>
		/// 生成時の回転速度を範囲内からランダムに決める
		/// </summary>
		/// <param name="particleData">対象のパーティクル</param>
		void Create(ParticleData& particleData) override;

	private:
		Range3 velocityRange_;
	};

	// 発射形状
	class ShapeEmitModule : public ParticleModuleBase {
	public:
		/// <summary>
		/// 発生形状のパラメータを登録、解除する
		/// </summary>
		/// <param name="param">パラメータの登録先</param>
		void Register(DebugParameter* param) override {
			int index = 1;
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->Register("Shape", emitterShape_, index++, subGroup);
		}

		void Remove(DebugParameter* param) override {
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->RemoveItem("Shape", subGroup);
		}

		/// <summary>
		/// 発生形状の中から、生成時の位置をランダムに決める
		/// </summary>
		/// <param name="particleData">対象のパーティクル</param>
		void Create(ParticleData& particleData) override;

		/// <summary>
		/// 外部から発生形状の半径を設定する
		/// </summary>
		/// <param name="radius">半径</param>
		void SetRadius(float radius) {
			emitterShape_.radius = radius;
		}

	private:
		// 形状
		EmitterShape emitterShape_;
	};

	// 色
	class ColorEmitModule : public ParticleModuleBase {
	public:
		~ColorEmitModule() = default;

		/// <summary>
		/// 色のパラメータを登録、解除する
		/// </summary>
		/// <param name="param">パラメータの登録先</param>
		void Register(DebugParameter* param) override {
			int index = 1;
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->Register("MinColor", minColor_, index++, subGroup);
			param->Register("MaxColor", maxColor_, index++, subGroup);
		}

		void Remove(DebugParameter* param) override {
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->RemoveItem("MinColor", subGroup);
			param->RemoveItem("MaxColor", subGroup);
		}

		/// <summary>
		/// 生成時の色を、HSVの範囲内からランダムに決める
		/// </summary>
		/// <param name="particleData">対象のパーティクル</param>
		void Create(ParticleData& particleData) override;

	private:
		Vector4 minColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
		Vector4 maxColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	};

	// 生存時間の生成
	class LifeTimeEmitModule : public ParticleModuleBase {
	public:
		~LifeTimeEmitModule() = default;

		/// <summary>
		/// 生存時間のパラメータを登録、解除する
		/// </summary>
		/// <param name="param">パラメータの登録先</param>
		void Register(DebugParameter* param) override {
			int index = 1;
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->Register("MinLifeTime", minLifeTime_, index++, subGroup);
			param->Register("MaxLifeTime", maxLifeTime_, index++, subGroup);
		}

		void Remove(DebugParameter* param) override {
			std::string subGroup = GetGroupName() + "/" + GetMainSubGroupName();
			param->RemoveItem("MinLifeTime", subGroup);
			param->RemoveItem("MaxLifeTime", subGroup);
		}

		/// <summary>
		/// 生存時間を範囲内からランダムに決める
		/// </summary>
		/// <param name="particleData">対象のパーティクル</param>
		void Create(ParticleData& particleData) override;

		// 外部から生存時間の範囲を設定する
		void SetLifeTime(float minLifeTime, float maxLifeTime) {
			minLifeTime_ = minLifeTime;
			maxLifeTime_ = maxLifeTime;
		}

	private:
		// 生存時間の範囲
		float minLifeTime_ = 1.0f;
		float maxLifeTime_ = 1.0f;
	};
}