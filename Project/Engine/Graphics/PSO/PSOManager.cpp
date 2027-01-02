#include "pch.h"
#include "Graphics/PSO/PSOManager.h"
#include "Common/LogManager.h"
#include <cassert>
#include "Graphics/Raytracing/RayQueryPipeline.h"

using namespace GameEngine;

void PSOManager::Initialize(ID3D12Device* device, DXC* dxc) {
	LogManager::GetInstance().Log("Initialize PSOManager Start");
	device_ = device;
	dxc_ = dxc;
	// ラスタライザの全パターン生成
	rasterizerBuiler_.Initialize();
	// ブレンドモードの全パターン生成
	blendBuilder_.Initialize();
	// シェーダーコンパイラの初期唖k
	shaderCompiler_.Initialize(dxc);
	LogManager::GetInstance().Log("Initialize PSOManager End");
}

void PSOManager::RegisterPSO(const std::string& name, const CreatePSOData& psoData) {

	// 既に登録されていたら飛ばす
	if (psoList_.find(name) != psoList_.end()) {
		return;
	}

	CreatePSO(name,psoData);

	LogManager::GetInstance().Log("PSO registerd name : " + name);
}

void PSOManager::RegisterPSO(const std::string& name, const CreatePSOData& psoData, RootSignatureBuilder* rootSignature, InputLayoutBuilder* inputLayout) {

    // 既に登録されていたら飛ばす
    if (psoList_.find(name) != psoList_.end()) {
        return;
    }

    // シェーダーをコンパイル
    Microsoft::WRL::ComPtr<IDxcBlob> vsBlob;
    Microsoft::WRL::ComPtr<IDxcBlob> psBlob;
    if (!CompileGraphicsShaders(name, psoData, vsBlob, psBlob)) { return; }

    // ルートシグネチャが登録されていなければ生成する
    RegisterRootSignature(psoData.rootSigName, *rootSignature);

    // DepthStencilStateの設定
     // DepthStencilStateの設定
    D3D12_DEPTH_STENCIL_DESC depthStencilDesc{};
    if (psoData.isDepthEnable) {
        depthStencilDesc.DepthEnable = true;
        depthStencilDesc.DepthWriteMask = psoData.depthMask;
        depthStencilDesc.DepthFunc = psoData.depthFunc;
    } else {
        depthStencilDesc.DepthEnable = false;
    }

    // PSO設定
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
    psoDesc.pRootSignature = rootSignatureList_[psoData.rootSigName].rootSignature.Get();
    psoDesc.InputLayout = inputLayout->GetInputLayoutDesc();
    psoDesc.RasterizerState = rasterizerBuiler_.GetRasterizerDesc(psoData.drawMode);
    psoDesc.BlendState = blendBuilder_.CreateBlendDesc(psoData.blendMode);
    psoDesc.VS = { vsBlob->GetBufferPointer(), vsBlob->GetBufferSize() };
    psoDesc.PS = { psBlob->GetBufferPointer(), psBlob->GetBufferSize() };
    psoDesc.DepthStencilState = depthStencilDesc;
    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.NumRenderTargets = psoData.numRenderTargets;
    for (uint32_t i = 0; i < psoData.numRenderTargets; ++i) {
        psoDesc.RTVFormats[i] = psoData.rtvFormats[i];
    }
    psoDesc.PrimitiveTopologyType = psoData.primitiveType;
    psoDesc.SampleDesc.Count = 1;
    psoDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

    // PSOを生成して登録
    CreateAndRegisterGraphicsPso(name, psoData.rootSigName, psoDesc);

    LogManager::GetInstance().Log("PSO registerd name : " + name);
}

void PSOManager::RegisterMaterialPSO(const std::string& hlslSource, const std::wstring& materialName) {

    // シェーダーをコンパイル
    shaderCompiler_.CompileMaterialHlsl(hlslSource, materialName);

}

void PSOManager::RegisterComputePSO(const std::string& name, const CreatePSOData& psoData, RootSignatureBuilder* rootSignature) {

    // 既に登録されていたら飛ばす
    if (psoList_.find(name) != psoList_.end()) {
        return;
    }

    // シェーダーをコンパイル
    LogManager::GetInstance().Log("Compiling compute shader");
    Microsoft::WRL::ComPtr<IDxcBlob> csBlob = shaderCompiler_.CompileShader(ShaderCompiler::Type::kCS, psoData.csPath);

    if (!csBlob) {
        LogManager::GetInstance().Log("Shader compilation failed for: " + name);
        return;
    }

    // ルートシグネチャが登録されていなければ生成する
    RegisterRootSignature(psoData.rootSigName, *rootSignature);

    // コンピュートパイプラインを設定
    D3D12_COMPUTE_PIPELINE_STATE_DESC computePipelineStateDesc{};
    computePipelineStateDesc.CS = {
        .pShaderBytecode = csBlob->GetBufferPointer(),
        .BytecodeLength = csBlob->GetBufferSize(),
    };
    computePipelineStateDesc.pRootSignature = rootSignatureList_[psoData.rootSigName].rootSignature.Get();

    // PSOを生成して登録
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState;
    HRESULT hr = device_->CreateComputePipelineState(&computePipelineStateDesc, IID_PPV_ARGS(&pipelineState));
    assert(SUCCEEDED(hr));
    StorePso(name, psoData.rootSigName, pipelineState);

    LogManager::GetInstance().Log("PSO registerd name : " + name);
}

void PSOManager::RegisterShadowMapPSO(const std::string& name, const CreatePSOData& psoData, RootSignatureBuilder* rootSignature, InputLayoutBuilder* inputLayout) {
    // 既に登録されていたら飛ばす
    if (psoList_.find(name) != psoList_.end()) {
        return;
    }

    // シェーダーをコンパイル
    LogManager::GetInstance().Log("Compiling vertex shader");
    Microsoft::WRL::ComPtr<IDxcBlob> vsBlob = shaderCompiler_.CompileShader(ShaderCompiler::Type::kVS, psoData.vsPath);

    if (!vsBlob) {
        LogManager::GetInstance().Log("Shader compilation failed for: " + name);
        return;
    }

    // ルートシグネチャが登録されていなければ生成する
    RegisterRootSignature(psoData.rootSigName, *rootSignature);

    // DepthStencilStateの設定
    D3D12_DEPTH_STENCIL_DESC depthStencilDesc{};
    depthStencilDesc.DepthEnable = true;
    depthStencilDesc.DepthWriteMask = psoData.depthMask;
    depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;

    // かリングを設定
    D3D12_RASTERIZER_DESC rast{};
    rast.FillMode = D3D12_FILL_MODE_SOLID;
    rast.CullMode = D3D12_CULL_MODE_BACK;
    // シャドウアクネ対策
    rast.DepthBias = 1000;
    rast.SlopeScaledDepthBias = 1.0f;
    rast.DepthBiasClamp = 0.0f;

    // PSO設定
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
    psoDesc.pRootSignature = rootSignatureList_[psoData.rootSigName].rootSignature.Get();
    psoDesc.InputLayout = inputLayout->GetInputLayoutDesc();
    psoDesc.RasterizerState = rast;
    psoDesc.BlendState = blendBuilder_.GetBlendDesc(psoData.blendMode[0]);
    psoDesc.VS = { vsBlob->GetBufferPointer(), vsBlob->GetBufferSize() };
    // 深度だけを書き込むため、ピクセルシェーダーと描画先は使わない
    psoDesc.PS = { nullptr,0 };
    psoDesc.DepthStencilState = depthStencilDesc;
    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.NumRenderTargets = 0;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_UNKNOWN;
    psoDesc.PrimitiveTopologyType = psoData.primitiveType;
    psoDesc.SampleDesc.Count = 1;
    psoDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

    // PSOを生成して登録
    CreateAndRegisterGraphicsPso(name, psoData.rootSigName, psoDesc);

    LogManager::GetInstance().Log("PSO registerd name : " + name);
}

void PSOManager::LoadFromJson(const std::string& fileName) {

	// 読み込みJSONファイルのフルパスを合成する
	std::string filePath = kDirectoryPath + fileName + ".json";
	// 読み込み用ファイルストリーム
	std::ifstream ifs;
	// ファイルを読み込み用に開く
	ifs.open(filePath);

	// ファイルオープン失敗
	if (ifs.fail()) {
		std::string message = "Failed open data file for load.";
		MessageBoxA(nullptr, message.c_str(), "PSOManager", 0);
		assert(0);
	}

    json root;

    // json文字列からjsonのデータ構造に展開
    ifs >> root;
    // ファイルを閉じる
    ifs.close();

	LogManager::GetInstance().Log("PSO registerd name : " + fileName);
}

void PSOManager::CreatePSO(const std::string& psoName, const CreatePSOData& psoData) {
	LogManager::GetInstance().Log("PSO create start : " + psoName);

    // シェーダーをコンパイル
    Microsoft::WRL::ComPtr<IDxcBlob> vsBlob;
    Microsoft::WRL::ComPtr<IDxcBlob> psBlob;
    if (!CompileGraphicsShaders(psoName, psoData, vsBlob, psBlob)) { return; }

    // ルートシグネチャが登録されていなければ生成する
    // RootSignatureの生成
    RootSignatureBuilder rootSigBuilder;
    if (rootSignatureList_.find(psoData.rootSigName) == rootSignatureList_.end()) {
        rootSigBuilder.Initialize(device_);
        rootSigBuilder.CreateRootSignatureFromReflection(dxc_->GetIDxcUtils(), vsBlob.Get(), psBlob.Get());
        RegisterRootSignature(psoData.rootSigName, rootSigBuilder);
    }

    // InputLayoutの生成
    InputLayoutBuilder inputLayoutBuilder;
    inputLayoutBuilder.CreateInputLayoutFromReflection(dxc_->GetIDxcUtils(), vsBlob.Get());
    D3D12_INPUT_LAYOUT_DESC inputLayoutDesc = inputLayoutBuilder.GetInputLayoutDesc();

    // DepthStencilStateの設定
    D3D12_DEPTH_STENCIL_DESC depthStencilDesc{};
    if (psoData.isDepthEnable) {
        depthStencilDesc.DepthEnable = true;
        depthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
        depthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;
    } else {
        depthStencilDesc.DepthEnable = false;
    }

    // PSOの設定
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
    // InputLayout
    psoDesc.InputLayout = inputLayoutDesc;
    // RootSignature
    psoDesc.pRootSignature = rootSignatureList_[psoData.rootSigName].rootSignature.Get();
    // シェーダー
    psoDesc.VS = { vsBlob->GetBufferPointer(), vsBlob->GetBufferSize() };
    psoDesc.PS = { psBlob->GetBufferPointer(), psBlob->GetBufferSize() };
    // BlendState
    psoDesc.BlendState = blendBuilder_.GetBlendDesc(psoData.blendMode[0]);
    // RasterizerState
    psoDesc.RasterizerState = rasterizerBuiler_.GetRasterizerDesc(psoData.drawMode);
    // DepthStencilState
    psoDesc.DepthStencilState = depthStencilDesc;
    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.NumRenderTargets = 1;
    psoDesc.RTVFormats[0] = kSceneColorFormat;
    psoDesc.SampleDesc.Count = 1;
    psoDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;
    // 描画タイプ
    psoDesc.PrimitiveTopologyType = psoData.primitiveType;

    // PSOを生成して登録
    CreateAndRegisterGraphicsPso(psoName, psoData.rootSigName, psoDesc);

    LogManager::GetInstance().Log("PSO create end : " + psoName);
}

void PSOManager::RegisterRootSignature(const std::string& rootSigName, const RootSignatureBuilder& builder) {
    // 既に登録されていたら飛ばす
    if (rootSignatureList_.find(rootSigName) != rootSignatureList_.end()) {
        return;
    }

    RootSignatureData rootSignatureData;
    rootSignatureData.rootSignature = builder.GetRootSignature();
    rootSignatureData.parameterTypes = builder.GetParameterTypes();
    // RootSignatureを保存
    rootSignatureList_[rootSigName] = rootSignatureData;
}

bool PSOManager::CompileGraphicsShaders(const std::string& psoName, const CreatePSOData& psoData,
    Microsoft::WRL::ComPtr<IDxcBlob>& vsBlob, Microsoft::WRL::ComPtr<IDxcBlob>& psBlob) {
    LogManager::GetInstance().Log("Compiling vertex shader");
    vsBlob = shaderCompiler_.CompileShader(ShaderCompiler::Type::kVS, psoData.vsPath);

    LogManager::GetInstance().Log("Compiling pixel shader");
    psBlob = shaderCompiler_.CompileShader(ShaderCompiler::Type::kPS, psoData.psPath);

    if (!vsBlob || !psBlob) {
        LogManager::GetInstance().Log("Shader compilation failed for: " + psoName);
        return false;
    }
    return true;
}

void PSOManager::CreateAndRegisterGraphicsPso(const std::string& psoName, const std::string& rootSigName, const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc) {
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineState;
    HRESULT hr = device_->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pipelineState));
    assert(SUCCEEDED(hr));
    StorePso(psoName, rootSigName, pipelineState);
}

void PSOManager::StorePso(const std::string& psoName, const std::string& rootSigName, const Microsoft::WRL::ComPtr<ID3D12PipelineState>& pipelineState) {
    PSOData pso;
    pso.pipelineState = pipelineState;
    // リンクするルートシグネチャを保存
    pso.rootSigName = rootSigName;
    // PSOを保存
    psoList_[psoName] = pso;
}

ID3D12RootSignature* PSOManager::GetRootSignature(const std::string& name) {
	auto it = rootSignatureList_.find(name);
	if (it != rootSignatureList_.end()) {
		return it->second.rootSignature.Get();
	}

	LogManager::GetInstance().Log("RootSignature not found: " + name);
	assert(0);
	return nullptr;
}

ID3D12PipelineState* PSOManager::GetPSO(const std::string& name) {
	auto it = psoList_.find(name);
	if (it != psoList_.end()) {
		return it->second.pipelineState.Get();
	}

	LogManager::GetInstance().Log("PSO not found: " + name);
	assert(0);
	return nullptr;
}

DrawPsoData PSOManager::GetDrawPsoData(const std::string& psoName) const {

    auto pso = psoList_.find(psoName);
    if (pso == psoList_.end()) {
        assert(0);
    }

    auto root = rootSignatureList_.find(pso->second.rootSigName);
    if (root == rootSignatureList_.end()) {
        assert(0);
    }

    DrawPsoData drawData;
    drawData.rootSignature = root->second.rootSignature.Get();
    drawData.graphicsPipelineState = pso->second.pipelineState.Get();
    return drawData;
}

void PSOManager::RegisterCommandSignature(const std::string& name, ID3D12CommandSignature* commandSignature) {
    // 既に登録されていたら飛ばす
    if (commandSignatureList_.find(name) != commandSignatureList_.end()) {
        return;
    }
    commandSignatureList_[name] = commandSignature;
    LogManager::GetInstance().Log("CommandSignature registered name : " + name);
}

ID3D12CommandSignature* PSOManager::GetCommandSignature(const std::string& name) {
    auto it = commandSignatureList_.find(name);
    if (it != commandSignatureList_.end()) {
        return it->second.Get();
    }

    LogManager::GetInstance().Log("CommandSignature not found: " + name);
    assert(0);
    return nullptr;
}

void PSOManager::DefaultLoadPSO() {

    LogManager::GetInstance().Log("Loading default PSOs");

    // デフォルトの3Dオブジェクト用PSO
    CreatePSOData default3D;
    default3D.rootSigName = "Default3D";
    default3D.vsPath = L"Resources/Shaders/Rasterize/Object3d.VS.hlsl";
    default3D.psPath = L"Resources/Shaders/Rasterize/Object3d.PS.hlsl";
    default3D.drawMode = DrawModel::kNone;
    default3D.blendMode = { BlendMode::kBlendModeNormalAndSaveObjectAlpha };
    default3D.isDepthEnable = true;
    RootSignatureBuilder rootSigBuilder;
    rootSigBuilder.Initialize(device_);
    rootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_PIXEL);
    rootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);
    rootSigBuilder.AddSRVDescriptorTable(0, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount), 0, D3D12_SHADER_VISIBILITY_PIXEL);
    rootSigBuilder.AddCBVParameter(1, D3D12_SHADER_VISIBILITY_ALL);
    rootSigBuilder.AddCBVParameter(2, D3D12_SHADER_VISIBILITY_PIXEL);
    rootSigBuilder.AddSRVDescriptorTable(1, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount), 1, D3D12_SHADER_VISIBILITY_PIXEL);
    rootSigBuilder.AddSRVDescriptorTable(2, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount) + static_cast<uint32_t>(SrvHeapTypeCount::kSystemMaxCount),2, D3D12_SHADER_VISIBILITY_PIXEL);
    rootSigBuilder.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
    rootSigBuilder.AddSampler(1, D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_BORDER, D3D12_SHADER_VISIBILITY_PIXEL, D3D12_COMPARISON_FUNC_LESS_EQUAL);
    rootSigBuilder.CreateRootSignature();
    InputLayoutBuilder inputLayoutBuilder;
    inputLayoutBuilder.CreateDefaultObjElement();
    RegisterPSO("Default3D", default3D, &rootSigBuilder, &inputLayoutBuilder);

    // 加算合成用PSO
    default3D.blendMode = { BlendMode::kBlendModeAddAndSaveObjectAlpha };
    RegisterPSO("Additive3D", default3D, &rootSigBuilder, &inputLayoutBuilder);

    // デフォルトのスプライト用PSO
    CreatePSOData defaultSprite;
    defaultSprite.rootSigName = "Default2D";
    defaultSprite.vsPath = L"Resources/Shaders/Rasterize/Sprite.VS.hlsl";
    defaultSprite.psPath = L"Resources/Shaders/Rasterize/Sprite.PS.hlsl";
    defaultSprite.drawMode = DrawModel::kNone;
    defaultSprite.blendMode = { BlendMode::kBlendModeNormalAndSaveObjectAlpha };
    defaultSprite.isDepthEnable = false;
    RootSignatureBuilder spriteRoot;
    spriteRoot.Initialize(device_);
    spriteRoot.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_ALL);
    spriteRoot.AddSRVDescriptorTable(0, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount), 0, D3D12_SHADER_VISIBILITY_PIXEL);
    spriteRoot.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
    spriteRoot.CreateRootSignature();
    InputLayoutBuilder spriteInput;
    spriteInput.CreateDefaultSpriteElement();
    RegisterPSO("DefaultSprite", defaultSprite,&spriteRoot,&spriteInput);
    defaultSprite.blendMode = { BlendMode::kBlendModeAdd };
    RegisterPSO("AdditiveSprite", defaultSprite, &spriteRoot,&spriteInput);

    // インスタンシング描画用PSO
    CreatePSOData instancing3D;
    instancing3D.rootSigName = "Instancing3D";
    instancing3D.vsPath = L"Resources/Shaders/Rasterize/Particle.VS.hlsl";
    instancing3D.psPath = L"Resources/Shaders/Rasterize/Particle.PS.hlsl";
    instancing3D.drawMode = DrawModel::kFillFront;
    instancing3D.blendMode = { BlendMode::kBlendModeNormalAndSaveObjectAlpha };
    instancing3D.isDepthEnable = true;
    RootSignatureBuilder instancingRootSigBuilder;
    instancingRootSigBuilder.Initialize(device_);
    instancingRootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_PIXEL);
    instancingRootSigBuilder.AddSRVDescriptorTable(0, 1,0, D3D12_SHADER_VISIBILITY_VERTEX);
    instancingRootSigBuilder.AddSRVDescriptorTable(0, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount),0, D3D12_SHADER_VISIBILITY_PIXEL);
    instancingRootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);
    instancingRootSigBuilder.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
    instancingRootSigBuilder.CreateRootSignature();
    RegisterPSO("Instancing3D", instancing3D, &instancingRootSigBuilder, &inputLayoutBuilder);

    // インスタンシング描画の加算合成用PSO
    instancing3D.drawMode = DrawModel::kNone;
    instancing3D.blendMode = { BlendMode::kBlendModeAddAndSaveObjectAlpha };
    instancing3D.depthMask = D3D12_DEPTH_WRITE_MASK::D3D12_DEPTH_WRITE_MASK_ZERO; // 書き込みだけ無効化
    RegisterPSO("AdditiveInstancing3D", instancing3D, &instancingRootSigBuilder, &inputLayoutBuilder);

    // テキスト描画用PSO
    CreatePSOData text;
    text.rootSigName = "Text";
    text.vsPath = L"Resources/Shaders/Rasterize/Text.VS.hlsl";
    text.psPath = L"Resources/Shaders/Rasterize/Text.PS.hlsl";
    text.drawMode = DrawModel::kNone;
    text.blendMode = { BlendMode::kBlendModeNormalAndSaveObjectAlpha };
    text.isDepthEnable = false;
    RootSignatureBuilder textRootSigBuilder;
    textRootSigBuilder.Initialize(device_);
    textRootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_ALL); // テキストの定数
    textRootSigBuilder.AddSRVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_VERTEX); // 文字データ
    textRootSigBuilder.AddSRVDescriptorTable(0, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount), 0, D3D12_SHADER_VISIBILITY_PIXEL); // フォントアトラス
    textRootSigBuilder.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_SHADER_VISIBILITY_PIXEL);
    textRootSigBuilder.CreateRootSignature();
    // 頂点はVSで生成するので入力は無し
    InputLayoutBuilder textInput;
    textInput.CreateNone();
    RegisterPSO("Text", text, &textRootSigBuilder, &textInput);

    // グリッド描画用のPSO
    CreatePSOData grid;
    grid.rootSigName = "Grid";
    grid.vsPath = L"Resources/Shaders/Rasterize/Grid.VS.hlsl";
    grid.psPath = L"Resources/Shaders/Rasterize/Grid.PS.hlsl";
    grid.drawMode = DrawModel::kNone;
    grid.blendMode = { BlendMode::kBlendModeNormalAndSaveObjectAlpha };
    grid.isDepthEnable = true;
    RootSignatureBuilder gridRootSigBuilder;
    gridRootSigBuilder.Initialize(device_);
    gridRootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);
    gridRootSigBuilder.AddCBVParameter(1, D3D12_SHADER_VISIBILITY_ALL);
    gridRootSigBuilder.CreateRootSignature();
    InputLayoutBuilder gridInputLayoutBuilder;
    gridInputLayoutBuilder.CreateDefaultObjElement();
    RegisterPSO("Grid", grid, &gridRootSigBuilder, &gridInputLayoutBuilder);

    // デバックライン描画用のPSO
    CreatePSOData line;
    line.rootSigName = "Line";
    line.vsPath = L"Resources/Shaders/Rasterize/Primitive.VS.hlsl";
    line.psPath = L"Resources/Shaders/Rasterize/Primitive.PS.hlsl";
    line.drawMode = DrawModel::kNone;
    line.blendMode = { BlendMode::kBlendModeNormalAndSaveObjectAlpha };
    line.isDepthEnable = true;
    line.primitiveType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
    RootSignatureBuilder lineRootSigBuilder;
    lineRootSigBuilder.Initialize(device_);
    lineRootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);
    lineRootSigBuilder.CreateRootSignature();
    InputLayoutBuilder lineInputLayoutBuilder;
    lineInputLayoutBuilder.CreateDefaultLineElement();
    RegisterPSO("Line", line, &lineRootSigBuilder, &lineInputLayoutBuilder);

    // アニメーション描画用のPSO
    CreatePSOData animation;
    animation.rootSigName = "Animation";
    animation.vsPath = L"Resources/Shaders/Rasterize/SkinningObject3d.VS.hlsl";
    animation.psPath = L"Resources/Shaders/Rasterize/Object3d.PS.hlsl";
    animation.drawMode = DrawModel::kFillFront;
    animation.blendMode = { BlendMode::kBlendModeNormalAndSaveObjectAlpha };
    animation.isDepthEnable = true;
    RootSignatureBuilder animationRootSigBuilder;
    animationRootSigBuilder.Initialize(device_);
    animationRootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_PIXEL);
    animationRootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);
    animationRootSigBuilder.AddSRVDescriptorTable(0, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount), 0, D3D12_SHADER_VISIBILITY_PIXEL);
    animationRootSigBuilder.AddSRVDescriptorTable(0, 1,0, D3D12_SHADER_VISIBILITY_VERTEX);
    animationRootSigBuilder.AddCBVParameter(1, D3D12_SHADER_VISIBILITY_ALL);
    animationRootSigBuilder.AddCBVParameter(2, D3D12_SHADER_VISIBILITY_PIXEL);
    animationRootSigBuilder.AddSRVDescriptorTable(1, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount), 1, D3D12_SHADER_VISIBILITY_PIXEL);
    animationRootSigBuilder.AddSRVDescriptorTable(2, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount) + static_cast<uint32_t>(SrvHeapTypeCount::kSystemMaxCount), 2, D3D12_SHADER_VISIBILITY_PIXEL);
    animationRootSigBuilder.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
    animationRootSigBuilder.AddSampler(1, D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT, D3D12_TEXTURE_ADDRESS_MODE_BORDER, D3D12_SHADER_VISIBILITY_PIXEL, D3D12_COMPARISON_FUNC_LESS_EQUAL);
    animationRootSigBuilder.CreateRootSignature();
    InputLayoutBuilder animationInputLayoutBuilder;
    animationInputLayoutBuilder.CreateDefaultAnimationElement();
    RegisterPSO("Animation", animation, &animationRootSigBuilder, &animationInputLayoutBuilder);

    // skyboxのpso設定
    CreatePSOData skybox;
    skybox.rootSigName = "Skybox";
    skybox.vsPath = L"Resources/Shaders/Rasterize/Skybox.VS.hlsl";
    skybox.psPath = L"Resources/Shaders/Rasterize/Skybox.PS.hlsl";
    skybox.drawMode = DrawModel::kFillFront;
    skybox.blendMode = { BlendMode::kBlendModeNormal };
    skybox.isDepthEnable = true;
    // 背景なので、深度は比較だけおこない書き込まない
    skybox.depthMask = D3D12_DEPTH_WRITE_MASK::D3D12_DEPTH_WRITE_MASK_ZERO;
    RootSignatureBuilder skyRoot;
    skyRoot.Initialize(device_);
    skyRoot.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_PIXEL);
    skyRoot.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);
    skyRoot.AddSRVDescriptorTable(0, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount), 0, D3D12_SHADER_VISIBILITY_PIXEL);
    skyRoot.AddCBVParameter(1, D3D12_SHADER_VISIBILITY_VERTEX);
    skyRoot.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
    skyRoot.CreateRootSignature();
    InputLayoutBuilder skyInput;
    skyInput.CreateDefaultObjElement();
    RegisterPSO("Skybox", skybox, &skyRoot, &skyInput);

    // ShadowMap用のPSO設定
    CreatePSOData shadowMap;
    shadowMap.rootSigName = "ShadowMap";
    shadowMap.vsPath = L"Resources/Shaders/Rasterize/ShadowMap.VS.hlsl";
    shadowMap.blendMode = { BlendMode::kBlendModeNormal };
    RootSignatureBuilder shadowMapRootSigBuilder;
    shadowMapRootSigBuilder.Initialize(device_);
    shadowMapRootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);
    shadowMapRootSigBuilder.AddCBVParameter(1, D3D12_SHADER_VISIBILITY_VERTEX);
    shadowMapRootSigBuilder.CreateRootSignature();
    RegisterShadowMapPSO("ShadowMap", shadowMap, &shadowMapRootSigBuilder, &inputLayoutBuilder);

    // アニメーション用のコンピュートPSO設定
    CreatePSOData computeAnimation;
    computeAnimation.rootSigName = "ComputeAnimation";
    computeAnimation.csPath = L"Resources/Shaders/CS/Skinning.CS.hlsl";
    RootSignatureBuilder animationCsRs;
    animationCsRs.Initialize(device_);
    animationCsRs.AddSRVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_ALL);
    animationCsRs.AddSRVDescriptorTable(1, 1, 0, D3D12_SHADER_VISIBILITY_ALL);
    animationCsRs.AddSRVDescriptorTable(2, 1, 0, D3D12_SHADER_VISIBILITY_ALL);
    animationCsRs.AddUAVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_ALL);
    animationCsRs.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_ALL);
    animationCsRs.CreateRootSignature();
    RegisterComputePSO("ComputeAnimation", computeAnimation, &animationCsRs);


    // wboit描画用PSO
    CreatePSOData wboit3D;
    wboit3D.rootSigName = "wboit3D";
    wboit3D.vsPath = L"Resources/Shaders/Rasterize/WBOITAccumulate.VS.hlsl";
    wboit3D.psPath = L"Resources/Shaders/Rasterize/WBOITAccumulate.PS.hlsl";
    wboit3D.drawMode = DrawModel::kFillFront;
    wboit3D.blendMode = { BlendMode::kBlendModeWboitAccumulation, BlendMode::kBlendModeWboitRevealage };
    wboit3D.isDepthEnable = true;
    // 透明な物体同士が隠し合わないよう、深度は書き込まない
    wboit3D.depthMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    // 累積と透過率の2枚に同時に書き込む
    wboit3D.numRenderTargets = 2;
    wboit3D.rtvFormats = { DXGI_FORMAT_R16G16B16A16_FLOAT,DXGI_FORMAT_R8_UNORM };
    RootSignatureBuilder wboitRootSigBuilder;
    wboitRootSigBuilder.Initialize(device_);
    wboitRootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);
    wboitRootSigBuilder.AddSRVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_VERTEX);
    wboitRootSigBuilder.AddSRVDescriptorTable(0, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount), 0, D3D12_SHADER_VISIBILITY_PIXEL);
    wboitRootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_PIXEL);
    wboitRootSigBuilder.AddCBVParameter(1, D3D12_SHADER_VISIBILITY_PIXEL);
    wboitRootSigBuilder.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
    wboitRootSigBuilder.CreateRootSignature();
    RegisterPSO("wboit3D", wboit3D, &wboitRootSigBuilder, &inputLayoutBuilder);

    // パーティクル用のコンピュートPSO設定
    {
        CreatePSOData computeParticle;
        computeParticle.rootSigName = "EmitComputeParticle";
        computeParticle.csPath = L"Resources/Shaders/CS/Particle.CS.hlsl";
        RootSignatureBuilder particleCsRs;
        particleCsRs.Initialize(device_);
        particleCsRs.AddUAVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_ALL);
        particleCsRs.AddUAVDescriptorTable(1, 1, 0, D3D12_SHADER_VISIBILITY_ALL);
        particleCsRs.AddUAVDescriptorTable(2, 1, 0, D3D12_SHADER_VISIBILITY_ALL);
        particleCsRs.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_ALL);
        particleCsRs.AddCBVParameter(1, D3D12_SHADER_VISIBILITY_ALL);
        particleCsRs.CreateRootSignature();
        RegisterComputePSO("EmitComputeParticle", computeParticle, &particleCsRs);
    }

    {
        CreatePSOData computeParticle;
        computeParticle.rootSigName = "UpdateComputeParticle";
        computeParticle.csPath = L"Resources/Shaders/CS/ParticleUpdate.CS.hlsl";
        RootSignatureBuilder particleCsRs;
        particleCsRs.Initialize(device_);
        particleCsRs.AddUAVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_ALL);
        particleCsRs.AddUAVDescriptorTable(1, 1, 0, D3D12_SHADER_VISIBILITY_ALL);
        particleCsRs.AddUAVDescriptorTable(2, 1, 0, D3D12_SHADER_VISIBILITY_ALL);
        particleCsRs.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_ALL);
        particleCsRs.CreateRootSignature();
        RegisterComputePSO("UpdateComputeParticle", computeParticle, &particleCsRs);
    }

    // CSパーティクル描画用PSO
    {
        CreatePSOData csParticle3D;
        csParticle3D.rootSigName = "CSParticle";
        csParticle3D.vsPath = L"Resources/Shaders/CS/ParticleC.VS.hlsl";
        csParticle3D.psPath = L"Resources/Shaders/CS/ParticleC.PS.hlsl";
        csParticle3D.drawMode = DrawModel::kFillFront;
        csParticle3D.blendMode = { BlendMode::kBlendModeAddAndSaveObjectAlpha };
        csParticle3D.isDepthEnable = true;
        RootSignatureBuilder csParticleRs;
        csParticleRs.Initialize(device_);
        csParticleRs.AddSRVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_VERTEX);
        csParticleRs.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_VERTEX);
        csParticleRs.AddSRVDescriptorTable(0, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount), 0, D3D12_SHADER_VISIBILITY_PIXEL);
        csParticleRs.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
        csParticleRs.CreateRootSignature();
        RegisterPSO("CSParticle3D", csParticle3D, &csParticleRs, &inputLayoutBuilder);
    }

    // 破片描画用PSO
    {
        CreatePSOData fracture3D;
        fracture3D.rootSigName = "Fracture3D";
        fracture3D.vsPath = L"Resources/Shaders/Fracture.VS.hlsl";
        fracture3D.psPath = L"Resources/Shaders/Fracture.PS.hlsl";
        fracture3D.drawMode = DrawModel::kFillFront;
        fracture3D.blendMode = { BlendMode::kBlendModeNormalAndSaveObjectAlpha };
        fracture3D.isDepthEnable = true;
        RootSignatureBuilder fractureRs;
        fractureRs.Initialize(device_);
        fractureRs.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_PIXEL);
        fractureRs.AddSRVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_VERTEX);
        fractureRs.AddSRVDescriptorTable(0, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount), 0, D3D12_SHADER_VISIBILITY_PIXEL);
        fractureRs.AddCBVParameter(1, D3D12_SHADER_VISIBILITY_ALL);
        fractureRs.AddCBVParameter(2, D3D12_SHADER_VISIBILITY_PIXEL);
        fractureRs.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
        fractureRs.CreateRootSignature();
        // インスタンス番号を入力スロット1から受け取る
        InputLayoutBuilder fractureInputLayout;
        fractureInputLayout.CreateFractureElement();
        RegisterPSO("Fracture3D", fracture3D, &fractureRs, &fractureInputLayout);

        // ----------------------------------------------------
        // 一時的なテストのためここにExecuteIndirect用のコマンドシグネチャを作成
        // ----------------------------------------------------
        Microsoft::WRL::ComPtr<ID3D12CommandSignature> indirectCommandSignature;

        // 破片描画
        // ルート引数を書き換えるとGPU-Based Validationでディスクリプタテーブルが正しく扱われないため、DrawIndexedのみにする
        D3D12_INDIRECT_ARGUMENT_DESC argumentDescs[1] = {};
        argumentDescs[0].Type = D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED;

        D3D12_COMMAND_SIGNATURE_DESC sigDesc = {};
        sigDesc.ByteStride = sizeof(D3D12_DRAW_INDEXED_ARGUMENTS);
        sigDesc.NumArgumentDescs = _countof(argumentDescs);
        sigDesc.pArgumentDescs = argumentDescs;

        // ルート引数を変更しない場合はルートシグネチャを指定しない
        HRESULT hr = device_->CreateCommandSignature(
            &sigDesc,
            nullptr,
            IID_PPV_ARGS(&indirectCommandSignature));
        assert(SUCCEEDED(hr));

        // 登録
        RegisterCommandSignature("DrawIndexedIndirect", indirectCommandSignature.Get());
    }

    // 氷の破片描画用PSO
    {
        CreatePSOData fracture3D;
        fracture3D.rootSigName = "IceFracture3D";
        fracture3D.vsPath = L"Resources/Shaders/Fracture.VS.hlsl";
        fracture3D.psPath = L"Resources/Shaders/IceFracture.PS.hlsl";
        fracture3D.drawMode = DrawModel::kNone;
        fracture3D.blendMode = { BlendMode::kBlendModeNormalAndSaveObjectAlpha };
        fracture3D.isDepthEnable = true;
        RootSignatureBuilder fractureRs;
        fractureRs.Initialize(device_);
        fractureRs.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_PIXEL);
        fractureRs.AddSRVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_VERTEX);
        fractureRs.AddSRVDescriptorTable(0, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount), 0, D3D12_SHADER_VISIBILITY_PIXEL);
        fractureRs.AddCBVParameter(1, D3D12_SHADER_VISIBILITY_ALL);
        fractureRs.AddCBVParameter(2, D3D12_SHADER_VISIBILITY_PIXEL);
        fractureRs.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
        fractureRs.CreateRootSignature();
        // インスタンス番号を入力スロット1から受け取る
        InputLayoutBuilder fractureInputLayout;
        fractureInputLayout.CreateFractureElement();
        RegisterPSO("IceFracture3D", fracture3D, &fractureRs, &fractureInputLayout);

        // ----------------------------------------------------
        // 一時的なテストのためここにExecuteIndirect用のコマンドシグネチャを作成
        // ----------------------------------------------------
        Microsoft::WRL::ComPtr<ID3D12CommandSignature> indirectCommandSignature;

        // 破片描画
        // ルート引数を書き換えるとGPU-Based Validationでディスクリプタテーブルが正しく扱われないため、DrawIndexedのみにする
        // (インスタンス番号はStartInstanceLocation + インスタンス単位の頂点バッファでVSに渡す)
        D3D12_INDIRECT_ARGUMENT_DESC argumentDescs[1] = {};
        argumentDescs[0].Type = D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED;

        D3D12_COMMAND_SIGNATURE_DESC sigDesc = {};
        sigDesc.ByteStride = sizeof(D3D12_DRAW_INDEXED_ARGUMENTS);
        sigDesc.NumArgumentDescs = _countof(argumentDescs);
        sigDesc.pArgumentDescs = argumentDescs;

        // ルート引数を変更しない場合はルートシグネチャを指定しない
        HRESULT hr = device_->CreateCommandSignature(
            &sigDesc,
            nullptr,
            IID_PPV_ARGS(&indirectCommandSignature));
        assert(SUCCEEDED(hr));

        // 登録
        RegisterCommandSignature("IceDrawIndexedIndirect", indirectCommandSignature.Get());
    }

    LogManager::GetInstance().Log("Default PSOs loaded");
}

void PSOManager::DefaultLoadPostEffectPSO() {
    // ポストエフェクト共通のinputlayoutを作成
    InputLayoutBuilder inputLayoutBuilder;
    inputLayoutBuilder.CreateNone();

    // 色調調整、画像装飾のポストエフェクト
    CreatePSOData defaultPostEffect;
    defaultPostEffect.rootSigName = "DefaultPostEffect";
    defaultPostEffect.vsPath = L"Resources/Shaders/PostEffect/FullScreen.VS.hlsl";
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/ColorGrading.PS.hlsl";
    defaultPostEffect.drawMode = DrawModel::kFillFront;
    defaultPostEffect.blendMode = { BlendMode::kBlendModeNone };
    defaultPostEffect.isDepthEnable = false;
    RootSignatureBuilder rootSigBuilder;
    rootSigBuilder.Initialize(device_);
    rootSigBuilder.AddSRVDescriptorTable(0, static_cast<uint32_t>(SrvHeapTypeCount::kTextureMaxCount) + static_cast<uint32_t>(SrvHeapTypeCount::kSystemMaxCount),
        0, D3D12_SHADER_VISIBILITY_PIXEL);
    rootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_PIXEL);
    rootSigBuilder.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
    rootSigBuilder.CreateRootSignature();
    RegisterPSO("ColorGrading", defaultPostEffect, &rootSigBuilder, &inputLayoutBuilder);


    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/HighLumMask.PS.hlsl";
    RegisterPSO("HighLumMask", defaultPostEffect, &rootSigBuilder, &inputLayoutBuilder);

    // 縦のぼかし
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/Smoothing/Gauss9x9Vertical.PS.hlsl";
    RegisterPSO("GaussVertical", defaultPostEffect, &rootSigBuilder, &inputLayoutBuilder);

    // 横のぼかし
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/Smoothing/Gauss9x9Horizontal.PS.hlsl";
    RegisterPSO("GaussHorizontal", defaultPostEffect, &rootSigBuilder, &inputLayoutBuilder);

    // 合成
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/Bloom.PS.hlsl";
    RegisterPSO("Bloom", defaultPostEffect, &rootSigBuilder, &inputLayoutBuilder);

    // トーンマッピング
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/ToneMapping.PS.hlsl";
    RegisterPSO("ToneMapping", defaultPostEffect, &rootSigBuilder, &inputLayoutBuilder);

    // ディゾルブ
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/Dissolve/Dissolve.PS.hlsl";
    RegisterPSO("Dissolve", defaultPostEffect, &rootSigBuilder, &inputLayoutBuilder);

    // UIの合成
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/UIComposite.PS.hlsl";
    RegisterPSO("UIComposite", defaultPostEffect, &rootSigBuilder, &inputLayoutBuilder);

    // 距離フォグ
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/Fog.PS.hlsl";
    RegisterPSO("Fog", defaultPostEffect, &rootSigBuilder, &inputLayoutBuilder);

    // ラスタライズとレイトレの描画を合成する
    defaultPostEffect.rootSigName = "LightingComposite";
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/LightingComposite.PS.hlsl";
    // 入力の画像が複数あるため、専用のルートシグネチャを作成する
    RootSignatureBuilder rsBuilder;
    rsBuilder.Initialize(device_);
    rsBuilder.AddSRVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_PIXEL);
    rsBuilder.AddSRVDescriptorTable(1, 1, 0, D3D12_SHADER_VISIBILITY_PIXEL);
    rsBuilder.AddSRVDescriptorTable(2, 1, 0, D3D12_SHADER_VISIBILITY_PIXEL);
    rsBuilder.AddSRVDescriptorTable(3, 1, 0, D3D12_SHADER_VISIBILITY_PIXEL);
    rsBuilder.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
    rsBuilder.CreateRootSignature();
    RegisterPSO("LightingComposite", defaultPostEffect, &rsBuilder, &inputLayoutBuilder);

    // wboitとの合成用
    defaultPostEffect.rootSigName = "wboitResolve";
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/WBOITResolve.PS.hlsl";
    RootSignatureBuilder rsWboitBuilder;
    rsWboitBuilder.Initialize(device_);
    rsWboitBuilder.AddSRVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_PIXEL);
    rsWboitBuilder.AddSRVDescriptorTable(1, 1, 0, D3D12_SHADER_VISIBILITY_PIXEL);
    rsWboitBuilder.AddSRVDescriptorTable(2, 1, 0, D3D12_SHADER_VISIBILITY_PIXEL);
    rsWboitBuilder.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
    rsWboitBuilder.CreateRootSignature();
    RegisterPSO("wboitResolve", defaultPostEffect, &rsWboitBuilder, &inputLayoutBuilder);

    // rtvのコピー
    defaultPostEffect.rootSigName = "ColorCopy";
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/Copy.PS.hlsl";
    defaultPostEffect.drawMode = DrawModel::kFillFront;
    defaultPostEffect.blendMode = { BlendMode::kBlendModeNone };
    defaultPostEffect.isDepthEnable = false;
    RootSignatureBuilder rsCopyBuilder;
    rsCopyBuilder.Initialize(device_);
    rsCopyBuilder.AddSRVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_PIXEL);
    rsCopyBuilder.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
    rsCopyBuilder.CreateRootSignature();
    RegisterPSO("ColorCopy", defaultPostEffect, &rsCopyBuilder, &inputLayoutBuilder);

    // 深度値をコピーするため
    defaultPostEffect.rootSigName = "DepthCopy";
    defaultPostEffect.psPath = L"Resources/Shaders/PostEffect/DepthCopy.PS.hlsl";
    defaultPostEffect.depthFunc = D3D12_COMPARISON_FUNC_ALWAYS; // 常に上書き
    defaultPostEffect.numRenderTargets = 0; // カラー出力なし
    defaultPostEffect.isDepthEnable = true;
    RootSignatureBuilder rsDepthCopyBuilder;
    rsDepthCopyBuilder.Initialize(device_);
    rsDepthCopyBuilder.AddSRVDescriptorTable(0, 1, 0, D3D12_SHADER_VISIBILITY_PIXEL);
    rsDepthCopyBuilder.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_PIXEL);
    rsDepthCopyBuilder.CreateRootSignature();
    RegisterPSO("DepthCopy", defaultPostEffect, &rsDepthCopyBuilder, &inputLayoutBuilder);
}

void PSOManager::DefaultLoadRayQueryPSO() {

    LogManager::GetInstance().Log("Loading RayQuery PSOs");

    // 全パス共通のルートシグネチャ。リソースはヒープのインデックスで直接参照する
    RootSignatureBuilder rootSigBuilder;
    rootSigBuilder.Initialize(device_);
    rootSigBuilder.Add32BitConstantsParameter(sizeof(RayQueryIndices) / sizeof(uint32_t), 2, D3D12_SHADER_VISIBILITY_ALL); // ヒープのインデックス
    rootSigBuilder.AddCBVParameter(0, D3D12_SHADER_VISIBILITY_ALL); // camera
    rootSigBuilder.AddCBVParameter(1, D3D12_SHADER_VISIBILITY_ALL); // light
    rootSigBuilder.AddRootSRVParameter(0, D3D12_SHADER_VISIBILITY_ALL); // TLASのインスタンス情報
    rootSigBuilder.AddSampler(0, D3D12_FILTER_MIN_MAG_MIP_LINEAR, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_SHADER_VISIBILITY_ALL);
    rootSigBuilder.CreateRootSignature(D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED);

    // コンピュートPSO
    /// <summary>
    /// RayQuery用のPSOの名前と、シェーダーのパスの組
    /// </summary>
    struct RayQueryShader {
        const char* name;
        const wchar_t* path;
    };
    const RayQueryShader shaders[] = {
        { RayQueryPsoName::kReset,      L"Resources/Shaders/RayQuery/RQReset.CS.hlsl" },
        { RayQueryPsoName::kClassify,   L"Resources/Shaders/RayQuery/RQClassify.CS.hlsl" },
        { RayQueryPsoName::kBuildArgs,  L"Resources/Shaders/RayQuery/RQBuildArgs.CS.hlsl" },
        { RayQueryPsoName::kAOTrace,    L"Resources/Shaders/RayQuery/RQAOTrace.CS.hlsl" },
        { RayQueryPsoName::kAOTemporal, L"Resources/Shaders/RayQuery/RQAOTemporal.CS.hlsl" },
        { RayQueryPsoName::kAOBlur,     L"Resources/Shaders/RayQuery/RQAOBlur.CS.hlsl" },
        // コースティクス
        { RayQueryPsoName::kCausticClear,   L"Resources/Shaders/RayQuery/RQCausticClear.CS.hlsl" },
        { RayQueryPsoName::kCausticBounds,  L"Resources/Shaders/RayQuery/RQCausticBounds.CS.hlsl" },
        { RayQueryPsoName::kCausticTrace,   L"Resources/Shaders/RayQuery/RQCausticTrace.CS.hlsl" },
        { RayQueryPsoName::kCausticResolve, L"Resources/Shaders/RayQuery/RQCausticResolve.CS.hlsl" },
        // マテリアルごとのシェーディング
        { RayQueryPsoName::kShade[static_cast<size_t>(RayQueryMaterial::kDefault)], L"Resources/Shaders/RayQuery/RQShadeDefault.CS.hlsl" },
        { RayQueryPsoName::kShade[static_cast<size_t>(RayQueryMaterial::kIce)],     L"Resources/Shaders/RayQuery/RQShadeIce.CS.hlsl" },
    };
    for (const RayQueryShader& shader : shaders) {
        CreatePSOData data;
        data.rootSigName = RayQueryPsoName::kRootSignature;
        data.csPath = shader.path;
        RegisterComputePSO(shader.name, data, &rootSigBuilder);
    }

    // Visibility Buffer。頂点はBufferRefから読むので入力レイアウトは使わない
    {
        InputLayoutBuilder inputLayoutBuilder;
        inputLayoutBuilder.CreateNone();
        CreatePSOData data;
        data.rootSigName = RayQueryPsoName::kRootSignature;
        data.vsPath = L"Resources/Shaders/RayQuery/RQVisibility.VS.hlsl";
        data.psPath = L"Resources/Shaders/RayQuery/RQVisibility.PS.hlsl";
        // レイと同じく裏面も描く
        data.drawMode = DrawModel::kNone;
        data.blendMode = { BlendMode::kBlendModeNone };
        data.isDepthEnable = true;
        data.depthFunc = D3D12_COMPARISON_FUNC_LESS;
        data.numRenderTargets = 1;
        data.rtvFormats = { DXGI_FORMAT_R32G32_UINT };
        RegisterPSO(RayQueryPsoName::kVisibility, data, &rootSigBuilder, &inputLayoutBuilder);
    }

    // マテリアルごとのDispatch引数をGPUで作るため、Dispatchだけを行うコマンドシグネチャ
    D3D12_INDIRECT_ARGUMENT_DESC argumentDesc{};
    argumentDesc.Type = D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH;
    D3D12_COMMAND_SIGNATURE_DESC sigDesc{};
    sigDesc.ByteStride = sizeof(D3D12_DISPATCH_ARGUMENTS);
    sigDesc.NumArgumentDescs = 1;
    sigDesc.pArgumentDescs = &argumentDesc;
    Microsoft::WRL::ComPtr<ID3D12CommandSignature> dispatchSignature;
    HRESULT hr = device_->CreateCommandSignature(&sigDesc, nullptr, IID_PPV_ARGS(&dispatchSignature));
    assert(SUCCEEDED(hr));
    RegisterCommandSignature(RayQueryPsoName::kDispatchSignature, dispatchSignature.Get());

    LogManager::GetInstance().Log("RayQuery PSOs loaded");
}
