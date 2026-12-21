#include "FadeRenderer.h"
#include <cassert>
#include "DirectXTex/d3dx12.h"
#include "Renderer/DirectXCommon/DirectXCommon.h"
#include "Core/Utility/ShaderCompiler.h"
#include "Core/Utility/DxResourceUtils.h"

void FadeRenderer::Initialize(DirectXCommon* dxCommon) {
    assert(dxCommon);
    dxCommon_ = dxCommon;

    CreatePipeline();

    ID3D12Device* device = dxCommon_->GetDevice();
    paramResource_ = DxResourceUtils::CreateBufferResource(device, (sizeof(FadeShaderParams) + 255) & ~255);
    assert(paramResource_);
    HRESULT hr = paramResource_->Map(0, nullptr, reinterpret_cast<void**>(&paramData_));
    assert(SUCCEEDED(hr));
    *paramData_ = FadeShaderParams{};

    isInitialized_ = true;
}

void FadeRenderer::Finalize() {
    if (paramResource_ && paramData_) {
        paramResource_->Unmap(0, nullptr);
        paramData_ = nullptr;
    }
    paramResource_.Reset();
    pipelineState_.Reset();
    rootSignature_.Reset();
    dxCommon_ = nullptr;
    isInitialized_ = false;
}

void FadeRenderer::CreatePipeline() {
    ID3D12Device* device = dxCommon_->GetDevice();
    assert(device);

    // 1. RootSignature (b0 CBV のみのシンプル構成)
    D3D12_ROOT_PARAMETER rootParameters[1] = {};
    rootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
    rootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rootParameters[0].Descriptor.ShaderRegister = 0;

    D3D12_ROOT_SIGNATURE_DESC rootSignatureDesc{};
    rootSignatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    rootSignatureDesc.pParameters = rootParameters;
    rootSignatureDesc.NumParameters = _countof(rootParameters);

    Microsoft::WRL::ComPtr<ID3DBlob> signatureBlob;
    Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;
    HRESULT hr = D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &signatureBlob, &errorBlob);
    assert(SUCCEEDED(hr));
    hr = device->CreateRootSignature(0, signatureBlob->GetBufferPointer(), signatureBlob->GetBufferSize(), IID_PPV_ARGS(&rootSignature_));
    assert(SUCCEEDED(hr));

    // 2. シェーダーのコンパイル
    Microsoft::WRL::ComPtr<IDxcBlob> vsBlob = ShaderCompiler::CompileShader(
        L"resources/shaders/Fullscreen.VS.hlsl", L"vs_6_0",
        dxCommon_->GetDxcUtils(), dxCommon_->GetDxcCompiler(), dxCommon_->GetIncludeHandler());
    assert(vsBlob);

    Microsoft::WRL::ComPtr<IDxcBlob> psBlob = ShaderCompiler::CompileShader(
        L"resources/shaders/Fade.PS.hlsl", L"ps_6_0",
        dxCommon_->GetDxcUtils(), dxCommon_->GetDxcCompiler(), dxCommon_->GetIncludeHandler());
    assert(psBlob);

    // 3. PipelineState の作成（通常アルファブレンド＋RTのAlpha維持）
    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
    psoDesc.pRootSignature = rootSignature_.Get();
    psoDesc.VS = { vsBlob->GetBufferPointer(), vsBlob->GetBufferSize() };
    psoDesc.PS = { psBlob->GetBufferPointer(), psBlob->GetBufferSize() };
    psoDesc.InputLayout.pInputElementDescs = nullptr;
    psoDesc.InputLayout.NumElements = 0;

    psoDesc.DepthStencilState.DepthEnable = FALSE;

    // レンダーターゲットの Alpha を維持して ImGui ゲームビュー透過を防ぐ
    psoDesc.BlendState.RenderTarget[0].BlendEnable = TRUE;
    psoDesc.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
    psoDesc.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
    psoDesc.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
    psoDesc.BlendState.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ZERO;
    psoDesc.BlendState.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ONE;
    psoDesc.BlendState.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
    psoDesc.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
    psoDesc.NumRenderTargets = 1;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.SampleDesc.Count = 1;
    psoDesc.SampleMask = D3D12_DEFAULT_SAMPLE_MASK;

    hr = device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pipelineState_));
    assert(SUCCEEDED(hr));
}

void FadeRenderer::Draw(const FadeShaderParams& params) {
    if (!isInitialized_ || !dxCommon_ || !paramData_) return;
    if (params.progress <= 0.0001f) return;

    ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();
    if (!commandList) return;

    *paramData_ = params;
    int32_t w = dxCommon_->GetWindowWidth();
    int32_t h = dxCommon_->GetWindowHeight();
    if (h > 0) {
        paramData_->aspectRatio = static_cast<float>(w) / static_cast<float>(h);
    }

    commandList->SetGraphicsRootSignature(rootSignature_.Get());
    commandList->SetPipelineState(pipelineState_.Get());
    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->SetGraphicsRootConstantBufferView(0, paramResource_->GetGPUVirtualAddress());
    commandList->DrawInstanced(3, 1, 0, 0);
}
