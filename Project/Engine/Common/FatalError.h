#pragma once
#include <string>

namespace GameEngine {

    /// <summary>
    /// 回復できないエラーで終了する。ログに書き、メッセージボックスで理由を表示してからプロセスを終了する
    /// </summary>
    /// <param name="message">エラー内容</param>
    [[noreturn]] void FatalError(const std::string& message);
}
