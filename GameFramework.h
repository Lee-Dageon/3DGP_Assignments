#pragma once

#define FRAME_BUFFER_WIDTH		1200
#define FRAME_BUFFER_HEIGHT		800

#include "Timer.h"
#include "Player.h"
#include "Scene.h"
#include "ShadowMapShader.h"

enum class GameState
{
	MainMenu,
	GameMode
};

class CGameFramework
{
public:
	CGameFramework();
	~CGameFramework();

	bool OnCreate(HINSTANCE hInstance, HWND hMainWnd);
	void OnDestroy();

	void CreateSwapChain();
	void CreateDirect3DDevice();
	void CreateCommandQueueAndList();

	void CreateRtvAndDsvDescriptorHeaps();

	void CreateRenderTargetViews();
	void CreateDepthStencilView();

	void ChangeSwapChainState();
	void CreateIntermediateRenderTarget();
	void CreateIntermediateRenderTargetSRV(); // SRV 생성 함수
	void CreateHistoryBuffer();  // 히스토리 버퍼 생성 함수
	void CreateComputeRootSignature();  // Compute Root Signature 생성 함수
	void CreateComputePipelineState();  // Compute Pipeline State 생성 함수 추가
	void CreateMotionBlurConstantBuffer();  // 상수 버퍼 생성 함수 추가
	
	// 모션 블러 상수 버퍼 구조체
	struct MotionBlurConstantBuffer
	{
		UINT gScreenSize[2];      // 화면 해상도 (width, height)
		float gBlendFactor;       // 현재 프레임 가중치 (0.0 ~ 1.0)
	};

	void CreateShadowMap();  // Shadow Map 생성 함수
	void CreateShadowMapConstantBuffer();  // Shadow Map 상수 버퍼 생성
	void UpdateShadowMapMatrices();        // Light의 관점 행렬 계산 및 업데이트

	// 
	ID3D12Resource* GetShadowMapConstantBuffer() const { return m_pd3dcbShadowMap; }
	D3D12_GPU_DESCRIPTOR_HANDLE GetShadowMapSrvGPUDescriptorHandle() const { return m_d3dShadowMapSrvGPUDescriptorHandle; }
	
	void RenderShadowMap();  // Shadow Map 렌더링 패스
	// Shadow Map 상수 버퍼 구조체
	struct ShadowMapConstantBuffer
	{
		XMFLOAT4X4 m_xmf4x4LightView;        // Light의 관점에서 뷰 행렬
		XMFLOAT4X4 m_xmf4x4LightProjection;  // Light의 관점에서 프로젝션 행렬
		XMFLOAT4X4 m_xmf4x4LightViewProjection;  // Light의 뷰*프로젝션 행렬
		XMFLOAT3 m_xmf3LightDirection;       // Light 방향
		float m_fShadowMapSize;
	};

	//  Getter for ShadowMapShader
	CShadowMapShader* GetShadowMapShader() { return m_pShadowMapShader; }

	void CreateOutputTexture();  // 출력 텍스처 생성 함수 추가

    void BuildObjects();
    void ReleaseObjects();

    void ProcessInput();
    void AnimateObjects();
    void FrameAdvance();

	void WaitForGpuComplete();
	void MoveToNextFrame();

	GameState GetGameState() { return m_GameState; }
	void SetGameState(GameState gameState) { m_GameState = gameState; }
	CPlayer* GetPlayer() { return m_pPlayer; }
public:
	CCamera* GetCamera() { return m_pCamera; }

	void OnProcessingMouseMessage(HWND hWnd, UINT nMessageID, WPARAM wParam, LPARAM lParam);
	void OnProcessingKeyboardMessage(HWND hWnd, UINT nMessageID, WPARAM wParam, LPARAM lParam);
	LRESULT CALLBACK OnProcessingWindowMessage(HWND hWnd, UINT nMessageID, WPARAM wParam, LPARAM lParam);

protected:
	CShadowMapShader* m_pShadowMapShader = NULL;

private:
	HINSTANCE					m_hInstance;
	HWND						m_hWnd; 

	int							m_nWndClientWidth;
	int							m_nWndClientHeight;
        
	IDXGIFactory4				*m_pdxgiFactory = NULL;
	IDXGISwapChain3				*m_pdxgiSwapChain = NULL;
	ID3D12Device				*m_pd3dDevice = NULL;

	bool						m_bMsaa4xEnable = false;
	UINT						m_nMsaa4xQualityLevels = 0;

	static const UINT			m_nSwapChainBuffers = 2;
	UINT						m_nSwapChainBufferIndex;

	ID3D12Resource				*m_ppd3dSwapChainBackBuffers[m_nSwapChainBuffers];
	ID3D12DescriptorHeap		*m_pd3dRtvDescriptorHeap = NULL;

	ID3D12Resource				*m_pd3dDepthStencilBuffer = NULL;
	ID3D12DescriptorHeap		*m_pd3dDsvDescriptorHeap = NULL;

	ID3D12CommandAllocator		*m_pd3dCommandAllocator = NULL;
	ID3D12CommandQueue			*m_pd3dCommandQueue = NULL;
	ID3D12GraphicsCommandList	*m_pd3dCommandList = NULL;

	ID3D12Fence					*m_pd3dFence = NULL;
	UINT64						m_nFenceValues[m_nSwapChainBuffers];
	HANDLE						m_hFenceEvent;

	// 중간 렌더 타겟 (모션 블러용)
	ID3D12Resource				*m_pd3dIntermediateRenderTarget = NULL;
	D3D12_CPU_DESCRIPTOR_HANDLE	m_d3dIntermediateRtvCPUDescriptorHandle;
	D3D12_GPU_DESCRIPTOR_HANDLE	m_d3dIntermediateSrvGPUDescriptorHandle;
	UINT							m_nIntermediateRtvDescriptorIndex = 0;
	UINT							m_nIntermediateSrvDescriptorIndex = 0;

	// 히스토리 버퍼 (이전 프레임 저장용)
	ID3D12Resource* m_pd3dHistoryBuffer = NULL;
	D3D12_GPU_DESCRIPTOR_HANDLE	m_d3dHistoryBufferSrvGPUDescriptorHandle;  // 읽기용 (SRV)
	D3D12_GPU_DESCRIPTOR_HANDLE	m_d3dHistoryBufferUavGPUDescriptorHandle; // 쓰기용 (UAV)

	// Compute Root Signature (계산 셰이더용)
	ID3D12RootSignature* m_pd3dComputeRootSignature = NULL;

	// Compute Pipeline State (계산 셰이더용)
	ID3D12PipelineState* m_pd3dComputePipelineState = NULL;
	ID3DBlob* m_pd3dComputeShaderBlob = NULL;

	// 모션 블러 상수 버퍼
	ID3D12Resource* m_pd3dcbMotionBlur = NULL;
	void* m_pcbMappedMotionBlur = NULL;

	// 출력 텍스처 (블렌딩된 결과 저장용)
	ID3D12Resource* m_pd3dOutputTexture = NULL;
	D3D12_GPU_DESCRIPTOR_HANDLE m_d3dOutputTextureUavGPUDescriptorHandle;

	// Shadow Map 관련 변수
	static const UINT m_nShadowMapWidth = 1024;
	static const UINT m_nShadowMapHeight = 1024;
	ID3D12Resource* m_pd3dShadowMap = NULL;
	D3D12_CPU_DESCRIPTOR_HANDLE m_d3dShadowMapDsvCPUDescriptorHandle;
	D3D12_GPU_DESCRIPTOR_HANDLE m_d3dShadowMapSrvGPUDescriptorHandle;
	UINT m_nShadowMapDsvDescriptorIndex = 0;
	UINT m_nShadowMapSrvDescriptorIndex = 0;

	// Shadow Map 상수 버퍼
	ID3D12Resource* m_pd3dcbShadowMap = NULL;
	ShadowMapConstantBuffer* m_pcbMappedShadowMap = NULL;

	bool m_bShadowMapFirstFrame = true;  // 첫 프레임 플래그

#if defined(_DEBUG)
	ID3D12Debug					*m_pd3dDebugController;
#endif

	CGameTimer					m_GameTimer;

	GameState					m_GameState = GameState::MainMenu;

	CScene						*m_pScene = NULL;
		CPlayer							*m_pPlayer = NULL;
		CCamera							*m_pCamera = NULL;
	

	POINT						m_ptOldCursorPos;

	_TCHAR						m_pszFrameRate[70];
};

