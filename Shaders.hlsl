struct MATERIAL
{
	float4					m_cAmbient;
	float4					m_cDiffuse;
	float4					m_cSpecular; //a = power
	float4					m_cEmissive;
};

cbuffer cbCameraInfo : register(b1)
{
	matrix					gmtxView : packoffset(c0);
	matrix					gmtxProjection : packoffset(c4);
	matrix					gmtxInverseView : packoffset(c8);
	float3					gvCameraPosition : packoffset(c12);
};

// 게임 오브젝트 관련 상수 버퍼(월드 행렬, 재질, 텍스처 마스크 등)
cbuffer cbGameObjectInfo : register(b2)
{
	matrix					gmtxGameObject : packoffset(c0);
	MATERIAL				gMaterial : packoffset(c4);
	uint					gnTexturesMask : packoffset(c8);
    float gfTime : packoffset(c9.x); // 시간 추가
};

// 스파클 정보 상수 버퍼
cbuffer cbSparkleInfo : register(b3)
{
    float3 gvSparkleCenter : packoffset(c0); // 스파클 중심점
    float gfSparkleMaxDistance : packoffset(c0.w); // 최대 거리
};

// Tessellation LOD 상수 버퍼
cbuffer cbTessellationInfo : register(b5)
{
    float gfTessellationFactor : packoffset(c0.w); // 기본 Factor
    float gfMinTessellationFactor : packoffset(c1.x); // 최소 Factor
    float gfMaxTessellationFactor : packoffset(c1.y); // 최대 Factor
    float gfTessellationDistance : packoffset(c1.z); // 거리 기준
};

// Shadow Map 상수 버퍼 (Light의 View/Projection 행렬)
cbuffer cbShadowMapInfo : register(b6)
{
    matrix gmtxLightView : packoffset(c0);
    matrix gmtxLightProjection : packoffset(c4);
    matrix gmtxLightViewProjection : packoffset(c8);
    float3 gvLightDirection : packoffset(c12);
    float gfShadowMapSize : packoffset(c12.w); // Shadow Map 크기 (1024)
};

#include "Light.hlsl"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
//#define _WITH_VERTEX_LIGHTING

#define MATERIAL_ALBEDO_MAP			0x01
#define MATERIAL_SPECULAR_MAP		0x02
#define MATERIAL_NORMAL_MAP			0x04
#define MATERIAL_METALLIC_MAP		0x08
#define MATERIAL_EMISSION_MAP		0x10
#define MATERIAL_DETAIL_ALBEDO_MAP	0x20
#define MATERIAL_DETAIL_NORMAL_MAP	0x40

Texture2D gtxtAlbedoTexture : register(t6);
Texture2D gtxtSpecularTexture : register(t7);
Texture2D gtxtNormalTexture : register(t8);
Texture2D gtxtMetallicTexture : register(t9);
Texture2D gtxtEmissionTexture : register(t10);
Texture2D gtxtDetailAlbedoTexture : register(t11);
Texture2D gtxtDetailNormalTexture : register(t12);
// Shadow Map 텍스처
Texture2D gtxtShadowMap : register(t19);

// 디버깅용: Shadow Map을 float로 샘플링하기 위한 별도 선언
Texture2D<float> gtxtShadowMapFloat : register(t19);

SamplerState gssWrap : register(s0);
// Shadow Map 비교용 Sampler (깊이 비교용)
SamplerComparisonState gssShadowMap : register(s2);

struct VS_STANDARD_INPUT
{
	float3 position : POSITION;
	float2 uv : TEXCOORD;
	float3 normal : NORMAL;
	float3 tangent : TANGENT;
	float3 bitangent : BITANGENT;
};

struct VS_STANDARD_OUTPUT
{
	float4 position : SV_POSITION;
	float3 positionW : POSITION;
	float3 normalW : NORMAL;
	float3 tangentW : TANGENT;
	float3 bitangentW : BITANGENT;
	float2 uv : TEXCOORD;
    float4 positionLightSpace : TEXCOORD1; // Shadow Map 좌표 계산용
};

VS_STANDARD_OUTPUT VSStandard(VS_STANDARD_INPUT input)
{
	VS_STANDARD_OUTPUT output;

	output.positionW = (float3)mul(float4(input.position, 1.0f), gmtxGameObject);
	output.normalW = mul(input.normal, (float3x3)gmtxGameObject);
	output.tangentW = (float3)mul(float4(input.tangent, 1.0f), gmtxGameObject);
	output.bitangentW = (float3)mul(float4(input.bitangent, 1.0f), gmtxGameObject);
	output.position = mul(mul(float4(output.positionW, 1.0f), gmtxView), gmtxProjection);
	output.uv = input.uv;
    
    // Light Space Position 계산 (Shadow Map 좌표)
    output.positionLightSpace = mul(float4(output.positionW, 1.0f), gmtxLightViewProjection);

	return(output);
}

float4 PSStandard(VS_STANDARD_OUTPUT input) : SV_TARGET
{
    float4 cAlbedoColor = float4(0.0f, 0.0f, 0.0f, 1.0f);
    float4 cSpecularColor = float4(0.0f, 0.0f, 0.0f, 1.0f);
    float4 cNormalColor = float4(0.0f, 0.0f, 0.0f, 1.0f);
    float4 cMetallicColor = float4(0.0f, 0.0f, 0.0f, 1.0f);
    float4 cEmissionColor = float4(0.0f, 0.0f, 0.0f, 1.0f);

    if (gnTexturesMask & MATERIAL_ALBEDO_MAP)
        cAlbedoColor = gtxtAlbedoTexture.Sample(gssWrap, input.uv);
    if (gnTexturesMask & MATERIAL_SPECULAR_MAP)
        cSpecularColor = gtxtSpecularTexture.Sample(gssWrap, input.uv);
    if (gnTexturesMask & MATERIAL_NORMAL_MAP)
        cNormalColor = gtxtNormalTexture.Sample(gssWrap, input.uv);
    if (gnTexturesMask & MATERIAL_METALLIC_MAP)
        cMetallicColor = gtxtMetallicTexture.Sample(gssWrap, input.uv);
    if (gnTexturesMask & MATERIAL_EMISSION_MAP)
        cEmissionColor = gtxtEmissionTexture.Sample(gssWrap, input.uv);

    float4 cIllumination = float4(1.0f, 1.0f, 1.0f, 1.0f);
    float4 cColor = cAlbedoColor + cSpecularColor + cEmissionColor;
    
    // Shadow Map 좌표 변환 및 비교
    float shadow = 1.0f; // 기본값: 그림자 없음
    
    // w 값이 0 이하이면 뒤에 있는 것이므로 그림자 없음
    if (input.positionLightSpace.w > 0.0f)
    {
        float3 projCoords = input.positionLightSpace.xyz / input.positionLightSpace.w;
        projCoords.xy = projCoords.xy * 0.5f + 0.5f; // [-1, 1] -> [0, 1]
        projCoords.y = 1.0f - projCoords.y; // Y축 뒤집기
        
        // 범위 체크
        if (projCoords.x > 0.0f && projCoords.x < 1.0f &&
            projCoords.y > 0.0f && projCoords.y < 1.0f &&
            projCoords.z > 0.0f && projCoords.z < 1.0f)
        {
            // 디버깅: Shadow Map 깊이 값 직접 확인
            float shadowMapDepth = gtxtShadowMapFloat.SampleLevel(gssWrap, projCoords.xy, 0);
            
            // 디버깅 모드: Shadow Map 깊이 값 시각화
            // 주석 해제하면 Shadow Map 깊이 값이 보임 (0=검은색=가까움, 1=흰색=멀음)
            //return float4(shadowMapDepth, shadowMapDepth, shadowMapDepth, 1.0f);
            
            // 실제 그림자 계산
            float currentDepth = projCoords.z;
            float bias = 0.005f;
            shadow = gtxtShadowMap.SampleCmpLevelZero(gssShadowMap, projCoords.xy, currentDepth - bias);
            
            // 디버깅: shadow 값 확인
            // 주석 해제하면 그림자 여부가 보임 (0=검은색=그림자, 1=흰색=그림자없음)
            //return float4(shadow, shadow, shadow, 1.0f);
            
            // 디버깅: currentDepth와 shadowMapDepth 비교
            // 주석 해제하면 깊이 비교 결과가 보임
            //if (currentDepth <= shadowMapDepth + bias)
            //    return float4(0.0f, 0.0f, 0.0f, 1.0f); // 검은색 (그림자)
            //else
            //    return float4(1.0f, 1.0f, 1.0f, 1.0f); // 흰색 (그림자 없음)
            
            // 디버깅: 모든 값 확인
            //float r = shadowMapDepth; // 빨간색 = Shadow Map 깊이 (1.0이면 문제)
            //float g = currentDepth; // 초록색 = 현재 깊이
            //float b = (currentDepth <= shadowMapDepth + bias) ? 1.0f : 0.0f; // 파란색 = 비교 결과
            //return float4(r, g, b, 1.0f);
        }
        // 범위 밖이면 shadow = 1.0f 유지 (그림자 없음)
    }
    
    // 그림자 적용
    float shadowFactor = lerp(0.3f, 1.0f, shadow);
    
    if (gnTexturesMask & MATERIAL_NORMAL_MAP)
    {
        float3 normalW = input.normalW;
        float3x3 TBN = float3x3(normalize(input.tangentW), normalize(input.bitangentW), normalize(input.normalW));
        float3 vNormal = normalize(cNormalColor.rgb * 2.0f - 1.0f);
        normalW = normalize(mul(vNormal, TBN));
        cIllumination = Lighting(input.positionW, normalW);
        cColor = lerp(cColor, cIllumination, 0.5f);
    }
    
    // 그림자 적용
    cColor *= shadowFactor;

    return (cColor);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
struct VS_SKYBOX_CUBEMAP_INPUT
{
	float3 position : POSITION;
};

struct VS_SKYBOX_CUBEMAP_OUTPUT
{
	float3	positionL : POSITION;
	float4	position : SV_POSITION;
};

VS_SKYBOX_CUBEMAP_OUTPUT VSSkyBox(VS_SKYBOX_CUBEMAP_INPUT input)
{
	VS_SKYBOX_CUBEMAP_OUTPUT output;

	output.position = mul(mul(mul(float4(input.position, 1.0f), gmtxGameObject), gmtxView), gmtxProjection);
	output.positionL = input.position;

	return(output);
}

TextureCube gtxtSkyCubeTexture : register(t13);
SamplerState gssClamp : register(s1);

float4 PSSkyBox(VS_SKYBOX_CUBEMAP_OUTPUT input) : SV_TARGET
{
	float4 cColor = gtxtSkyCubeTexture.Sample(gssClamp, input.positionL);

	return(cColor);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
struct VS_SPRITE_TEXTURED_INPUT
{
	float3 position : POSITION;
	float2 uv : TEXCOORD;
};

struct VS_SPRITE_TEXTURED_OUTPUT
{
	float4 position : SV_POSITION;
	float2 uv : TEXCOORD;
};

VS_SPRITE_TEXTURED_OUTPUT VSTextured(VS_SPRITE_TEXTURED_INPUT input)
{
	VS_SPRITE_TEXTURED_OUTPUT output;

	output.position = mul(mul(mul(float4(input.position, 1.0f), gmtxGameObject), gmtxView), gmtxProjection);
	output.uv = input.uv;

	return(output);
}

/*
float4 PSTextured(VS_SPRITE_TEXTURED_OUTPUT input, uint nPrimitiveID : SV_PrimitiveID) : SV_TARGET
{
	float4 cColor;
	if (nPrimitiveID < 2)
		cColor = gtxtTextures[0].Sample(gWrapSamplerState, input.uv);
	else if (nPrimitiveID < 4)
		cColor = gtxtTextures[1].Sample(gWrapSamplerState, input.uv);
	else if (nPrimitiveID < 6)
		cColor = gtxtTextures[2].Sample(gWrapSamplerState, input.uv);
	else if (nPrimitiveID < 8)
		cColor = gtxtTextures[3].Sample(gWrapSamplerState, input.uv);
	else if (nPrimitiveID < 10)
		cColor = gtxtTextures[4].Sample(gWrapSamplerState, input.uv);
	else
		cColor = gtxtTextures[5].Sample(gWrapSamplerState, input.uv);
	float4 cColor = gtxtTextures[NonUniformResourceIndex(nPrimitiveID/2)].Sample(gWrapSamplerState, input.uv);

	return(cColor);
}
*/

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// Terrain Shader
Texture2D gtxtTerrainTexture : register(t14);
Texture2D gtxtDetailTexture : register(t15);
Texture2D gtxtAlphaTexture : register(t16);
Texture2D gtxtAlphaTextures[] : register(t17);

float4 PSTextured(VS_SPRITE_TEXTURED_OUTPUT input) : SV_TARGET
{
	float4 cColor = gtxtTerrainTexture.Sample(gssWrap, input.uv);

	return(cColor);
}

struct VS_TERRAIN_INPUT
{
	float3 position : POSITION;
	float4 color : COLOR;
	float2 uv0 : TEXCOORD0;
	float2 uv1 : TEXCOORD1;
};

//struct VS_TERRAIN_OUTPUT
//{
//	float4 position : SV_POSITION;
//	float4 color : COLOR;
//	float2 uv0 : TEXCOORD0;
//	float2 uv1 : TEXCOORD1;
//};

//VS_TERRAIN_OUTPUT VSTerrain(VS_TERRAIN_INPUT input)
//{
//	VS_TERRAIN_OUTPUT output;

//	output.position = mul(mul(mul(float4(input.position, 1.0f), gmtxGameObject), gmtxView), gmtxProjection);
//	output.color = input.color;
//	output.uv0 = input.uv0;
//	output.uv1 = input.uv1;

//	return(output);
//}

// ========== Tessellation을 위한 구조체 ==========
// Hull Shader Input (VS에서 출력)
struct HS_TERRAIN_INPUT
{
    float4 position : SV_POSITION; // 월드 공간 위치
    float4 color : COLOR;
    float2 uv0 : TEXCOORD0;
    float2 uv1 : TEXCOORD1;
};

// Hull Shader Output (HS에서 출력, DS로 전달)
struct HS_TERRAIN_OUTPUT
{
    float4 position : SV_POSITION;
    float4 color : COLOR;
    float2 uv0 : TEXCOORD0;
    float2 uv1 : TEXCOORD1;
};

// Hull Shader Constant Output (테셀레이션 팩터 전달)
struct HS_CONSTANT_OUTPUT
{
    float EdgeTessFactor[4] : SV_TessFactor;
    float InsideTessFactor[2] : SV_InsideTessFactor;
};

// Domain Shader Output (DS에서 출력, PS로 전달)
struct DS_TERRAIN_OUTPUT
{
    float4 position : SV_POSITION;
    float4 color : COLOR;
    float2 uv0 : TEXCOORD0;
    float2 uv1 : TEXCOORD1;
    float tessFactor : TEXCOORD2; // Tessellation Factor 추가
    float4 positionLightSpace : TEXCOORD3; // Shadow Map 좌표 계산용 추가
    
};

// ========== Vertex Shader 수정 ==========
// VS는 Patch Control Point로 변환 (월드 변환만 수행)
HS_TERRAIN_INPUT VSTerrain(VS_TERRAIN_INPUT input)
{
    HS_TERRAIN_INPUT output;
    
    // 월드 변환만 수행 (뷰/프로젝션은 Domain Shader에서)
    output.position = mul(float4(input.position, 1.0f), gmtxGameObject);
    output.color = input.color;
    output.uv0 = input.uv0;
    output.uv1 = input.uv1;
    
    return (output);
}

// ========== Hull Shader ==========
[domain("quad")]
[partitioning("fractional_even")]
[outputtopology("triangle_cw")]
[outputcontrolpoints(4)]
[patchconstantfunc("HSTerrainConstant")]
HS_TERRAIN_OUTPUT HSTerrain(InputPatch<HS_TERRAIN_INPUT, 4> input,
                            uint uCPID : SV_OutputControlPointID)
{
    HS_TERRAIN_OUTPUT output;
    
    // Control Point 데이터 그대로 전달
    output.position = input[uCPID].position;
    output.color = input[uCPID].color;
    output.uv0 = input[uCPID].uv0;
    output.uv1 = input[uCPID].uv1;
    
    return (output);
}

// ========== Hull Shader Constant Function ==========
HS_CONSTANT_OUTPUT HSTerrainConstant(InputPatch<HS_TERRAIN_INPUT, 4> input)
{
    HS_CONSTANT_OUTPUT output;
    
    // 패치 중심점 계산
    float3 patchCenter = (input[0].position.xyz + input[1].position.xyz +
                          input[2].position.xyz + input[3].position.xyz) * 0.25f;
    
    // 카메라로부터의 거리 계산
    float3 toCamera = gvCameraPosition - patchCenter;
    float distance = length(toCamera);
    
    // 거리 기반 Tessellation Factor 계산
    float tessFactor = lerp(
        gfMaxTessellationFactor,
        gfMinTessellationFactor,
        saturate(distance / gfTessellationDistance)
    );
    
    // Edge와 Inside Tessellation Factor 설정
    //4개
    output.EdgeTessFactor[0] = tessFactor;
    output.EdgeTessFactor[1] = tessFactor;
    output.EdgeTessFactor[2] = tessFactor;
    output.EdgeTessFactor[3] = tessFactor;
    //2개
    output.InsideTessFactor[0] = tessFactor;
    output.InsideTessFactor[1] = tessFactor;
    
    return (output);
}

[domain("quad")]
DS_TERRAIN_OUTPUT DSTerrain(HS_CONSTANT_OUTPUT input,
                            float2 uv : SV_DomainLocation,
                            const OutputPatch<HS_TERRAIN_OUTPUT, 4> patch)
{
    DS_TERRAIN_OUTPUT output;
    
    // ========== 각 Control Point의 거리 기반으로 Factor 계산 ==========
    float baseHeightScale = 100.0f;
    float baseNoiseScale = 0.8f;
    
    // 각 Control Point의 거리를 기반으로 Factor 계산
    float3 toCamera0 = gvCameraPosition - patch[0].position.xyz;
    float3 toCamera1 = gvCameraPosition - patch[1].position.xyz;
    float3 toCamera2 = gvCameraPosition - patch[2].position.xyz;
    float3 toCamera3 = gvCameraPosition - patch[3].position.xyz;
    
    float distance0 = length(toCamera0);
    float distance1 = length(toCamera1);
    float distance2 = length(toCamera2);
    float distance3 = length(toCamera3);
    
    // 각 Control Point의 Tessellation Factor 계산
    float tessFactor0 = lerp(gfMaxTessellationFactor, gfMinTessellationFactor, saturate(distance0 / gfTessellationDistance));
    float tessFactor1 = lerp(gfMaxTessellationFactor, gfMinTessellationFactor, saturate(distance1 / gfTessellationDistance));
    float tessFactor2 = lerp(gfMaxTessellationFactor, gfMinTessellationFactor, saturate(distance2 / gfTessellationDistance));
    float tessFactor3 = lerp(gfMaxTessellationFactor, gfMinTessellationFactor, saturate(distance3 / gfTessellationDistance));
    
    // 각 Control Point의 normalizedFactor 계산
    float normalizedFactor0 = saturate((tessFactor0 - 1.0f) / 63.0f);
    float normalizedFactor1 = saturate((tessFactor1 - 1.0f) / 63.0f);
    float normalizedFactor2 = saturate((tessFactor2 - 1.0f) / 63.0f);
    float normalizedFactor3 = saturate((tessFactor3 - 1.0f) / 63.0f);
    
    // 각 Control Point의 높이 스케일 계산
    float heightScale0 = baseHeightScale * normalizedFactor0;
    float heightScale1 = baseHeightScale * normalizedFactor1;
    float heightScale2 = baseHeightScale * normalizedFactor2;
    float heightScale3 = baseHeightScale * normalizedFactor3;
    
    float noiseScale0 = baseNoiseScale * normalizedFactor0;
    float noiseScale1 = baseNoiseScale * normalizedFactor1;
    float noiseScale2 = baseNoiseScale * normalizedFactor2;
    float noiseScale3 = baseNoiseScale * normalizedFactor3;
    // ============================================
    
    // 각 Control Point의 높이 계산 (노이즈 추가)
    // 노이즈 함수
    float noise0 = frac(sin(dot(patch[0].uv0, float2(12.9898, 78.233))) * 43758.5453);
    float noise1 = frac(sin(dot(patch[1].uv0, float2(12.9898, 78.233))) * 43758.5453);
    float noise2 = frac(sin(dot(patch[2].uv0, float2(12.9898, 78.233))) * 43758.5453);
    float noise3 = frac(sin(dot(patch[3].uv0, float2(12.9898, 78.233))) * 43758.5453);
    
    // Height Map 샘플링
    float heightSample0 = gtxtAlphaTexture.SampleLevel(gssWrap, patch[0].uv0, 0).r;
    float heightSample1 = gtxtAlphaTexture.SampleLevel(gssWrap, patch[1].uv0, 0).r;
    float heightSample2 = gtxtAlphaTexture.SampleLevel(gssWrap, patch[2].uv0, 0).r;
    float heightSample3 = gtxtAlphaTexture.SampleLevel(gssWrap, patch[3].uv0, 0).r;
    
    // 노이즈 추가 (각 Control Point마다 다른 변형, Factor에 따라 조정됨)
    heightSample0 += (noise0 - 0.5f) * noiseScale0;
    heightSample1 += (noise1 - 0.5f) * noiseScale1;
    heightSample2 += (noise2 - 0.5f) * noiseScale2;
    heightSample3 += (noise3 - 0.5f) * noiseScale3;
    
    // 높이 계산 (각 Control Point마다 다른 스케일)
    float height0 = (heightSample0 - 0.5f) * heightScale0;
    float height1 = (heightSample1 - 0.5f) * heightScale1;
    float height2 = (heightSample2 - 0.5f) * heightScale2;
    float height3 = (heightSample3 - 0.5f) * heightScale3;
    
    // 각 Control Point의 위치에 높이 적용
    float3 position0 = patch[0].position.xyz;
    position0.y += height0;
    
    float3 position1 = patch[1].position.xyz;
    position1.y += height1;
    
    float3 position2 = patch[2].position.xyz;
    position2.y += height2;
    
    float3 position3 = patch[3].position.xyz;
    position3.y += height3;
    
    // 높이가 적용된 Control Point들을 보간
    float3 positionW = lerp(
        lerp(position0, position1, uv.x),
        lerp(position2, position3, uv.x),
        uv.y
    );
    // ============================================
    
    // UV 보간
    float2 uv0 = lerp(
        lerp(patch[0].uv0, patch[1].uv0, uv.x),
        lerp(patch[2].uv0, patch[3].uv0, uv.x),
        uv.y
    );
    
    float2 uv1 = lerp(
        lerp(patch[0].uv1, patch[1].uv1, uv.x),
        lerp(patch[2].uv1, patch[3].uv1, uv.x),
        uv.y
    );
    
    // Color 보간
    float4 color = lerp(
        lerp(patch[0].color, patch[1].color, uv.x),
        lerp(patch[2].color, patch[3].color, uv.x),
        uv.y
    );
    
    // Tessellation Factor 전달
    output.tessFactor = input.EdgeTessFactor[0];
    
    // 최종 변환 (뷰/프로젝션)
    float4 position_World = float4(positionW, 1.0f);
    output.position = mul(mul(position_World, gmtxView), gmtxProjection);
    
    // Light Space Position 계산 (Shadow Map 좌표)
    output.positionLightSpace = mul(position_World, gmtxLightViewProjection);
    
    output.color = color;
    output.uv0 = uv0;
    output.uv1 = uv1;
    
    return (output);
}

// ========== Pixel Shader 수정 ==========
float4 PSTerrain(DS_TERRAIN_OUTPUT input) : SV_TARGET
{
    // Tessellation Factor를 색상으로 표시
    // Factor 범위: 1.0 ~ 64.0
    float normalizedFactor = (input.tessFactor - 1.0f) / 63.0f; // 0.0 ~ 1.0으로 정규화
    
    // 빨간색 = 높은 Factor
    // 초록색 = 낮은 Factor
    float4 tessColor = float4(normalizedFactor, 1.0f - normalizedFactor, 0.0f, 1.0f);
    
    float4 cBaseTexColor = gtxtTerrainTexture.Sample(gssWrap, input.uv0);
    float4 cDetailTexColor = gtxtDetailTexture.Sample(gssWrap, input.uv1);
    float4 cColor = cBaseTexColor * 0.5f + cDetailTexColor * 0.5f;
    
    // Factor 색상만 표시하려면:
    //return tessColor;
    //return (cColor);
    
     // Shadow Map 좌표 변환 및 그림자 계산
    float shadow = 1.0f; // 기본값: 그림자 없음
    
    if (input.positionLightSpace.w > 0.0f)
    {
        float3 projCoords = input.positionLightSpace.xyz / input.positionLightSpace.w;
        projCoords.xy = projCoords.xy * 0.5f + 0.5f; // [-1, 1] -> [0, 1]
        projCoords.y = 1.0f - projCoords.y; // Y축 뒤집기
        
        // 범위 체크
        if (projCoords.x > 0.0f && projCoords.x < 1.0f &&
            projCoords.y > 0.0f && projCoords.y < 1.0f &&
            projCoords.z > 0.0f && projCoords.z < 1.0f)
        {
            float currentDepth = projCoords.z;
            float bias = 0.005f;
            shadow = gtxtShadowMap.SampleCmpLevelZero(gssShadowMap, projCoords.xy, currentDepth - bias);
        }
    }
    
    // 그림자 적용
    float shadowFactor = lerp(0.0f, 1.0f, shadow);
    cColor *= shadowFactor;
    
    // 원래 색상과 혼합하려면:
    return cColor * 0.8f + tessColor * 0.2f;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// UI SHADERS
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
Texture2D gtxtUITexture : register(t0);

// VS_SPRITE_TEXTURED_INPUT and VS_SPRITE_TEXTURED_OUTPUT are already defined and are suitable for UI.

VS_SPRITE_TEXTURED_OUTPUT VS_UI(VS_SPRITE_TEXTURED_INPUT input)
{
	VS_SPRITE_TEXTURED_OUTPUT output;

    // For UI, we assume the input position is already in NDC.
    // The C++ code will provide an identity matrix for the world matrix.
	output.position = float4(input.position, 1.0f);
	output.uv = input.uv;

	return(output);
}

float4 PS_UI(VS_SPRITE_TEXTURED_OUTPUT input) : SV_TARGET
{
	return gtxtUITexture.Sample(gssWrap, input.uv);
}



//billboard shader

Texture2D gtxtBillboard : register(t17); // 단일 텍스처로 변경

//VS_BILLBOARD_INPUT
struct VS_BILLBOARD_INPUT
{
    float3 position : POSITION; // 빌보드가 생성될 월드 공간의 위치
//    float2 size : SIZE; // 빌보드 크기
//    uint type : TYPE; // 빌보드 타입
};

//GS_BILLBOARD_INPUT
struct GS_BILLBOARD_INPUT
{
    float3 position : POSITION; // VS에서 전달된 월드 공간 위치
    //float2 size : SIZE; // VS에서 전달된 크기
    //uint type : TYPE; // VS에서 전달된 타입
};

//PS_BILLBOARD_INPUT
struct PS_BILLBOARD_INPUT
{
	float4 position : SV_POSITION; // 최종 클립 공간 위치
	float2 uv : TEXCOORD;       // 텍스처 UV 좌표
};

// Billboard Vertex Shader
GS_BILLBOARD_INPUT VSBillboard(VS_BILLBOARD_INPUT input)
{
    GS_BILLBOARD_INPUT output;
    
    // ========== Domain Shader와 동일한 높이 계산 ==========
    // 지형 크기 (257 * 18.0 = 4626.0)
    float terrainWidth = 4626.0f;
    float terrainLength = 4626.0f;
    
    // 월드 좌표를 Height Map 픽셀 좌표로 변환
    float pixelX = input.position.x / 18.0f;
    float pixelZ = input.position.z / 18.0f;
    
    int heightMapSize = 257;
    
    // Domain Shader와 동일한 UV 계산
    float2 terrainUV = float2(
        pixelX / float(heightMapSize - 1),
        float(heightMapSize - 1 - pixelZ) / float(heightMapSize - 1)
    );
    
    // 카메라로부터의 거리 계산
    float3 toCamera = gvCameraPosition - input.position;
    float distance = length(toCamera);
    
    // Tessellation Factor 계산 (Domain Shader와 동일)
    float tessFactor = lerp(
        gfMaxTessellationFactor,
        gfMinTessellationFactor,
        saturate(distance / gfTessellationDistance)
    );
    
    // normalizedFactor 계산
    float normalizedFactor = saturate((tessFactor - 1.0f) / 63.0f);
    
    // 높이 스케일 계산 (Domain Shader와 동일)
    float baseHeightScale = 100.0f;
    float baseNoiseScale = 0.8f;
    float heightScale = baseHeightScale * normalizedFactor;
    float noiseScale = baseNoiseScale * normalizedFactor;
    
    // 노이즈 계산 (Domain Shader와 동일)
    float noise = frac(sin(dot(terrainUV, float2(12.9898, 78.233))) * 43758.5453);
    
    // Height Map 샘플링 (Domain Shader와 동일)
    float heightSample = gtxtAlphaTexture.SampleLevel(gssWrap, terrainUV, 0).r;
    
    // 노이즈 추가 (Domain Shader와 동일)
    heightSample += (noise - 0.5f) * noiseScale;
    
    // 최종 높이 계산 (Domain Shader와 동일)
    float additionalHeight = (heightSample - 0.5f) * heightScale;
    
    // 빌보드 위치 조정
    float3 adjustedPosition = input.position;
    adjustedPosition.y += additionalHeight;
    // ============================================
    
    output.position = adjustedPosition;
    return output;
}


//Geometry Shader
[maxvertexcount(4)]
void GSBillboard(point GS_BILLBOARD_INPUT input[1], inout TriangleStream<PS_BILLBOARD_INPUT> outputStream)
{
    // 빌보드의 크기 (가로, 세로)
    float2 size = float2(5.0f, 5.0f);

    // 카메라의 Up 벡터와 Right 벡터를 뷰 역행렬에서 추출
    // gmtxInverseView는 cbCameraInfo에 정의됨
	float3 up = normalize(gmtxInverseView._21_22_23);
	float3 right = normalize(gmtxInverseView._11_12_13);

    // 사각형의 네 꼭짓점 위치 계산
	float3 positions[4];
	positions[0] = input[0].position + (-right * size.x) + (up * size.y); // Top-Left
	positions[1] = input[0].position + (right * size.x) + (up * size.y);  // Top-Right
	positions[2] = input[0].position + (-right * size.x) - (up * size.y); // Bottom-Left
	positions[3] = input[0].position + (right * size.x) - (up * size.y);  // Bottom-Right

    // UV 좌표
	float2 uvs[4] =
	{
		float2(0.0f, 0.0f),
		float2(1.0f, 0.0f),
		float2(0.0f, 1.0f),
		float2(1.0f, 1.0f)
	};

	PS_BILLBOARD_INPUT output;
	
    // 4개의 정점을 Triangle Strip으로 출력
	[unroll]
	for (int i = 0; i < 4; i++)
	{
		output.position = float4(positions[i], 1.0f); // 월드 변환이 이미 적용된 꼭지점이므로 gmtxGameObject 곱셈 제거
		output.position = mul(output.position, gmtxView);
		output.position = mul(output.position, gmtxProjection);
		output.uv = uvs[i];
		outputStream.Append(output);
	}
	
	outputStream.RestartStrip();
}

//-------------------------------------------------------------------------------------------------------------------------------------------------
// Pixel Shader: 텍스처를 샘플링하고 알파값이 낮은 픽셀을 버립니다.
//-------------------------------------------------------------------------------------------------------------------------------------------------
float4 PSBillboard(PS_BILLBOARD_INPUT input) : SV_TARGET
{
	float4 color = gtxtBillboard.Sample(gssWrap, input.uv); // gssWrap (s0) 샘플러 재사용
    
	// Alpha Test
	clip(color.a - 0.1f);
	
	return color;
}

// 물 셰이더
Texture2D gtxtWaterTexture : register(t18); // 물 텍스처

struct VS_WATER_INPUT
{
    float3 position : POSITION;
    float2 uv : TEXCOORD;
};

struct VS_WATER_OUTPUT
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
    float3 positionW : POSITION;
};

// 물 Vertex Shader (텍스처 이동 효과 + 타일링 포함)
VS_WATER_OUTPUT VSWater(VS_WATER_INPUT input)
{
    VS_WATER_OUTPUT output;
	
    output.positionW = (float3) mul(float4(input.position, 1.0f), gmtxGameObject);
    output.position = mul(mul(float4(output.positionW, 1.0f), gmtxView), gmtxProjection);
	
	// 타일링: UV 좌표를 곱해서 텍스처를 반복
	// 값이 클수록 더 많이 반복됨
    float fTileScale = 80.0f; // 타일링 배수
    float2 tiledUV = input.uv * fTileScale;
	
	// 시간에 따라 UV 이동 (물 효과)
    float2 uvOffset1 = float2(gfTime * 0.1f, gfTime * 0.05f); // 느린 대각선 이동
    float2 uvOffset2 = float2(gfTime * 0.15f, -gfTime * 0.08f); // 빠른 반대 방향 이동
	
	// 타일링된 UV에 오프셋 적용
    output.uv = tiledUV + uvOffset1 + uvOffset2 * 0.5f;
	
    return output;
}

// 물 Pixel Shader (간단 버전)
float4 PSWater(VS_WATER_OUTPUT input) : SV_TARGET
{
	// 물 텍스처 샘플링
    float4 cWaterColor = gtxtWaterTexture.Sample(gssWrap, input.uv);
	
	// 물 느낌을 위해 약간의 파란색 틴트 추가
    cWaterColor.rgb = lerp(cWaterColor.rgb, float3(0.3f, 0.5f, 0.8f), 0.3f);
	
	// 알파 값 조정 (반투명 효과)
    cWaterColor.a = 0.7f;
	
    return cWaterColor;
}

//-------------------------------------------------------------------------------------------------------------------------------------------------
// Debug Shader for AABB Wireframe Rendering
//-------------------------------------------------------------------------------------------------------------------------------------------------

struct VS_DEBUG_INPUT
{
    float3 position : POSITION;
};

struct PS_DEBUG_INPUT
{
    float4 position : SV_POSITION;
};

PS_DEBUG_INPUT VSDebug(VS_DEBUG_INPUT input)
{
    PS_DEBUG_INPUT output;
    
    // 월드 변환 적용
    float4 positionW = mul(float4(input.position, 1.0f), gmtxGameObject);
    // 뷰/프로젝션 변환 적용
    output.position = mul(mul(positionW, gmtxView), gmtxProjection);
    
    return output;
}

float4 PSDebug(PS_DEBUG_INPUT input) : SV_TARGET
{
    // 고정 색상 반환 (빨간색)
    return float4(1.0f, 0.0f, 0.0f, 1.0f);
}


//-------------------------------------------------------------------------------------------------------------------------------------------------
// 스파클 셰이더
struct VS_SPARKLE_INPUT
{
    float3 position : POSITION; // 월드 좌표 점 위치
};

struct GS_SPARKLE_INPUT
{
    float3 position : POSITION; // VS에서 전달된 월드 공간 위치
    float sizeMultiplier : TEXCOORD0; // VS에서 계산한 크기 배율
};

struct PS_SPARKLE_INPUT
{
    float4 position : SV_POSITION; // 최종 클립 공간 위치
    float2 uv : TEXCOORD; // 텍스처 UV 좌표
};

// Vertex Shader: 위치, 크기 계산까지
GS_SPARKLE_INPUT VSSparkle(VS_SPARKLE_INPUT input)
{
    GS_SPARKLE_INPUT output;
    output.position = input.position;
	
	// 거리 기반 크기 계산
    float3 toCenter = input.position - gvSparkleCenter;
    float distance = length(toCenter);
    float distanceRatio = saturate(distance / gfSparkleMaxDistance);
    
    // 크기 배율: 중심에서 크고(1.0), 멀어질수록 작아짐(0.01)
    output.sizeMultiplier = lerp(1.0f, 0.01f, distanceRatio);
   
	return output;
}

// Geometry Shader: 점을 사각형으로 확장
[maxvertexcount(4)]
void GSSparkle(point GS_SPARKLE_INPUT input[1], inout TriangleStream<PS_SPARKLE_INPUT> outputStream)
{
    // VS에서 계산한 크기 사용
    float baseSize = 0.8f;
    float2 size = float2(baseSize * input[0].sizeMultiplier,
                         baseSize * input[0].sizeMultiplier);
    // 카메라 방향 벡터 추출
    float3 up = normalize(gmtxInverseView._21_22_23);
    float3 right = normalize(gmtxInverseView._11_12_13);
    
    // 사각형의 네 꼭짓점 계산
    float3 positions[4];
    positions[0] = input[0].position + (-right * size.x) + (up * size.y); // Top-Left
    positions[1] = input[0].position + (right * size.x) + (up * size.y); // Top-Right
    positions[2] = input[0].position + (-right * size.x) - (up * size.y); // Bottom-Left
    positions[3] = input[0].position + (right * size.x) - (up * size.y); // Bottom-Right
    
    // UV 좌표
    float2 uvs[4] =
    {
        float2(0.0f, 0.0f),
        float2(1.0f, 0.0f),
        float2(0.0f, 1.0f),
        float2(1.0f, 1.0f)
    };
    
    PS_SPARKLE_INPUT output;
    
    // 4개 정점을 Triangle Strip으로 출력
    [unroll]
    for (int i = 0; i < 4; i++)
    {
        output.position = float4(positions[i], 1.0f);
        output.position = mul(output.position, gmtxView);
        output.position = mul(output.position, gmtxProjection);
        output.uv = uvs[i];
        outputStream.Append(output);
    }
    
    outputStream.RestartStrip();
}

// Pixel Shader: 단순 색상 출력
float4 PSSparkle(PS_SPARKLE_INPUT input) : SV_TARGET
{
    // 임시로 흰색 출력 
	// (나중에 텍스처나 그라데이션으로 변경)
    return float4(1.0f, 0.0f, 0.0f, 1.0f);
}