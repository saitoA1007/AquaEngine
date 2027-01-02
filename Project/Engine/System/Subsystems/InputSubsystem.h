#pragma once
#include <memory>
#include "System/Base/EngineSubsystemBase.h"

#include "Input/Input.h"
#include "Input/InputCommand.h"

namespace GameEngine {

    /// <summary>
    /// 入力システム機能
    /// </summary>
    class InputSubsystem : public EngineSubsystemBase {
    public:
        /// <summary>
        /// コンストラクタ
        /// </summary>
        InputSubsystem();

        /// <summary>
        /// デストラクタ
        /// </summary>
        ~InputSubsystem();

        /// <summary>
        /// 入力機能と入力コマンドを作成する
        /// </summary>
        void Initialize() override;

        /// <summary>
        /// 入力の状態と入力コマンドを更新する
        /// </summary>
        void Update()     override;


        /// <summary>
        /// 入力機能を取得
        /// </summary>
        Input* GetInput()        const { return input_.get(); }

        /// <summary>
        /// 入力コマンドを取得
        /// </summary>
        InputCommand* GetInputCommand() const { return inputCommand_.get(); }

    private:
        std::unique_ptr<Input>        input_;
        std::unique_ptr<InputCommand> inputCommand_;
    };
}