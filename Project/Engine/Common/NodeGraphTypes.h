#pragma once
#include <string>

namespace GameEngine {

	// ノードエディタで共通して使う型

	enum class PinType {
		kFloat,
		kFloat2,
		kFloat3,
		kFloat4,
		kTexture2D,
		kBool,
	};

	enum class PinKind {
		kInput,
		kOutput,
	};

	struct Pin {
		int id;				// id
		std::string name;	// 名前
		PinType pinType;	// ピンの型
		PinKind pinKind;	// ピンの種類
		int parentNodeId;	// 親のid
		float defaultVal[4] = { 0,0,0,1 };
	};

	struct Link {
		int id;
		int startPinId;
		int endPinId;
	};
}
