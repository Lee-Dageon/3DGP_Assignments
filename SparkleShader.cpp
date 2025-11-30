#include "stdafx.h"
#include "SparkleShader.h"

CSparkleShader::CSparkleShader()
{
    m_nPipelineStates = 1;
    m_ppd3dPipelineStates = new ID3D12PipelineState * [m_nPipelineStates];
}

CSparkleShader::~CSparkleShader()
{
    if (m_pd3dGeometryShaderBlob) m_pd3dGeometryShaderBlob->Release();
}

D3D12_INPUT_LAYOUT_DESC CSparkleShader::CreateInputLayout()
{
    // VS_SPARKLE_INPUT: float3 position : POSITION;
    UINT nInputElementDescs = 1;
    D3D12_INPUT_ELEMENT_DESC* pd3dInputElementDescs = new D3D12_INPUT_ELEMENT_DESC[nInputElementDescs];

    pd3dInputElementDescs[0] = { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };

    D3D12_INPUT_LAYOUT_DESC d3dInputLayoutDesc;
    d3dInputLayoutDesc.pInputElementDescs = pd3dInputElementDescs;
    d3dInputLayoutDesc.NumElements = nInputElementDescs;

    return d3dInputLayoutDesc;
}

D3D12_RASTERIZER_DESC CSparkleShader::CreateRasterizerState()
{
    D3D12_RASTERIZER_DESC d3dRasterizerDesc = CShader::CreateRasterizerState();
    d3dRasterizerDesc.CullMode = D3D12_CULL_MODE_NONE; // 양면 렌더링
    return d3dRasterizerDesc;
}

D3D12_BLEND_DESC CSparkleShader::CreateBlendState()
{
    D3D12_BLEND_DESC d3dBlendDesc = CShader::CreateBlendState();
    // 일단 기본값 (나중에 알파 블렌딩 추가)
    return d3dBlendDesc;
}

D3D12_DEPTH_STENCIL_DESC CSparkleShader::CreateDepthStencilState()
{
    D3D12_DEPTH_STENCIL_DESC d3dDepthStencilDesc = CShader::CreateDepthStencilState();
    d3dDepthStencilDesc.DepthEnable = TRUE;
    d3dDepthStencilDesc.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO; // 깊이 쓰기 비활성화
    d3dDepthStencilDesc.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
    return d3dDepthStencilDesc;
}

D3D12_SHADER_BYTECODE CSparkleShader::CreateVertexShader()
{
    return CompileShaderFromFile(L"Shaders.hlsl", "VSSparkle", "vs_5_1", &m_pd3dVertexShaderBlob);
}

D3D12_SHADER_BYTECODE CSparkleShader::CreateGeometryShader()
{
    return CompileShaderFromFile(L"Shaders.hlsl", "GSSparkle", "gs_5_1", &m_pd3dGeometryShaderBlob);
}

D3D12_SHADER_BYTECODE CSparkleShader::CreatePixelShader()
{
    return CompileShaderFromFile(L"Shaders.hlsl", "PSSparkle", "ps_5_1", &m_pd3dPixelShaderBlob);
}

void CSparkleShader::CreateShader(ID3D12Device* pd3dDevice, ID3D12GraphicsCommandList* pd3dCommandList, ID3D12RootSignature* pd3dGraphicsRootSignature)
{
    m_d3dPipelineStateDesc.InputLayout = CreateInputLayout();
    m_d3dPipelineStateDesc.pRootSignature = pd3dGraphicsRootSignature;
    m_d3dPipelineStateDesc.VS = CreateVertexShader();
    m_d3dPipelineStateDesc.GS = CreateGeometryShader();
    m_d3dPipelineStateDesc.PS = CreatePixelShader();
    m_d3dPipelineStateDesc.RasterizerState = CreateRasterizerState();
    m_d3dPipelineStateDesc.BlendState = CreateBlendState();
    m_d3dPipelineStateDesc.DepthStencilState = CreateDepthStencilState();
    m_d3dPipelineStateDesc.SampleMask = UINT_MAX;
    m_d3dPipelineStateDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT; // 포인트 리스트
    m_d3dPipelineStateDesc.NumRenderTargets = 1;
    m_d3dPipelineStateDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    m_d3dPipelineStateDesc.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    m_d3dPipelineStateDesc.SampleDesc.Count = 1;
    m_d3dPipelineStateDesc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;

    HRESULT hResult = pd3dDevice->CreateGraphicsPipelineState(&m_d3dPipelineStateDesc, __uuidof(ID3D12PipelineState), (void**)&m_ppd3dPipelineStates[0]);

    if (m_d3dPipelineStateDesc.InputLayout.pInputElementDescs)
    {
        delete[] m_d3dPipelineStateDesc.InputLayout.pInputElementDescs;
        m_d3dPipelineStateDesc.InputLayout.pInputElementDescs = NULL;
    }
}