#pragma once

/// <summary>
/// 状態のインターフェース
/// </summary>
/// <typeparam name="UpdateArgs">Updateに渡す引数の型</typeparam>
template<class... UpdateArgs>
class IState {
public:
    virtual ~IState() = default;

    // 状態に入った時に呼ばれる
    virtual void Enter() = 0;

    // 状態にいる間、毎フレーム呼ばれる
    virtual void Update(UpdateArgs... args) = 0;

    // 状態から出る時に呼ばれる
    virtual void Exit() = 0;

protected:
    IState() = default;
    IState(const IState&) = delete;
    IState& operator=(const IState&) = delete;
};
