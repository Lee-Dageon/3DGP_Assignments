// ShadowMapShader.h
#pragma once

#include "Shader.h"

class CShadowMapShader : public CShader
{
public:
	CShadowMapShader();
	virtual ~CShadowMapShader();

	virtual D3D12_INPUT_LAYOUT_DESC CreateInputLayout();
	virtual D3D12_SHADER_BYTECODE CreateVertexShader();
	virtual D3D12_SHADER_BYTECODE CreatePixelShader();
	virtual void CreateShader(ID3D12Device* pd3dDevice, ID3D12GraphicsCommandList* pd3dCommandList, ID3D12RootSignature* pd3dGraphicsRootSignature);

	// Rasterizer State 설정 (Shadow Map용)
	virtual D3D12_RASTERIZER_DESC CreateRasterizerState();

	// Depth Stencil State 설정
	virtual D3D12_DEPTH_STENCIL_DESC CreateDepthStencilState();
};