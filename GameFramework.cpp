//-----------------------------------------------------------------------------
// File: CGameFramework.cpp
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "GameFramework.h"

CGameFramework::CGameFramework()
{
	m_pdxgiFactory = NULL;
	m_pdxgiSwapChain = NULL;
	m_pd3dDevice = NULL;

	for (int i = 0; i < m_nSwapChainBuffers; i++) m_ppd3dSwapChainBackBuffers[i] = NULL;
	m_nSwapChainBufferIndex = 0;

	m_pd3dCommandAllocator = NULL;
	m_pd3dCommandQueue = NULL;
	m_pd3dCommandList = NULL;

	m_pd3dRtvDescriptorHeap = NULL;
	m_pd3dDsvDescriptorHeap = NULL;

	gnRtvDescriptorIncrementSize = 0;
	gnDsvDescriptorIncrementSize = 0;

	m_hFenceEvent = NULL;
	m_pd3dFence = NULL;
	for (int i = 0; i < m_nSwapChainBuffers; i++) m_nFenceValues[i] = 0;

	m_nWndClientWidth = FRAME_BUFFER_WIDTH;
	m_nWndClientHeight = FRAME_BUFFER_HEIGHT;

	m_pScene = NULL;
	m_pPlayer = NULL;

	_tcscpy_s(m_pszFrameRate, _T("2023112023 ("));
}

CGameFramework::~CGameFramework()
{
}

bool CGameFramework::OnCreate(HINSTANCE hInstance, HWND hMainWnd)
{
	m_hInstance = hInstance;
	m_hWnd = hMainWnd;

	CreateDirect3DDevice();
	CreateCommandQueueAndList();
	CreateRtvAndDsvDescriptorHeaps();
	CreateSwapChain();
	CreateDepthStencilView();

	// 중간 렌더 타겟 생성
	CreateIntermediateRenderTarget();

	CoInitialize(NULL);

	BuildObjects(); // m_pDescriptorHeap이 여기에서 생성됨

	// 중간 렌더 타겟 SRV 생성
	CreateIntermediateRenderTargetSRV();

	// 출력 텍스처 생성 UAV
	CreateOutputTexture();

	// 히스토리 버퍼 생성
	CreateHistoryBuffer();

	// Compute Root Signature 생성
	CreateComputeRootSignature();

	// Compute Pipeline State 생성
	CreateComputePipelineState();

	// 모션 블러 상수 버퍼 생성
	CreateMotionBlurConstantBuffer();

	// Shadow Map 생성
	CreateShadowMap();

	// Shadow Map 상수 버퍼 생성
	CreateShadowMapConstantBuffer();

	return(true);
}

void CGameFramework::CreateSwapChain()
{
	RECT rcClient;
	::GetClientRect(m_hWnd, &rcClient);
	m_nWndClientWidth = rcClient.right - rcClient.left;
	m_nWndClientHeight = rcClient.bottom - rcClient.top;

#ifdef _WITH_CREATE_SWAPCHAIN_FOR_HWND
	DXGI_SWAP_CHAIN_DESC1 dxgiSwapChainDesc;
	::ZeroMemory(&dxgiSwapChainDesc, sizeof(DXGI_SWAP_CHAIN_DESC1));
	dxgiSwapChainDesc.Width = m_nWndClientWidth;
	dxgiSwapChainDesc.Height = m_nWndClientHeight;
	dxgiSwapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	dxgiSwapChainDesc.SampleDesc.Count = (m_bMsaa4xEnable) ? 4 : 1;
	dxgiSwapChainDesc.SampleDesc.Quality = (m_bMsaa4xEnable) ? (m_nMsaa4xQualityLevels - 1) : 0;
	dxgiSwapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	dxgiSwapChainDesc.BufferCount = m_nSwapChainBuffers;
	dxgiSwapChainDesc.Scaling = DXGI_SCALING_NONE;
	dxgiSwapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	dxgiSwapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	dxgiSwapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

	DXGI_SWAP_CHAIN_FULLSCREEN_DESC dxgiSwapChainFullScreenDesc;
	::ZeroMemory(&dxgiSwapChainFullScreenDesc, sizeof(DXGI_SWAP_CHAIN_FULLSCREEN_DESC));
	dxgiSwapChainFullScreenDesc.RefreshRate.Numerator = 60;
	dxgiSwapChainFullScreenDesc.RefreshRate.Denominator = 1;
	dxgiSwapChainFullScreenDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	dxgiSwapChainFullScreenDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
	dxgiSwapChainFullScreenDesc.Windowed = TRUE;

	HRESULT hResult = m_pdxgiFactory->CreateSwapChainForHwnd(m_pd3dCommandQueue, m_hWnd, &dxgiSwapChainDesc, &dxgiSwapChainFullScreenDesc, NULL, (IDXGISwapChain1 **)&m_pdxgiSwapChain);
#else
	DXGI_SWAP_CHAIN_DESC dxgiSwapChainDesc;
	::ZeroMemory(&dxgiSwapChainDesc, sizeof(dxgiSwapChainDesc));
	dxgiSwapChainDesc.BufferCount = m_nSwapChainBuffers;
	dxgiSwapChainDesc.BufferDesc.Width = m_nWndClientWidth;
	dxgiSwapChainDesc.BufferDesc.Height = m_nWndClientHeight;
	dxgiSwapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	dxgiSwapChainDesc.BufferDesc.RefreshRate.Numerator = 60;
	dxgiSwapChainDesc.BufferDesc.RefreshRate.Denominator = 1;
	dxgiSwapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	dxgiSwapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	dxgiSwapChainDesc.OutputWindow = m_hWnd;
	dxgiSwapChainDesc.SampleDesc.Count = (m_bMsaa4xEnable) ? 4 : 1;
	dxgiSwapChainDesc.SampleDesc.Quality = (m_bMsaa4xEnable) ? (m_nMsaa4xQualityLevels - 1) : 0;
	dxgiSwapChainDesc.Windowed = TRUE;
	dxgiSwapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

	HRESULT hResult = m_pdxgiFactory->CreateSwapChain(m_pd3dCommandQueue, &dxgiSwapChainDesc, (IDXGISwapChain **)&m_pdxgiSwapChain);
#endif
	m_nSwapChainBufferIndex = m_pdxgiSwapChain->GetCurrentBackBufferIndex();

	hResult = m_pdxgiFactory->MakeWindowAssociation(m_hWnd, DXGI_MWA_NO_ALT_ENTER);

#ifndef _WITH_SWAPCHAIN_FULLSCREEN_STATE
	CreateRenderTargetViews();
#endif
}

void CGameFramework::CreateDirect3DDevice()
{
	HRESULT hResult;

	UINT nDXGIFactoryFlags = 0;
#if defined(_DEBUG)
	ID3D12Debug *pd3dDebugController = NULL;
	hResult = D3D12GetDebugInterface(__uuidof(ID3D12Debug), (void **)&pd3dDebugController);
	if (pd3dDebugController)
	{
		pd3dDebugController->EnableDebugLayer();
		pd3dDebugController->Release();
	}
	nDXGIFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
#endif

	hResult = ::CreateDXGIFactory2(nDXGIFactoryFlags, __uuidof(IDXGIFactory4), (void **)&m_pdxgiFactory);

	IDXGIAdapter1 *pd3dAdapter = NULL;

	for (UINT i = 0; DXGI_ERROR_NOT_FOUND != m_pdxgiFactory->EnumAdapters1(i, &pd3dAdapter); i++)
	{
		DXGI_ADAPTER_DESC1 dxgiAdapterDesc;
		pd3dAdapter->GetDesc1(&dxgiAdapterDesc);
		if (dxgiAdapterDesc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;
		if (SUCCEEDED(D3D12CreateDevice(pd3dAdapter, D3D_FEATURE_LEVEL_12_0, _uuidof(ID3D12Device), (void **)&m_pd3dDevice))) break;
	}

	if (!pd3dAdapter)
	{
		m_pdxgiFactory->EnumWarpAdapter(_uuidof(IDXGIFactory4), (void **)&pd3dAdapter);
		hResult = D3D12CreateDevice(pd3dAdapter, D3D_FEATURE_LEVEL_12_0, _uuidof(ID3D12Device), (void **)&m_pd3dDevice);
	}

	::gnCbvSrvDescriptorIncrementSize = m_pd3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	::gnRtvDescriptorIncrementSize = m_pd3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	::gnDsvDescriptorIncrementSize = m_pd3dDevice->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);

	D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS d3dMsaaQualityLevels;
	d3dMsaaQualityLevels.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	d3dMsaaQualityLevels.SampleCount = 4;
	d3dMsaaQualityLevels.Flags = D3D12_MULTISAMPLE_QUALITY_LEVELS_FLAG_NONE;
	d3dMsaaQualityLevels.NumQualityLevels = 0;
	hResult = m_pd3dDevice->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &d3dMsaaQualityLevels, sizeof(D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS));
	m_nMsaa4xQualityLevels = d3dMsaaQualityLevels.NumQualityLevels;
	m_bMsaa4xEnable = (m_nMsaa4xQualityLevels > 1) ? true : false;

	hResult = m_pd3dDevice->CreateFence(0, D3D12_FENCE_FLAG_NONE, __uuidof(ID3D12Fence), (void **)&m_pd3dFence);
	for (UINT i = 0; i < m_nSwapChainBuffers; i++) m_nFenceValues[i] = 0;

	m_hFenceEvent = ::CreateEvent(NULL, FALSE, FALSE, NULL);

	if (pd3dAdapter) pd3dAdapter->Release();
}

void CGameFramework::CreateCommandQueueAndList()
{
	HRESULT hResult;

	D3D12_COMMAND_QUEUE_DESC d3dCommandQueueDesc;
	::ZeroMemory(&d3dCommandQueueDesc, sizeof(D3D12_COMMAND_QUEUE_DESC));
	d3dCommandQueueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	d3dCommandQueueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	hResult = m_pd3dDevice->CreateCommandQueue(&d3dCommandQueueDesc, _uuidof(ID3D12CommandQueue), (void **)&m_pd3dCommandQueue);

	hResult = m_pd3dDevice->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, __uuidof(ID3D12CommandAllocator), (void **)&m_pd3dCommandAllocator);

	hResult = m_pd3dDevice->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_pd3dCommandAllocator, NULL, __uuidof(ID3D12GraphicsCommandList), (void **)&m_pd3dCommandList);
	hResult = m_pd3dCommandList->Close();
}

void CGameFramework::CreateRtvAndDsvDescriptorHeaps()
{
	D3D12_DESCRIPTOR_HEAP_DESC d3dDescriptorHeapDesc;
	::ZeroMemory(&d3dDescriptorHeapDesc, sizeof(D3D12_DESCRIPTOR_HEAP_DESC));
	d3dDescriptorHeapDesc.NumDescriptors = m_nSwapChainBuffers + 1; // +1 for intermediate render target
	d3dDescriptorHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	d3dDescriptorHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	d3dDescriptorHeapDesc.NodeMask = 0;
	HRESULT hResult = m_pd3dDevice->CreateDescriptorHeap(&d3dDescriptorHeapDesc, __uuidof(ID3D12DescriptorHeap), (void **)&m_pd3dRtvDescriptorHeap);

	d3dDescriptorHeapDesc.NumDescriptors = 1 + 1; // 1 for depth stencil + 1 for shadow map
	d3dDescriptorHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
	hResult = m_pd3dDevice->CreateDescriptorHeap(&d3dDescriptorHeapDesc, __uuidof(ID3D12DescriptorHeap), (void **)&m_pd3dDsvDescriptorHeap);
}

void CGameFramework::CreateRenderTargetViews()
{
	D3D12_CPU_DESCRIPTOR_HANDLE d3dRtvCPUDescriptorHandle = m_pd3dRtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
	for (UINT i = 0; i < m_nSwapChainBuffers; i++)
	{
		m_pdxgiSwapChain->GetBuffer(i, __uuidof(ID3D12Resource), (void **)&m_ppd3dSwapChainBackBuffers[i]);
		m_pd3dDevice->CreateRenderTargetView(m_ppd3dSwapChainBackBuffers[i], NULL, d3dRtvCPUDescriptorHandle);
		d3dRtvCPUDescriptorHandle.ptr += gnRtvDescriptorIncrementSize;
	}
}

void CGameFramework::CreateDepthStencilView()
{
	D3D12_RESOURCE_DESC d3dResourceDesc;
	d3dResourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	d3dResourceDesc.Alignment = 0;
	d3dResourceDesc.Width = m_nWndClientWidth;
	d3dResourceDesc.Height = m_nWndClientHeight;
	d3dResourceDesc.DepthOrArraySize = 1;
	d3dResourceDesc.MipLevels = 1;
	d3dResourceDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	d3dResourceDesc.SampleDesc.Count = (m_bMsaa4xEnable) ? 4 : 1;
	d3dResourceDesc.SampleDesc.Quality = (m_bMsaa4xEnable) ? (m_nMsaa4xQualityLevels - 1) : 0;
	d3dResourceDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	d3dResourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

	D3D12_HEAP_PROPERTIES d3dHeapProperties;
	::ZeroMemory(&d3dHeapProperties, sizeof(D3D12_HEAP_PROPERTIES));
	d3dHeapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;
	d3dHeapProperties.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
	d3dHeapProperties.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
	d3dHeapProperties.CreationNodeMask = 1;
	d3dHeapProperties.VisibleNodeMask = 1;

	D3D12_CLEAR_VALUE d3dClearValue;
	d3dClearValue.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	d3dClearValue.DepthStencil.Depth = 1.0f;
	d3dClearValue.DepthStencil.Stencil = 0;

	m_pd3dDevice->CreateCommittedResource(&d3dHeapProperties, D3D12_HEAP_FLAG_NONE, &d3dResourceDesc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &d3dClearValue, __uuidof(ID3D12Resource), (void **)&m_pd3dDepthStencilBuffer);

	D3D12_DEPTH_STENCIL_VIEW_DESC d3dDepthStencilViewDesc;
	::ZeroMemory(&d3dDepthStencilViewDesc, sizeof(D3D12_DEPTH_STENCIL_VIEW_DESC));
	d3dDepthStencilViewDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
	d3dDepthStencilViewDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	d3dDepthStencilViewDesc.Flags = D3D12_DSV_FLAG_NONE;

	D3D12_CPU_DESCRIPTOR_HANDLE d3dDsvCPUDescriptorHandle = m_pd3dDsvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
	m_pd3dDevice->CreateDepthStencilView(m_pd3dDepthStencilBuffer, &d3dDepthStencilViewDesc, d3dDsvCPUDescriptorHandle);
}

void CGameFramework::CreateShadowMap()
{
	// Shadow Map 텍스처 리소스 생성
	D3D12_RESOURCE_DESC d3dResourceDesc;
	::ZeroMemory(&d3dResourceDesc, sizeof(D3D12_RESOURCE_DESC));
	d3dResourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	d3dResourceDesc.Alignment = 0;
	d3dResourceDesc.Width = m_nShadowMapWidth;
	d3dResourceDesc.Height = m_nShadowMapHeight;
	d3dResourceDesc.DepthOrArraySize = 1;
	d3dResourceDesc.MipLevels = 1;
	d3dResourceDesc.Format = DXGI_FORMAT_R32_TYPELESS;  // DSV와 SRV 모두 사용 가능
	d3dResourceDesc.SampleDesc.Count = 1;
	d3dResourceDesc.SampleDesc.Quality = 0;
	d3dResourceDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
	d3dResourceDesc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

	D3D12_HEAP_PROPERTIES d3dHeapProperties;
	::ZeroMemory(&d3dHeapProperties, sizeof(D3D12_HEAP_PROPERTIES));
	d3dHeapProperties.Type = D3D12_HEAP_TYPE_DEFAULT;
	d3dHeapProperties.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
	d3dHeapProperties.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
	d3dHeapProperties.CreationNodeMask = 1;
	d3dHeapProperties.VisibleNodeMask = 1;

	D3D12_CLEAR_VALUE d3dClearValue;
	d3dClearValue.Format = DXGI_FORMAT_D32_FLOAT;
	d3dClearValue.DepthStencil.Depth = 1.0f;
	d3dClearValue.DepthStencil.Stencil = 0;

	HRESULT hResult = m_pd3dDevice->CreateCommittedResource(
		&d3dHeapProperties,
		D3D12_HEAP_FLAG_NONE,
		&d3dResourceDesc,
		D3D12_RESOURCE_STATE_DEPTH_WRITE,
		&d3dClearValue,
		__uuidof(ID3D12Resource),
		(void**)&m_pd3dShadowMap
	);

	// DSV(Depth Stencil View) 생성
	// DSV Descriptor Heap에 추가 (기존 DSV 다음 인덱스 사용)
	m_nShadowMapDsvDescriptorIndex = 1;  // 기존 Depth Stencil Buffer 다음
	m_d3dShadowMapDsvCPUDescriptorHandle = m_pd3dDsvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
	m_d3dShadowMapDsvCPUDescriptorHandle.ptr += gnDsvDescriptorIncrementSize * m_nShadowMapDsvDescriptorIndex;

	D3D12_DEPTH_STENCIL_VIEW_DESC d3dDepthStencilViewDesc;
	::ZeroMemory(&d3dDepthStencilViewDesc, sizeof(D3D12_DEPTH_STENCIL_VIEW_DESC));
	d3dDepthStencilViewDesc.Format = DXGI_FORMAT_D32_FLOAT;  // DSV는 D32_FLOAT로 읽음
	d3dDepthStencilViewDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
	d3dDepthStencilViewDesc.Flags = D3D12_DSV_FLAG_NONE;

	m_pd3dDevice->CreateDepthStencilView(
		m_pd3dShadowMap,
		&d3dDepthStencilViewDesc,
		m_d3dShadowMapDsvCPUDescriptorHandle
	);

	// SRV(Shader Resource View) 생성 (나중에 셰이더에서 Shadow Map 읽기 위해)
	// CScene의 Descriptor Heap 사용
	if (CScene::m_pDescriptorHeap)
	{
		D3D12_SHADER_RESOURCE_VIEW_DESC d3dShaderResourceViewDesc;
		::ZeroMemory(&d3dShaderResourceViewDesc, sizeof(D3D12_SHADER_RESOURCE_VIEW_DESC));
		d3dShaderResourceViewDesc.Format = DXGI_FORMAT_R32_FLOAT;  // SRV는 R32_FLOAT로 읽음
		d3dShaderResourceViewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		d3dShaderResourceViewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		d3dShaderResourceViewDesc.Texture2D.MipLevels = 1;
		d3dShaderResourceViewDesc.Texture2D.MostDetailedMip = 0;
		d3dShaderResourceViewDesc.Texture2D.PlaneSlice = 0;
		d3dShaderResourceViewDesc.Texture2D.ResourceMinLODClamp = 0.0f;

		D3D12_CPU_DESCRIPTOR_HANDLE d3dSrvCPUDescriptorHandle = CScene::m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle;
		m_pd3dDevice->CreateShaderResourceView(
			m_pd3dShadowMap,
			&d3dShaderResourceViewDesc,
			d3dSrvCPUDescriptorHandle
		);

		// GPU 핸들 저장
		m_d3dShadowMapSrvGPUDescriptorHandle = CScene::m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle;

		// 다음 SRV 위치로 이동
		CScene::m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle.ptr += gnCbvSrvDescriptorIncrementSize;
		CScene::m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle.ptr += gnCbvSrvDescriptorIncrementSize;
	}
}

void CGameFramework::CreateShadowMapConstantBuffer()
{
	// Shadow Map 상수 버퍼 생성
	UINT ncbElementBytes = ((sizeof(ShadowMapConstantBuffer) + 255) & ~255); // 256바이트 정렬
	m_pd3dcbShadowMap = ::CreateBufferResource(
		m_pd3dDevice,
		m_pd3dCommandList,
		NULL,
		ncbElementBytes,
		D3D12_HEAP_TYPE_UPLOAD,
		D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER,
		NULL
	);

	m_pd3dcbShadowMap->Map(0, NULL, (void**)&m_pcbMappedShadowMap);
}

void CGameFramework::UpdateShadowMapMatrices()
{

	if (!m_pScene || !m_pcbMappedShadowMap)
		return;

	// Directional Light 직접 접근 (Light[2])
	LIGHT* pDirectionalLight = m_pScene->GetDirectionalLight();

	// Shadow Map 크기 저장
	m_pcbMappedShadowMap->m_fShadowMapSize = (float)m_nShadowMapWidth;  // 또는 shadowMapSize 값

	//디버깅
	//// Light 정보 출력 (첫 프레임에만)
	//static bool bFirstTime = true;
	//if (bFirstTime)
	//{
	//	bFirstTime = false;
	//	char szMsg[256];
	//	sprintf_s(szMsg, "Directional Light Direction: (%.2f, %.2f, %.2f)\n",
	//		pDirectionalLight->m_xmf3Direction.x,
	//		pDirectionalLight->m_xmf3Direction.y,
	//		pDirectionalLight->m_xmf3Direction.z);
	//	OutputDebugStringA(szMsg);
	//}

	if (!pDirectionalLight->m_bEnable)
		return;

	// Light 방향 저장
	XMFLOAT3 lightDirection = pDirectionalLight->m_xmf3Direction;
	XMVECTOR vLightDirection = XMLoadFloat3(&lightDirection);
	vLightDirection = XMVector3Normalize(vLightDirection);
	XMStoreFloat3(&m_pcbMappedShadowMap->m_xmf3LightDirection, vLightDirection);

	// Light의 Up 벡터 (일반적으로 Y축 위쪽)
	XMFLOAT3 lightUp = XMFLOAT3(0.0f, 1.0f, 0.0f);
	XMVECTOR vUp = XMLoadFloat3(&lightUp);

	// Light 방향이 Y축과 거의 평행하면 다른 Up 벡터 사용
	if (abs(XMVectorGetX(XMVector3Dot(vLightDirection, vUp))) > 0.9f)
	{
		lightUp = XMFLOAT3(0.0f, 0.0f, 1.0f);  // Z축 사용
		vUp = XMLoadFloat3(&lightUp);
	}

	// 장면의 고정된 중심점 (Terrain 중심 기준)
	// Terrain 크기: 257x257, Scale: 18.0f -> 대략 2300x2300 크기
	// 중심을 원점 근처로 설정
	XMFLOAT3 sceneCenter = XMFLOAT3(2313.0f, 50.0f, 2313.0f);  // Terrain 중심
	XMVECTOR vSceneCenter = XMLoadFloat3(&sceneCenter);

	// Light가 비추는 타겟 (장면 중심)
	XMFLOAT3 lightTarget = sceneCenter;

	// Light의 위치 (타겟에서 Light 방향 반대쪽으로 충분히 멀리)
	// 뷰 행렬을 만들기 위해 충분히 멀리 떨어진 위치 설정
	XMVECTOR vLightPosition = vSceneCenter + vLightDirection * 500.0f;
	XMFLOAT3 lightPosition;
	XMStoreFloat3(&lightPosition, vLightPosition);

	// Light의 관점에서 뷰 행렬 생성
	XMMATRIX lightView = XMMatrixLookAtLH(
		XMLoadFloat3(&lightPosition),
		XMLoadFloat3(&lightTarget),
		vUp
	);
	XMStoreFloat4x4(&m_pcbMappedShadowMap->m_xmf4x4LightView, lightView);

	// Light의 관점에서 Orthographic 프로젝션 행렬 생성
	// Shadow Map이 커버할 고정된 영역 크기 (월드 공간 단위)
	// Terrain 크기를 고려하여 충분히 큰 영역 설정
	float shadowMapSize = 2500.0f;  // 너비와 높이 (장면 전체를 커버)
	float shadowMapNear = 0.1f;
	float shadowMapFar = 1000.0f;

	XMMATRIX lightProjection = XMMatrixOrthographicLH(
		shadowMapSize,  // Width
		shadowMapSize,  // Height
		shadowMapNear,  // Near
		shadowMapFar    // Far
	);
	XMStoreFloat4x4(&m_pcbMappedShadowMap->m_xmf4x4LightProjection, lightProjection);

	// Light의 뷰*프로젝션 행렬 계산
	XMMATRIX lightViewProjection = lightView * lightProjection;
	XMStoreFloat4x4(&m_pcbMappedShadowMap->m_xmf4x4LightViewProjection, lightViewProjection);
}

void CGameFramework::RenderShadowMap()
{
	if (!m_pd3dShadowMap || !m_pScene || !m_pcbMappedShadowMap || !m_pShadowMapShader)
		return;

	// Shadow Map을 DEPTH_WRITE 상태로 전환
	D3D12_RESOURCE_BARRIER d3dResourceBarrier;
	::ZeroMemory(&d3dResourceBarrier, sizeof(D3D12_RESOURCE_BARRIER));
	d3dResourceBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	d3dResourceBarrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
	d3dResourceBarrier.Transition.pResource = m_pd3dShadowMap;

	// 첫 프레임이 아니면 PIXEL_SHADER_RESOURCE에서 DEPTH_WRITE로 전환
	// 첫 프레임이면 이미 DEPTH_WRITE 상태이므로 전환 스킵
	if (!m_bShadowMapFirstFrame)
	{
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_DEPTH_WRITE;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);
	}
	else
	{
		// 첫 프레임: 이미 DEPTH_WRITE 상태이므로 전환 불필요
		m_bShadowMapFirstFrame = false;
	}

	// Shadow Map Viewport 설정
	D3D12_VIEWPORT d3dViewport;
	d3dViewport.TopLeftX = 0.0f;
	d3dViewport.TopLeftY = 0.0f;
	d3dViewport.Width = (float)m_nShadowMapWidth;
	d3dViewport.Height = (float)m_nShadowMapHeight;
	d3dViewport.MinDepth = 0.0f;
	d3dViewport.MaxDepth = 1.0f;
	m_pd3dCommandList->RSSetViewports(1, &d3dViewport);

	// Shadow Map Scissor Rect 설정
	D3D12_RECT d3dScissorRect;
	d3dScissorRect.left = 0;
	d3dScissorRect.top = 0;
	d3dScissorRect.right = m_nShadowMapWidth;
	d3dScissorRect.bottom = m_nShadowMapHeight;
	m_pd3dCommandList->RSSetScissorRects(1, &d3dScissorRect);

	// Root Signature 설정
	m_pd3dCommandList->SetGraphicsRootSignature(m_pScene->GetGraphicsRootSignature());

	// Descriptor Heap 설정
	ID3D12DescriptorHeap* ppHeaps[] = { CScene::m_pDescriptorHeap->m_pd3dCbvSrvDescriptorHeap };
	m_pd3dCommandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);

	// Shadow Map 상수 버퍼 바인딩
	D3D12_GPU_VIRTUAL_ADDRESS d3dcbShadowMapGpuVirtualAddress = m_pd3dcbShadowMap->GetGPUVirtualAddress();
	m_pd3dCommandList->SetGraphicsRootConstantBufferView(16, d3dcbShadowMapGpuVirtualAddress);

	// Shadow Map을 렌더 타겟으로 설정 (RTV 없음, DSV만)
	m_pd3dCommandList->OMSetRenderTargets(0, NULL, FALSE, &m_d3dShadowMapDsvCPUDescriptorHandle);

	// Shadow Map 깊이 버퍼 클리어
	m_pd3dCommandList->ClearDepthStencilView(
		m_d3dShadowMapDsvCPUDescriptorHandle,
		D3D12_CLEAR_FLAG_DEPTH,
		1.0f,
		0,
		0,
		NULL
	);

	// 장면 렌더링
	if (m_pScene)
	{
		m_pScene->RenderShadowMap(m_pd3dCommandList, m_pShadowMapShader);
	}

	// Shadow Map을 PIXEL_SHADER_RESOURCE 상태로 전환 (항상 수행)
	d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_DEPTH_WRITE;
	d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
	d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

	// 디버깅
	//static int nDebugCount = 0;
	//nDebugCount++;
	//if (nDebugCount == 1)
	//{
	//	char szMsg[256];
	//	sprintf_s(szMsg, "Shadow Map rendered successfully! Size: %dx%d\n", m_nShadowMapWidth, m_nShadowMapHeight);
	//	OutputDebugStringA(szMsg);
	//}
}

void CGameFramework::CreateIntermediateRenderTarget()
{
	// 중간 렌더 타겟 텍스처 생성
	D3D12_CLEAR_VALUE d3dClearValue;
	d3dClearValue.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	d3dClearValue.Color[0] = 0.0f;
	d3dClearValue.Color[1] = 0.125f;
	d3dClearValue.Color[2] = 0.3f;
	d3dClearValue.Color[3] = 1.0f;

	m_pd3dIntermediateRenderTarget = ::CreateTexture2DResource(
		m_pd3dDevice,
		m_pd3dCommandList,
		m_nWndClientWidth,
		m_nWndClientHeight,
		1, // DepthOrArraySize
		1, // MipLevels
		DXGI_FORMAT_R8G8B8A8_UNORM,
		D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET,
		D3D12_RESOURCE_STATE_RENDER_TARGET,
		&d3dClearValue
	);

	// RTV 생성
	m_nIntermediateRtvDescriptorIndex = m_nSwapChainBuffers; // Swap Chain 다음 인덱스
	m_d3dIntermediateRtvCPUDescriptorHandle = m_pd3dRtvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();

	// Swap Chain 버퍼들 다음 인덱스로 이동
	for (UINT i = 0; i < m_nSwapChainBuffers; i++)
	{
		m_d3dIntermediateRtvCPUDescriptorHandle.ptr += gnRtvDescriptorIncrementSize;
	}

	D3D12_RENDER_TARGET_VIEW_DESC d3dRenderTargetViewDesc;
	::ZeroMemory(&d3dRenderTargetViewDesc, sizeof(D3D12_RENDER_TARGET_VIEW_DESC));
	d3dRenderTargetViewDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	d3dRenderTargetViewDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
	d3dRenderTargetViewDesc.Texture2D.MipSlice = 0;
	d3dRenderTargetViewDesc.Texture2D.PlaneSlice = 0;

	m_pd3dDevice->CreateRenderTargetView(m_pd3dIntermediateRenderTarget, &d3dRenderTargetViewDesc, m_d3dIntermediateRtvCPUDescriptorHandle);
}

void CGameFramework::CreateIntermediateRenderTargetSRV()
{
	// BuildObjects() 이후에 호출되어야 함 (m_pDescriptorHeap이 초기화된 후)
	if (!m_pd3dDevice || !m_pd3dIntermediateRenderTarget || !CScene::m_pDescriptorHeap)
	{
		return; // 안전 체크
	}

	// SRV 생성
	D3D12_SHADER_RESOURCE_VIEW_DESC d3dShaderResourceViewDesc;
	::ZeroMemory(&d3dShaderResourceViewDesc, sizeof(D3D12_SHADER_RESOURCE_VIEW_DESC));
	d3dShaderResourceViewDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	d3dShaderResourceViewDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	d3dShaderResourceViewDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	d3dShaderResourceViewDesc.Texture2D.MipLevels = 1;
	d3dShaderResourceViewDesc.Texture2D.MipLevels = 1;
	d3dShaderResourceViewDesc.Texture2D.MostDetailedMip = 0;
	d3dShaderResourceViewDesc.Texture2D.PlaneSlice = 0;
	d3dShaderResourceViewDesc.Texture2D.ResourceMinLODClamp = 0.0f;

	// CScene의 Descriptor Heap에서 다음 사용 가능한 SRV 위치 사용
	D3D12_CPU_DESCRIPTOR_HANDLE d3dSrvCPUDescriptorHandle = CScene::m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle;

	// SRV 생성
	m_pd3dDevice->CreateShaderResourceView(m_pd3dIntermediateRenderTarget, &d3dShaderResourceViewDesc, d3dSrvCPUDescriptorHandle);

	// GPU 핸들 저장
	m_d3dIntermediateSrvGPUDescriptorHandle = CScene::m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle;

	// 다음 SRV 위치로 이동 (다음 텍스처를 위해)
	CScene::m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
	CScene::m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
}

void CGameFramework::CreateHistoryBuffer()
{
	// BuildObjects() 이후에 호출되어야 함 (m_pDescriptorHeap이 초기화된 후)
	if (!m_pd3dDevice || !CScene::m_pDescriptorHeap)
	{
		return; // 안전 체크
	}

	// 히스토리 버퍼 텍스처 생성 (UAV 필요)
	D3D12_CLEAR_VALUE d3dClearValue;
	d3dClearValue.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	d3dClearValue.Color[0] = 0.0f;
	d3dClearValue.Color[1] = 0.125f;
	d3dClearValue.Color[2] = 0.3f;
	d3dClearValue.Color[3] = 1.0f;

	m_pd3dHistoryBuffer = ::CreateTexture2DResource(
		m_pd3dDevice,
		m_pd3dCommandList,
		m_nWndClientWidth,
		m_nWndClientHeight,
		1, // DepthOrArraySize
		1, // MipLevels
		DXGI_FORMAT_R8G8B8A8_UNORM,
		D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,  // UAV 필요
		D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
		NULL // &d3dClearValue
	);

	//디버깅
	//// 히스토리 버퍼 생성 실패 체크
	//if (!m_pd3dHistoryBuffer)
	//{
	//	char szErrorMsg[256];
	//	sprintf_s(szErrorMsg, "ERROR: CreateHistoryBuffer() failed - m_pd3dHistoryBuffer is NULL\n");
	//	OutputDebugStringA(szErrorMsg);
	//	sprintf_s(szErrorMsg, "  Width: %d, Height: %d\n", m_nWndClientWidth, m_nWndClientHeight);
	//	OutputDebugStringA(szErrorMsg);
	//	sprintf_s(szErrorMsg, "  Device: %p, CommandList: %p\n", m_pd3dDevice, m_pd3dCommandList);
	//	OutputDebugStringA(szErrorMsg);
	//	return; // 실패하면 리턴
	//}

	////////// 디버깅
	//// 히스토리 버퍼 생성 실패 체크
	//if (!m_pd3dHistoryBuffer)
	//{
	//	OutputDebugStringA("ERROR: CreateHistoryBuffer() failed - m_pd3dHistoryBuffer is NULL\n");
	//	return; // 실패하면 리턴
	//}

	// SRV 생성 (읽기용)
	D3D12_SHADER_RESOURCE_VIEW_DESC d3dSrvDesc;
	::ZeroMemory(&d3dSrvDesc, sizeof(D3D12_SHADER_RESOURCE_VIEW_DESC));
	d3dSrvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	d3dSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	d3dSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
	d3dSrvDesc.Texture2D.MipLevels = 1;
	d3dSrvDesc.Texture2D.MostDetailedMip = 0;
	d3dSrvDesc.Texture2D.PlaneSlice = 0;
	d3dSrvDesc.Texture2D.ResourceMinLODClamp = 0.0f;

	D3D12_CPU_DESCRIPTOR_HANDLE d3dSrvCPUHandle = CScene::m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle;
	m_pd3dDevice->CreateShaderResourceView(m_pd3dHistoryBuffer, &d3dSrvDesc, d3dSrvCPUHandle);
	m_d3dHistoryBufferSrvGPUDescriptorHandle = CScene::m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle;
	CScene::m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
	CScene::m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;

	// UAV 생성 (쓰기용) - CBV_SRV_UAV Heap 사용
	D3D12_UNORDERED_ACCESS_VIEW_DESC d3dUavDesc;
	::ZeroMemory(&d3dUavDesc, sizeof(D3D12_UNORDERED_ACCESS_VIEW_DESC));
	d3dUavDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	d3dUavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
	d3dUavDesc.Texture2D.MipSlice = 0;
	d3dUavDesc.Texture2D.PlaneSlice = 0;

	D3D12_CPU_DESCRIPTOR_HANDLE d3dUavCPUHandle = CScene::m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle;
	m_pd3dDevice->CreateUnorderedAccessView(m_pd3dHistoryBuffer, NULL, &d3dUavDesc, d3dUavCPUHandle);
	m_d3dHistoryBufferUavGPUDescriptorHandle = CScene::m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle;
	CScene::m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
	CScene::m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
}

void CGameFramework::CreateComputeRootSignature()
{
	if (!m_pd3dDevice)
	{
		return; // 안전 체크
	}

	// Descriptor Ranges 정의
	D3D12_DESCRIPTOR_RANGE pd3dDescriptorRanges[4];

	// SRV Range 0: gCurrentFrame (t0)
	pd3dDescriptorRanges[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[0].NumDescriptors = 1;
	pd3dDescriptorRanges[0].BaseShaderRegister = 0; // t0
	pd3dDescriptorRanges[0].RegisterSpace = 0;
	pd3dDescriptorRanges[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	// SRV Range 1: gHistoryBuffer (t1)
	pd3dDescriptorRanges[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[1].NumDescriptors = 1;
	pd3dDescriptorRanges[1].BaseShaderRegister = 1; // t1
	pd3dDescriptorRanges[1].RegisterSpace = 0;
	pd3dDescriptorRanges[1].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	// UAV Range 0: gOutputTexture (u0)
	pd3dDescriptorRanges[2].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
	pd3dDescriptorRanges[2].NumDescriptors = 1;
	pd3dDescriptorRanges[2].BaseShaderRegister = 0; // u0
	pd3dDescriptorRanges[2].RegisterSpace = 0;
	pd3dDescriptorRanges[2].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	// UAV Range 1: gHistoryBufferOut (u1)
	pd3dDescriptorRanges[3].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
	pd3dDescriptorRanges[3].NumDescriptors = 1;
	pd3dDescriptorRanges[3].BaseShaderRegister = 1; // u1
	pd3dDescriptorRanges[3].RegisterSpace = 0;
	pd3dDescriptorRanges[3].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	// Root Parameters 정의
	D3D12_ROOT_PARAMETER pd3dRootParameters[3];

	// Root Parameter 0: 상수 버퍼 (cbMotionBlurInfo - b0)
	pd3dRootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	pd3dRootParameters[0].Descriptor.ShaderRegister = 0; // b0
	pd3dRootParameters[0].Descriptor.RegisterSpace = 0;
	pd3dRootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	// Root Parameter 1: SRV Descriptor Table (gCurrentFrame, gHistoryBuffer)
	pd3dRootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[1].DescriptorTable.NumDescriptorRanges = 2; // SRV 2개
	pd3dRootParameters[1].DescriptorTable.pDescriptorRanges = &pd3dDescriptorRanges[0];
	pd3dRootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	// Root Parameter 2: UAV Descriptor Table (gOutputTexture, gHistoryBufferOut)
	pd3dRootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[2].DescriptorTable.NumDescriptorRanges = 2; // UAV 2개
	pd3dRootParameters[2].DescriptorTable.pDescriptorRanges = &pd3dDescriptorRanges[2];
	pd3dRootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	// Static Sampler 정의
	D3D12_STATIC_SAMPLER_DESC pd3dSamplerDescs[1];
	pd3dSamplerDescs[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
	pd3dSamplerDescs[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
	pd3dSamplerDescs[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
	pd3dSamplerDescs[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
	pd3dSamplerDescs[0].MipLODBias = 0;
	pd3dSamplerDescs[0].MaxAnisotropy = 1;
	pd3dSamplerDescs[0].ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
	pd3dSamplerDescs[0].BorderColor = D3D12_STATIC_BORDER_COLOR_OPAQUE_WHITE;
	pd3dSamplerDescs[0].MinLOD = 0.0f;
	pd3dSamplerDescs[0].MaxLOD = D3D12_FLOAT32_MAX;
	pd3dSamplerDescs[0].ShaderRegister = 0; // s0
	pd3dSamplerDescs[0].RegisterSpace = 0;
	pd3dSamplerDescs[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	// Root Signature Description
	D3D12_ROOT_SIGNATURE_DESC d3dRootSignatureDesc;
	::ZeroMemory(&d3dRootSignatureDesc, sizeof(D3D12_ROOT_SIGNATURE_DESC));
	d3dRootSignatureDesc.NumParameters = _countof(pd3dRootParameters);
	d3dRootSignatureDesc.pParameters = pd3dRootParameters;
	d3dRootSignatureDesc.NumStaticSamplers = _countof(pd3dSamplerDescs);
	d3dRootSignatureDesc.pStaticSamplers = pd3dSamplerDescs;
	d3dRootSignatureDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;

	// Root Signature 생성
	ID3DBlob* pd3dSignatureBlob = NULL;
	ID3DBlob* pd3dErrorBlob = NULL;
	HRESULT hResult = D3D12SerializeRootSignature(&d3dRootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &pd3dSignatureBlob, &pd3dErrorBlob);

	if (pd3dErrorBlob)
	{
		OutputDebugStringA((char*)pd3dErrorBlob->GetBufferPointer());
		pd3dErrorBlob->Release();
	}

	hResult = m_pd3dDevice->CreateRootSignature(0, pd3dSignatureBlob->GetBufferPointer(), pd3dSignatureBlob->GetBufferSize(), __uuidof(ID3D12RootSignature), (void**)&m_pd3dComputeRootSignature);

	if (pd3dSignatureBlob) pd3dSignatureBlob->Release();
}

// Compute Pipeline State 생성
void CGameFramework::CreateComputePipelineState()
{
	if (!m_pd3dDevice || !m_pd3dComputeRootSignature)
	{
		return; // 안전 체크
	}

	// 계산 셰이더 컴파일
	ID3DBlob* pd3dErrorBlob = NULL;
	HRESULT hResult = ::D3DCompileFromFile(
		L"MotionBlurComputeShader.hlsl",
		NULL,
		D3D_COMPILE_STANDARD_FILE_INCLUDE,
		"CSTemporalMotionBlur",  // 셰이더 함수 이름
		"cs_5_1",  // Compute Shader 프로파일
		D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION,  // 디버그 모드
		0,
		&m_pd3dComputeShaderBlob,
		&pd3dErrorBlob
	);

	if (pd3dErrorBlob)
	{
		OutputDebugStringA((char*)pd3dErrorBlob->GetBufferPointer());
		pd3dErrorBlob->Release();
	}

	if (FAILED(hResult) || !m_pd3dComputeShaderBlob)
	{
		return; // 컴파일 실패
	}

	// Compute Pipeline State Description
	D3D12_COMPUTE_PIPELINE_STATE_DESC d3dComputePipelineStateDesc;
	::ZeroMemory(&d3dComputePipelineStateDesc, sizeof(D3D12_COMPUTE_PIPELINE_STATE_DESC));

	d3dComputePipelineStateDesc.pRootSignature = m_pd3dComputeRootSignature;
	d3dComputePipelineStateDesc.CS.pShaderBytecode = m_pd3dComputeShaderBlob->GetBufferPointer();
	d3dComputePipelineStateDesc.CS.BytecodeLength = m_pd3dComputeShaderBlob->GetBufferSize();
	d3dComputePipelineStateDesc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;

	// Compute Pipeline State 생성
	hResult = m_pd3dDevice->CreateComputePipelineState(&d3dComputePipelineStateDesc, __uuidof(ID3D12PipelineState), (void**)&m_pd3dComputePipelineState);

	if (FAILED(hResult))
	{
		// 에러 처리
		if (m_pd3dComputeShaderBlob) m_pd3dComputeShaderBlob->Release();
		m_pd3dComputeShaderBlob = NULL;
	}
}

void CGameFramework::CreateMotionBlurConstantBuffer()
{
	if (!m_pd3dDevice)
	{
		return; // 안전 체크
	}

	// 상수 버퍼 크기 (256바이트 정렬)
	UINT ncbElementBytes = ((sizeof(MotionBlurConstantBuffer) + 255) & ~255);

	// 상수 버퍼 생성 (UPLOAD 힙)
	m_pd3dcbMotionBlur = ::CreateBufferResource(
		m_pd3dDevice,
		m_pd3dCommandList,
		NULL,
		ncbElementBytes,
		D3D12_HEAP_TYPE_UPLOAD,
		D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER,
		NULL
	);

	// Map해서 CPU에서 직접 쓰기 가능하게
	m_pd3dcbMotionBlur->Map(0, NULL, (void**)&m_pcbMappedMotionBlur);

	// 초기값 설정
	if (m_pcbMappedMotionBlur)
	{
		MotionBlurConstantBuffer* pMotionBlurCB = (MotionBlurConstantBuffer*)m_pcbMappedMotionBlur;
		pMotionBlurCB->gScreenSize[0] = m_nWndClientWidth;
		pMotionBlurCB->gScreenSize[1] = m_nWndClientHeight;
		pMotionBlurCB->gBlendFactor = 0.0f;  // 기본값: 70% 현재 프레임, 30% 이전 프레임
	}
}

void CGameFramework::CreateOutputTexture()
{
	// BuildObjects() 이후에 호출되어야 함 (m_pDescriptorHeap이 초기화된 후)
	if (!m_pd3dDevice || !CScene::m_pDescriptorHeap)
	{
		return; // 안전 체크
	}

	// 출력 텍스처 생성 (UAV 필요)
	D3D12_CLEAR_VALUE d3dClearValue;
	d3dClearValue.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	d3dClearValue.Color[0] = 0.0f;
	d3dClearValue.Color[1] = 0.125f;
	d3dClearValue.Color[2] = 0.3f;
	d3dClearValue.Color[3] = 1.0f;

	m_pd3dOutputTexture = ::CreateTexture2DResource(
		m_pd3dDevice,
		m_pd3dCommandList,
		m_nWndClientWidth,
		m_nWndClientHeight,
		1, // DepthOrArraySize
		1, // MipLevels
		DXGI_FORMAT_R8G8B8A8_UNORM,
		D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,  // UAV 필요
		D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
		NULL // &d3dClearValue
	);

	// UAV 생성 (쓰기용)
	D3D12_UNORDERED_ACCESS_VIEW_DESC d3dUavDesc;
	::ZeroMemory(&d3dUavDesc, sizeof(D3D12_UNORDERED_ACCESS_VIEW_DESC));
	d3dUavDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	d3dUavDesc.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
	d3dUavDesc.Texture2D.MipSlice = 0;
	d3dUavDesc.Texture2D.PlaneSlice = 0;

	D3D12_CPU_DESCRIPTOR_HANDLE d3dUavCPUHandle = CScene::m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle;
	m_pd3dDevice->CreateUnorderedAccessView(m_pd3dOutputTexture, NULL, &d3dUavDesc, d3dUavCPUHandle);
	m_d3dOutputTextureUavGPUDescriptorHandle = CScene::m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle;
	CScene::m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
	CScene::m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
}

void CGameFramework::ChangeSwapChainState()
{
	WaitForGpuComplete();

	BOOL bFullScreenState = FALSE;
	m_pdxgiSwapChain->GetFullscreenState(&bFullScreenState, NULL);
	m_pdxgiSwapChain->SetFullscreenState(!bFullScreenState, NULL);

	DXGI_MODE_DESC dxgiTargetParameters;
	dxgiTargetParameters.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	dxgiTargetParameters.Width = m_nWndClientWidth;
	dxgiTargetParameters.Height = m_nWndClientHeight;
	dxgiTargetParameters.RefreshRate.Numerator = 60;
	dxgiTargetParameters.RefreshRate.Denominator = 1;
	dxgiTargetParameters.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
	dxgiTargetParameters.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	m_pdxgiSwapChain->ResizeTarget(&dxgiTargetParameters);

	for (int i = 0; i < m_nSwapChainBuffers; i++) if (m_ppd3dSwapChainBackBuffers[i]) m_ppd3dSwapChainBackBuffers[i]->Release();

	DXGI_SWAP_CHAIN_DESC dxgiSwapChainDesc;
	m_pdxgiSwapChain->GetDesc(&dxgiSwapChainDesc);
	m_pdxgiSwapChain->ResizeBuffers(m_nSwapChainBuffers, m_nWndClientWidth, m_nWndClientHeight, dxgiSwapChainDesc.BufferDesc.Format, dxgiSwapChainDesc.Flags);

	m_nSwapChainBufferIndex = m_pdxgiSwapChain->GetCurrentBackBufferIndex();

	CreateRenderTargetViews();
}

void CGameFramework::OnProcessingMouseMessage(HWND hWnd, UINT nMessageID, WPARAM wParam, LPARAM lParam)
{
	if (m_pScene) m_pScene->OnProcessingMouseMessage(hWnd, nMessageID, wParam, lParam);
	switch (nMessageID)
	{
		case WM_LBUTTONDOWN:
		case WM_RBUTTONDOWN:
			::SetCapture(hWnd);
			::GetCursorPos(&m_ptOldCursorPos);
			break;
		case WM_LBUTTONUP:
		case WM_RBUTTONUP:
			::ReleaseCapture();
			break;
		case WM_MOUSEMOVE:
			break;
		default:
			break;
	}
}

void CGameFramework::OnProcessingKeyboardMessage(HWND hWnd, UINT nMessageID, WPARAM wParam, LPARAM lParam)
{
	if (m_pScene) m_pScene->OnProcessingKeyboardMessage(hWnd, nMessageID, wParam, lParam);
	switch (nMessageID)
	{
		case WM_KEYUP:
			switch (wParam)
			{
				case VK_ESCAPE:
					::PostQuitMessage(0);
					break;
				case VK_RETURN:
					if (m_GameState == GameState::MainMenu) SetGameState(GameState::GameMode);
					break;
				case VK_F1:
				case VK_F2:
				case VK_F3:
					m_pCamera = m_pPlayer->ChangeCamera((DWORD)(wParam - VK_F1 + 1), m_GameTimer.GetTimeElapsed());
					break;
				case VK_F9:
					ChangeSwapChainState();
					break;
				case VK_F5:
					break;
				default:
					break;
			}
			break;
		default:
			break;
	}
}

LRESULT CALLBACK CGameFramework::OnProcessingWindowMessage(HWND hWnd, UINT nMessageID, WPARAM wParam, LPARAM lParam)
{
	switch (nMessageID)
	{
		case WM_ACTIVATE:
		{
			if (LOWORD(wParam) == WA_INACTIVE)
				m_GameTimer.Stop();
			else
				m_GameTimer.Start();
			break;
		}
		case WM_SIZE:
			break;
		case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MOUSEMOVE:
			OnProcessingMouseMessage(hWnd, nMessageID, wParam, lParam);
            break;
        case WM_KEYDOWN:
        case WM_KEYUP:
			OnProcessingKeyboardMessage(hWnd, nMessageID, wParam, lParam);
			break;
	}
	return(0);
}

void CGameFramework::OnDestroy()
{
    ReleaseObjects();

	::CloseHandle(m_hFenceEvent);

	if (m_pd3dDepthStencilBuffer) m_pd3dDepthStencilBuffer->Release();
	if (m_pd3dDsvDescriptorHeap) m_pd3dDsvDescriptorHeap->Release();

	for (int i = 0; i < m_nSwapChainBuffers; i++) if (m_ppd3dSwapChainBackBuffers[i]) m_ppd3dSwapChainBackBuffers[i]->Release();
	if (m_pd3dRtvDescriptorHeap) m_pd3dRtvDescriptorHeap->Release();

	if (m_pd3dCommandAllocator) m_pd3dCommandAllocator->Release();
	if (m_pd3dCommandQueue) m_pd3dCommandQueue->Release();
	if (m_pd3dCommandList) m_pd3dCommandList->Release();

	if (m_pd3dFence) m_pd3dFence->Release();

	m_pdxgiSwapChain->SetFullscreenState(FALSE, NULL);
	if (m_pdxgiSwapChain) m_pdxgiSwapChain->Release();
    if (m_pd3dDevice) m_pd3dDevice->Release();
	if (m_pdxgiFactory) m_pdxgiFactory->Release();

	// 중간 렌더 타겟 해제
	if (m_pd3dIntermediateRenderTarget) m_pd3dIntermediateRenderTarget->Release();

	// 히스토리 버퍼 해제
	if (m_pd3dHistoryBuffer) m_pd3dHistoryBuffer->Release();

	// Compute Root Signature 해제
	if (m_pd3dComputeRootSignature) m_pd3dComputeRootSignature->Release();

	// Compute Pipeline State 해제
	if (m_pd3dComputePipelineState) m_pd3dComputePipelineState->Release();
	if (m_pd3dComputeShaderBlob) m_pd3dComputeShaderBlob->Release();

	// 모션 블러 상수 버퍼 해제
	if (m_pd3dcbMotionBlur)
	{
		if (m_pcbMappedMotionBlur) m_pd3dcbMotionBlur->Unmap(0, NULL);
		m_pd3dcbMotionBlur->Release();
	}

#if defined(_DEBUG)
	IDXGIDebug1	*pdxgiDebug = NULL;
	DXGIGetDebugInterface1(0, __uuidof(IDXGIDebug1), (void **)&pdxgiDebug);
	HRESULT hResult = pdxgiDebug->ReportLiveObjects(DXGI_DEBUG_ALL, DXGI_DEBUG_RLO_DETAIL);
	pdxgiDebug->Release();
#endif
}

void CGameFramework::BuildObjects()
{
	float a = XMConvertToDegrees(atan(0.5));


	m_pd3dCommandList->Reset(m_pd3dCommandAllocator, NULL);

	m_pScene = new CScene(this);
	if (m_pScene) m_pScene->BuildObjects(m_pd3dDevice, m_pd3dCommandList);

	// Shadow Map 셰이더 생성
	m_pShadowMapShader = new CShadowMapShader();
	m_pShadowMapShader->CreateShader(m_pd3dDevice, m_pd3dCommandList, m_pScene->GetGraphicsRootSignature());

	CAirplanePlayer *pAirplanePlayer = new CAirplanePlayer(m_pd3dDevice, m_pd3dCommandList, m_pScene->GetGraphicsRootSignature());
	pAirplanePlayer->SetPosition(XMFLOAT3(920.0f, 745.0f, 1270.0));
	m_pScene->m_pPlayer = m_pPlayer = pAirplanePlayer;
	m_pCamera = m_pPlayer->GetCamera();

	m_pd3dCommandList->Close();

	ID3D12CommandList *ppd3dCommandLists[] = { m_pd3dCommandList };
	m_pd3dCommandQueue->ExecuteCommandLists(1, ppd3dCommandLists);

	WaitForGpuComplete();

	if (m_pScene) m_pScene->ReleaseUploadBuffers();
	if (m_pPlayer) m_pPlayer->ReleaseUploadBuffers();

	m_GameTimer.Reset();
}

void CGameFramework::ReleaseObjects()
{
	if (m_pPlayer) m_pPlayer->Release();

	if (m_pScene) m_pScene->ReleaseObjects();
	if (m_pScene) delete m_pScene;
}

void CGameFramework::ProcessInput()
{
	if (m_GameState == GameState::GameMode)
	{
		static UCHAR pKeysBuffer[256];
		bool bProcessedByScene = false;
		if (GetKeyboardState(pKeysBuffer) && m_pScene) bProcessedByScene = m_pScene->ProcessInput(pKeysBuffer);
		if (!bProcessedByScene)
		{
			DWORD dwDirection = 0;
			if (pKeysBuffer['W'] & 0xF0) dwDirection |= DIR_FORWARD;
			if (pKeysBuffer['S'] & 0xF0) dwDirection |= DIR_BACKWARD;
			if (pKeysBuffer['A'] & 0xF0) dwDirection |= DIR_LEFT;
			if (pKeysBuffer['D'] & 0xF0) dwDirection |= DIR_RIGHT;
			if (pKeysBuffer['Q'] & 0xF0) dwDirection |= DIR_UP;
			if (pKeysBuffer['R'] & 0xF0) dwDirection |= DIR_DOWN;

			// Shift 키가 눌렸는지 확인
			bool bShiftPressed = (pKeysBuffer[VK_SHIFT] & 0xF0) != 0;

			// WASD 중 하나라도 눌렸는지 확인
			bool bWASDPressed = (pKeysBuffer['W'] & 0xF0) || (pKeysBuffer['A'] & 0xF0) ||
				(pKeysBuffer['S'] & 0xF0) || (pKeysBuffer['D'] & 0xF0);

			// Shift + WASD가 눌렸으면 최대 속도를 100으로 설정, 아니면 기본값 50으로 설정
			if (bShiftPressed && bWASDPressed)
			{
				// 플레이어 속도 설정
				m_pPlayer->SetMaxVelocityXZ(150.0f);
				m_pPlayer->SetMaxVelocityY(80.0f);
				m_pPlayer->SetFriction(80.0f);	// 마찰 계수
			}
			else
			{
				m_pPlayer->SetMaxVelocityXZ(50.0f);
				m_pPlayer->SetMaxVelocityY(50.0f);
				m_pPlayer->SetFriction(70.0f);	// 마찰 계수
			}

			float cxDelta = 0.0f, cyDelta = 0.0f;
			POINT ptCursorPos;
			if (GetCapture() == m_hWnd)
			{
				SetCursor(NULL);
				GetCursorPos(&ptCursorPos);
				cxDelta = (float)(ptCursorPos.x - m_ptOldCursorPos.x) / 3.0f;
				cyDelta = (float)(ptCursorPos.y - m_ptOldCursorPos.y) / 3.0f;
				SetCursorPos(m_ptOldCursorPos.x, m_ptOldCursorPos.y);
			}

			if ((dwDirection != 0) || (cxDelta != 0.0f) || (cyDelta != 0.0f))
			{
				if (cxDelta || cyDelta)
				{
					if (pKeysBuffer[VK_RBUTTON] & 0xF0)
						m_pPlayer->Rotate(cyDelta, 0.0f, -cxDelta);
					else
						m_pPlayer->Rotate(cyDelta, cxDelta, 0.0f);
				}
				if (dwDirection) m_pPlayer->Move(dwDirection, 10.0f, true);
			}
		}
		m_pPlayer->Update(m_GameTimer.GetTimeElapsed());
	}
}

void CGameFramework::AnimateObjects()
{
	if (m_GameState == GameState::GameMode)
	{
		float fTimeElapsed = m_GameTimer.GetTimeElapsed();

		if (m_pScene) m_pScene->AnimateObjects(fTimeElapsed, m_pd3dCommandList);


		m_pPlayer->Animate(fTimeElapsed, NULL);
	}
}

void CGameFramework::WaitForGpuComplete()
{
	const UINT64 nFenceValue = ++m_nFenceValues[m_nSwapChainBufferIndex];
	HRESULT hResult = m_pd3dCommandQueue->Signal(m_pd3dFence, nFenceValue);

	if (m_pd3dFence->GetCompletedValue() < nFenceValue)
	{
		hResult = m_pd3dFence->SetEventOnCompletion(nFenceValue, m_hFenceEvent);
		::WaitForSingleObject(m_hFenceEvent, INFINITE);
	}
}

void CGameFramework::MoveToNextFrame()
{
	m_nSwapChainBufferIndex = m_pdxgiSwapChain->GetCurrentBackBufferIndex();
	//m_nSwapChainBufferIndex = (m_nSwapChainBufferIndex + 1) % m_nSwapChainBuffers;

	UINT64 nFenceValue = ++m_nFenceValues[m_nSwapChainBufferIndex];
	HRESULT hResult = m_pd3dCommandQueue->Signal(m_pd3dFence, nFenceValue);

	if (m_pd3dFence->GetCompletedValue() < nFenceValue)
	{
		hResult = m_pd3dFence->SetEventOnCompletion(nFenceValue, m_hFenceEvent);
		::WaitForSingleObject(m_hFenceEvent, INFINITE);
	}
}

//#define _WITH_PLAYER_TOP

void CGameFramework::FrameAdvance()
{
	m_GameTimer.Tick(0.0f);

	ProcessInput();

	// Command List Reset
	HRESULT hResult = m_pd3dCommandAllocator->Reset();
	hResult = m_pd3dCommandList->Reset(m_pd3dCommandAllocator, NULL);

	// AnimateObjects 호출
	AnimateObjects();

	// Shadow Map 행렬 업데이트
	UpdateShadowMapMatrices();

	// Shadow Map 렌더링 (Light의 관점에서)
	RenderShadowMap();

	// Shadow Map 상수 버퍼 바인딩 (메인 렌더링용, Root Parameter [16])
	D3D12_GPU_VIRTUAL_ADDRESS d3dcbShadowMapGpuVirtualAddress = m_pd3dcbShadowMap->GetGPUVirtualAddress();
	m_pd3dCommandList->SetGraphicsRootConstantBufferView(16, d3dcbShadowMapGpuVirtualAddress);

	// Shadow Map SRV 바인딩 (메인 렌더링용, Root Parameter [17])
	m_pd3dCommandList->SetGraphicsRootDescriptorTable(17, m_d3dShadowMapSrvGPUDescriptorHandle);

	D3D12_RESOURCE_BARRIER d3dResourceBarrier;
	::ZeroMemory(&d3dResourceBarrier, sizeof(D3D12_RESOURCE_BARRIER));
	d3dResourceBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	d3dResourceBarrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;

	// ========== 중간 렌더 타겟을 RENDER_TARGET 상태로 전환 ==========
	d3dResourceBarrier.Transition.pResource = m_pd3dIntermediateRenderTarget;
	d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE; // 이전 프레임에서 COPY_SOURCE
	d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

	// ========== 중간 렌더 타겟의 RTV 핸들 가져오기 ==========
	D3D12_CPU_DESCRIPTOR_HANDLE d3dRtvCPUDescriptorHandle = m_d3dIntermediateRtvCPUDescriptorHandle;

	float pfClearColor[4] = { 0.0f, 0.125f, 0.3f, 1.0f };
	m_pd3dCommandList->ClearRenderTargetView(d3dRtvCPUDescriptorHandle, pfClearColor/*Colors::Azure*/, 0, NULL);

	D3D12_CPU_DESCRIPTOR_HANDLE d3dDsvCPUDescriptorHandle = m_pd3dDsvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
	m_pd3dCommandList->ClearDepthStencilView(d3dDsvCPUDescriptorHandle, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0, 0, NULL);

	m_pd3dCommandList->OMSetRenderTargets(1, &d3dRtvCPUDescriptorHandle, TRUE, &d3dDsvCPUDescriptorHandle);

	if (m_GameState == GameState::GameMode)
	{
		if (m_pScene) m_pScene->Render(m_pd3dCommandList, m_pCamera);

#ifdef _WITH_PLAYER_TOP
		m_pd3dCommandList->ClearDepthStencilView(d3dDsvCPUDescriptorHandle, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 1.0f, 0, 0, NULL);
#endif
		//if (m_pPlayer) m_pPlayer->Render(m_pd3dCommandList, m_pCamera);
	}
	else
	{
		if (m_pScene) m_pScene->Render(m_pd3dCommandList, NULL);
	}

	// ========== 모션 블러 상수 버퍼 업데이트 ==========
	if (m_pcbMappedMotionBlur && m_pPlayer)
	{
		MotionBlurConstantBuffer* pMotionBlurCB = (MotionBlurConstantBuffer*)m_pcbMappedMotionBlur;

		// 화면 해상도 업데이트
		pMotionBlurCB->gScreenSize[0] = m_nWndClientWidth;
		pMotionBlurCB->gScreenSize[1] = m_nWndClientHeight;

		// 플레이어 속도에 따라 블렌딩 비율 조절
		XMFLOAT3 velocity = m_pPlayer->GetVelocity();
		float speed = sqrtf(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z);
		float maxSpeed = 100.0f; // 플레이어 최대 속도

		// 속도가 빠를수록 블렌딩 비율 낮춤 (더 많은 이전 프레임 보임 = 더 많은 블러)
		float normalizedSpeed = min(speed / maxSpeed, 1.0f);
		pMotionBlurCB->gBlendFactor = 1.0f - (normalizedSpeed * 0.8f);
	}

	// ========== 첫 프레임 체크 ==========
	static bool bFirstFrame = true;

	if (bFirstFrame)
	{
		// 첫 프레임: 히스토리 버퍼를 중간 렌더 타겟으로 초기화
		bFirstFrame = false;

		// ========== 중간 렌더 타겟을 COPY_SOURCE 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_pd3dIntermediateRenderTarget;
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

		// ========== 히스토리 버퍼를 COPY_DEST 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_pd3dHistoryBuffer;
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

		// ========== 중간 렌더 타겟을 히스토리 버퍼로 복사 ==========
		m_pd3dCommandList->CopyResource(m_pd3dHistoryBuffer, m_pd3dIntermediateRenderTarget);

		// ========== 히스토리 버퍼를 UNORDERED_ACCESS 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_pd3dHistoryBuffer;
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

		// ========== Swap Chain Back Buffer를 COPY_DEST 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_ppd3dSwapChainBackBuffers[m_nSwapChainBufferIndex];
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

		// ========== 중간 렌더 타겟을 Swap Chain Back Buffer로 복사 ==========
		m_pd3dCommandList->CopyResource(m_ppd3dSwapChainBackBuffers[m_nSwapChainBufferIndex], m_pd3dIntermediateRenderTarget);

		// ========== Swap Chain Back Buffer를 PRESENT 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_ppd3dSwapChainBackBuffers[m_nSwapChainBufferIndex];
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);
	}
	else
	{
		// 두 번째 프레임부터: 계산 셰이더 실행

		// ========== 중간 렌더 타겟을 SHADER_RESOURCE 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_pd3dIntermediateRenderTarget;
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

		// ========== 히스토리 버퍼를 SHADER_RESOURCE 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_pd3dHistoryBuffer;
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

		// ========== 출력 텍스처를 UNORDERED_ACCESS 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_pd3dOutputTexture;
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_SOURCE;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

		// ========== 계산 셰이더 실행 ==========
		// Compute Root Signature 설정
		m_pd3dCommandList->SetComputeRootSignature(m_pd3dComputeRootSignature);

		// Compute Pipeline State 설정
		m_pd3dCommandList->SetPipelineState(m_pd3dComputePipelineState);

		// Descriptor Heap 설정
		ID3D12DescriptorHeap* ppHeaps[] = { CScene::m_pDescriptorHeap->m_pd3dCbvSrvDescriptorHeap };
		m_pd3dCommandList->SetDescriptorHeaps(1, ppHeaps);

		// 상수 버퍼 바인딩 (b0)
		D3D12_GPU_VIRTUAL_ADDRESS d3dGpuVirtualAddress = m_pd3dcbMotionBlur->GetGPUVirtualAddress();
		m_pd3dCommandList->SetComputeRootConstantBufferView(0, d3dGpuVirtualAddress);

		// SRV Descriptor Table 바인딩 (t0: gCurrentFrame, t1: gHistoryBuffer)
		// 중간 렌더 타겟 SRV가 시작 위치 (t0)
		// 히스토리 버퍼 SRV는 그 다음 위치 (t1) - 연속된 descriptor여야 함
		m_pd3dCommandList->SetComputeRootDescriptorTable(1, m_d3dIntermediateSrvGPUDescriptorHandle);

		// UAV Descriptor Table 바인딩 (u0: gOutputTexture, u1: gHistoryBufferOut)
		// 출력 텍스처 UAV가 시작 위치 (u0)
		// 히스토리 버퍼 UAV는 그 다음 위치 (u1) - 연속된 descriptor여야 함
		m_pd3dCommandList->SetComputeRootDescriptorTable(2, m_d3dOutputTextureUavGPUDescriptorHandle);

		// Dispatch 실행 (스레드 그룹 개수 계산)
		UINT nGroupCountX = (UINT)ceil((float)m_nWndClientWidth / 8.0f);
		UINT nGroupCountY = (UINT)ceil((float)m_nWndClientHeight / 8.0f);
		m_pd3dCommandList->Dispatch(nGroupCountX, nGroupCountY, 1);

		// ========== 출력 텍스처를 COPY_SOURCE 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_pd3dOutputTexture;
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

		// ========== 히스토리 버퍼를 COPY_DEST 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_pd3dHistoryBuffer;
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

		// ========== 출력 텍스처를 히스토리 버퍼로 복사 (다음 프레임을 위해) ==========
		m_pd3dCommandList->CopyResource(m_pd3dHistoryBuffer, m_pd3dOutputTexture);

		// ========== 히스토리 버퍼를 UNORDERED_ACCESS 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_pd3dHistoryBuffer;
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

		// ========== Swap Chain Back Buffer를 COPY_DEST 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_ppd3dSwapChainBackBuffers[m_nSwapChainBufferIndex];
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_DEST;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);

		// ========== 출력 텍스처를 Swap Chain Back Buffer로 복사 ==========
		m_pd3dCommandList->CopyResource(m_ppd3dSwapChainBackBuffers[m_nSwapChainBufferIndex], m_pd3dOutputTexture);

		// ========== Swap Chain Back Buffer를 PRESENT 상태로 전환 ==========
		d3dResourceBarrier.Transition.pResource = m_ppd3dSwapChainBackBuffers[m_nSwapChainBufferIndex];
		d3dResourceBarrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
		d3dResourceBarrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
		d3dResourceBarrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
		m_pd3dCommandList->ResourceBarrier(1, &d3dResourceBarrier);
	}

	hResult = m_pd3dCommandList->Close();

	ID3D12CommandList* ppd3dCommandLists[] = { m_pd3dCommandList };
	m_pd3dCommandQueue->ExecuteCommandLists(1, ppd3dCommandLists);

	WaitForGpuComplete();

#ifdef _WITH_PRESENT_PARAMETERS
	DXGI_PRESENT_PARAMETERS dxgiPresentParameters;
	dxgiPresentParameters.DirtyRectsCount = 0;
	dxgiPresentParameters.pDirtyRects = NULL;
	dxgiPresentParameters.pScrollRect = NULL;
	dxgiPresentParameters.pScrollOffset = NULL;
	m_pdxgiSwapChain->Present1(1, 0, &dxgiPresentParameters);
#else
#ifdef _WITH_SYNCH_SWAPCHAIN
	m_pdxgiSwapChain->Present(1, 0);
#else
	m_pdxgiSwapChain->Present(0, 0);
#endif
#endif

	//	m_nSwapChainBufferIndex = m_pdxgiSwapChain->GetCurrentBackBufferIndex();
	MoveToNextFrame();

	m_GameTimer.GetFrameRate(m_pszFrameRate + 12, 37);
	size_t nLength = _tcslen(m_pszFrameRate);
	XMFLOAT3 xmf3Position = m_pPlayer->GetPosition();
	_stprintf_s(m_pszFrameRate + nLength, 70 - nLength, _T("(%4f, %4f, %4f)"), xmf3Position.x, xmf3Position.y, xmf3Position.z);
	::SetWindowText(m_hWnd, m_pszFrameRate);
}

