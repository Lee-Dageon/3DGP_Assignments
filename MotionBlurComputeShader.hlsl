//-----------------------------------------------------------------------------
// Motion Blur Compute Shader (프레임 차감법)
//-----------------------------------------------------------------------------

// 상수 버퍼: 화면 해상도, 블렌딩 비율 등
cbuffer cbMotionBlurInfo : register(b0)
{
    uint2 gScreenSize : packoffset(c0); // 화면 해상도 (width, height)
    float gBlendFactor : packoffset(c0.z); // 현재 프레임 가중치 (0.0 ~ 1.0)
    float gTime : packoffset(c0.w); // 시간
};

// 현재 프레임 (중간 렌더 타겟) - 읽기용
Texture2D<float4> gCurrentFrame : register(t0);

// 이전 프레임 (히스토리 버퍼) - 읽기용
Texture2D<float4> gHistoryBuffer : register(t1);

// 출력 텍스처 (블렌딩된 결과) - 쓰기용
RWTexture2D<float4> gOutputTexture : register(u0);

// 히스토리 버퍼 업데이트용 (다음 프레임을 위해) - 쓰기용
RWTexture2D<float4> gHistoryBufferOut : register(u1);

// 샘플러
SamplerState gSamplerState : register(s0);

// 스레드 그룹 크기 (8x8 = 64 스레드)
[numthreads(8, 8, 1)]
void CSTemporalMotionBlur(uint3 dispatchThreadID : SV_DispatchThreadID)
{
    // 화면 범위 체크
    if (dispatchThreadID.x >= gScreenSize.x || dispatchThreadID.y >= gScreenSize.y)
    {
        return;
    }

    // 현재 픽셀 위치
    uint2 pixelPos = dispatchThreadID.xy;
    
    // UV 좌표 계산 (0.0 ~ 1.0)
    float2 uv = (pixelPos + 0.5f) / gScreenSize;
    
    // 현재 프레임 샘플링
    float4 currentColor = gCurrentFrame.SampleLevel(gSamplerState, uv, 0);
    
    // 이전 프레임 샘플링
    float4 historyColor = gHistoryBuffer.SampleLevel(gSamplerState, uv, 0);
    
    // 블렌딩 (현재 프레임이 더 높은 가중치)
    // gBlendFactor가 높을수록 현재 프레임 비율이 높음
    // 예: gBlendFactor = 0.7이면 70% 현재 프레임, 30% 이전 프레임
    float4 blendedColor = lerp(historyColor, currentColor, gBlendFactor);
    
    // 출력 텍스처에 쓰기
    gOutputTexture[pixelPos] = blendedColor;
    
    // 히스토리 버퍼 업데이트 (다음 프레임을 위해)
    gHistoryBufferOut[pixelPos] = blendedColor;
}