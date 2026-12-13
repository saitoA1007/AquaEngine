#include "pch.h"
#include "Common/FatalError.h"
#include <cstdlib>
#include "Common/LogManager.h"
#include "Common/ConvertString.h"

void GameEngine::FatalError(const std::string& message) {
    // 原因を後から追えるようにログへ残す
    LogManager::GetInstance().Log("[Fatal] " + message);

#ifdef _DEBUG
    // デバッガが付いていれば、この場で止めて呼び出し元を確認できるようにする
    if (IsDebuggerPresent()) {
        __debugbreak();
    }
#endif

    // ロード画面などの後ろに隠れないよう最前面に出す
    const std::wstring text = ConvertString(message + "\n\n詳細は logs フォルダのログを確認してください。");
    MessageBoxW(nullptr, text.c_str(), L"AquaEngine", MB_OK | MB_ICONERROR | MB_TOPMOST | MB_SETFOREGROUND);

    // GPU が異常な状態でもデストラクタの GPU 待ちで止まらないよう、後始末をせずに終了する
    std::quick_exit(EXIT_FAILURE);
}
