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
        InputSubsystem();
        ~InputSubsystem();

        void Initialize() override;
        void Update()     override;


        Input* GetInput()        const { return input_.get(); }
        InputCommand* GetInputCommand() const { return inputCommand_.get(); }

    private:
        std::unique_ptr<Input>        input_;
        std::unique_ptr<InputCommand> inputCommand_;
    };
}