// ShadowMapShader.hlsl

// Shadow Map용 상수 버퍼 (Light의 관점)
cbuffer cbShadowMapCameraInfo : register(b6)
{
    matrix gmtxLightView : packoffset(c0);
    matrix gmtxLightProjection : packoffset(c4);
};

// 게임 오브젝트 월드 행렬
cbuffer cbGameObjectInfo : register(b2)
{
    matrix gmtxGameObject : packoffset(c0);
};

struct VS_INPUT
{
    float3 position : POSITION;
};

struct VS_OUTPUT
{
    float4 position : SV_POSITION;
};

VS_OUTPUT VSShadowMap(VS_INPUT input)
{
    VS_OUTPUT output;
	
	// 월드 공간으로 변환
    float4 positionW = mul(float4(input.position, 1.0f), gmtxGameObject);
	
	// Light의 관점에서 뷰*프로젝션 변환
    output.position = mul(mul(positionW, gmtxLightView), gmtxLightProjection);
	
    return output;
}

// Pixel Shader는 깊이만 출력하므로 최소화
void PSShadowMap(VS_OUTPUT input)
{
	// 깊이만 출력 (아무것도 하지 않아도 됨)
}