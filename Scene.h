//-----------------------------------------------------------------------------
// File: Scene.h
//-----------------------------------------------------------------------------

#pragma once

#include "Shader.h"
#include "Player.h"
#include "BillboardShader.h"
#include "Mesh.h"
#include "WaterShader.h"
#include "AABBWireframeMesh.h"
#include "SparkleShader.h"
#include "ShadowMapShader.h"


#define MAX_LIGHTS			16 

#define POINT_LIGHT			1
#define SPOT_LIGHT			2
#define DIRECTIONAL_LIGHT	3

// 조명
struct LIGHT
{
	XMFLOAT4				m_xmf4Ambient;
	XMFLOAT4				m_xmf4Diffuse;
	XMFLOAT4				m_xmf4Specular;
	XMFLOAT3				m_xmf3Position;
	float 					m_fFalloff;
	XMFLOAT3				m_xmf3Direction;
	float 					m_fTheta; //cos(m_fTheta)
	XMFLOAT3				m_xmf3Attenuation;
	float					m_fPhi; //cos(m_fPhi)
	bool					m_bEnable;
	int						m_nType;
	float					m_fRange;
	float					padding;
};

// 조명 구조체 배열
struct LIGHTS
{
	LIGHT					m_pLights[MAX_LIGHTS];
	XMFLOAT4				m_xmf4GlobalAmbient;
	int						m_nLights;
};

class CDescriptorHeap
{
public:
	CDescriptorHeap();
	~CDescriptorHeap();

	ID3D12DescriptorHeap* m_pd3dCbvSrvDescriptorHeap = NULL;

	D3D12_CPU_DESCRIPTOR_HANDLE			m_d3dCbvCPUDescriptorStartHandle;
	D3D12_GPU_DESCRIPTOR_HANDLE			m_d3dCbvGPUDescriptorStartHandle;
	D3D12_CPU_DESCRIPTOR_HANDLE			m_d3dSrvCPUDescriptorStartHandle;
	D3D12_GPU_DESCRIPTOR_HANDLE			m_d3dSrvGPUDescriptorStartHandle;

	D3D12_CPU_DESCRIPTOR_HANDLE			m_d3dCbvCPUDescriptorNextHandle;
	D3D12_GPU_DESCRIPTOR_HANDLE			m_d3dCbvGPUDescriptorNextHandle;
	D3D12_CPU_DESCRIPTOR_HANDLE			m_d3dSrvCPUDescriptorNextHandle;
	D3D12_GPU_DESCRIPTOR_HANDLE			m_d3dSrvGPUDescriptorNextHandle;

	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandleForHeapStart() { return(m_pd3dCbvSrvDescriptorHeap->GetCPUDescriptorHandleForHeapStart()); }
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandleForHeapStart() { return(m_pd3dCbvSrvDescriptorHeap->GetGPUDescriptorHandleForHeapStart()); }

	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUCbvDescriptorStartHandle() { return(m_d3dCbvCPUDescriptorStartHandle); }
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUCbvDescriptorStartHandle() { return(m_d3dCbvGPUDescriptorStartHandle); }
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUSrvDescriptorStartHandle() { return(m_d3dSrvCPUDescriptorStartHandle); }
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUSrvDescriptorStartHandle() { return(m_d3dSrvGPUDescriptorStartHandle); }
};

class CGameFramework;

class CScene
{
public:
    CScene(CGameFramework *pGameFramework);
    ~CScene();

	bool OnProcessingMouseMessage(HWND hWnd, UINT nMessageID, WPARAM wParam, LPARAM lParam);
	bool OnProcessingKeyboardMessage(HWND hWnd, UINT nMessageID, WPARAM wParam, LPARAM lParam);

	virtual void CreateShaderVariables(ID3D12Device *pd3dDevice, ID3D12GraphicsCommandList *pd3dCommandList);
	virtual void UpdateShaderVariables(ID3D12GraphicsCommandList *pd3dCommandList, CCamera* pCamera);
	virtual void ReleaseShaderVariables();

	void BuildDefaultLightsAndMaterials();
	void BuildObjects(ID3D12Device *pd3dDevice, ID3D12GraphicsCommandList *pd3dCommandList);
	void ReleaseObjects();

	ID3D12RootSignature *CreateGraphicsRootSignature(ID3D12Device *pd3dDevice);
	ID3D12RootSignature *GetGraphicsRootSignature() { return(m_pd3dGraphicsRootSignature); }

	bool ProcessInput(UCHAR *pKeysBuffer);
	void AnimateObjects(float fTimeElapsed, ID3D12GraphicsCommandList* pd3dCommandList = NULL);
    void Render(ID3D12GraphicsCommandList *pd3dCommandList, CCamera *pCamera=NULL);

	// Light 접근을 위한 getter
	LIGHT* GetLights() { return m_pLights; }
	int GetLightCount() { return m_nLights; }
	LIGHT* GetDirectionalLight() 
	{ return (m_nLights > 2 && m_pLights[2].m_nType == 
		DIRECTIONAL_LIGHT) ? &m_pLights[2] : NULL; }

	void ReleaseUploadBuffers();
	
	/////// 제거 예정 /////////////////
	//void CreateSparkleParticles(int nParticles);
	//void UpdateSparkleBuffer(ID3D12GraphicsCommandList* pd3dCommandList);
	////////

	// 스파클 함수들 추가
	int CreateSparkleSystemAt(ID3D12Device* pd3dDevice,
		ID3D12GraphicsCommandList* pd3dCommandList,
		XMFLOAT3 position,
		int nParticles = 200);

	void UpdateSparkleSystem(int nIndex, float fTimeElapsed);
	void RemoveSparkleSystem(int nIndex);
	void UpdateSparkleSystemBuffer(ID3D12GraphicsCommandList* pd3dCommandList, int nIndex);
	
	// AABB 박스 렌더링
	void RenderAABBBoxes(ID3D12GraphicsCommandList* pd3dCommandList, CCamera* pCamera);
	// Shadow Map 전용 렌더링
	void RenderShadowMap(ID3D12GraphicsCommandList* pd3dCommandList, CShadowMapShader* pShadowMapShader);

	void RenderGameObjectShadowMap(ID3D12GraphicsCommandList* pd3dCommandList, CGameObject* pObject, CShadowMapShader* pShadowMapShader, int& nRendered);

	CPlayer* m_pPlayer = NULL;

protected:
	CGameFramework						*m_pGameFramework = NULL;

	CGameObject*					m_pMainMenuObject = NULL;

	

	protected:
	ID3D12RootSignature*				m_pd3dGraphicsRootSignature = NULL;

	int									m_nGameObjects = 0;
	CGameObject							**m_ppGameObjects = NULL;

	int									m_nBillboardObjects = 0;
	CGameObject							**m_ppBillboardObjects = NULL;

	int									m_nShaders = 0;
	CShader								**m_ppShaders = NULL;

	CSkyBox								*m_pSkyBox = NULL;
	CHeightMapTerrain*					m_pTerrain = NULL;

	CBillboardShader*					m_pBillboardShader = NULL; // Added for billboard shader
	CTexture*							m_pBillboardTexture = NULL; // Added for billboard texture

	CSparkleShader*						m_pSparkleShader = NULL;  // 스파클 셰이더
	//CGameObject*						m_pSparkleObject = NULL;     // 스파클 객체

	LIGHT								*m_pLights = NULL;
	int									m_nLights = 0;

	XMFLOAT4							m_xmf4GlobalAmbient;

	ID3D12Resource						*m_pd3dcbLights = NULL;
	LIGHTS								*m_pcbMappedLights = NULL;

protected:
// ObjectMap.raw 로드용
	CRawFormatImage* m_pObjectMap = NULL;  

	CGameObject* m_pWater = NULL;  // 호수 오브젝트
	CWaterShader* m_pWaterShader = NULL;  // 물 셰이더
	CTexture* m_pWaterTexture = NULL;  // 물 텍스처
	float m_fTime = 0.0f;  // 시간 누적

	//AABB 디버깅
	CDebugShader* m_pDebugShader = NULL;  // 디버그 셰이더
	CAABBWireframeMesh* m_pPlayerAABBMesh = NULL;  // 플레이어 AABB 메시
	CAABBWireframeMesh** m_ppHelicopterAABBMeshes = NULL;  // 헬리콥터 AABB 메시 배열
	int m_nHelicopterAABBMeshes = 0;  // 헬리콥터 AABB 메시 개수

	struct CollidedHelicopter
	{
		int nIndex;  // 헬리콥터 인덱스
		float fCollisionTime;  // 충돌 발생 시간
	};

	// 충돌한 헬리콥터 인덱스 배열
	CollidedHelicopter* m_pCollidedHelicopters = NULL;  // 충돌한 헬리콥터 인덱스 배열
	int m_nCollidedHelicopters = 0;  // 충돌한 헬리콥터 개수
	int m_nCollidedHelicoptersCapacity = 0;  // 배열 용량
	float m_fHelicopterRemovalDelay = 0.0f;  // 충돌 후 제거까지 걸리는 시간 (초)

protected:
	ID3D12Device* m_pd3dDevice = NULL;  // 디바이스 저장용

public:
	static CDescriptorHeap*				m_pDescriptorHeap;

	static void CreateCbvSrvDescriptorHeaps(ID3D12Device* pd3dDevice, int nConstantBufferViews, int nShaderResourceViews);
	static void CreateConstantBufferViews(ID3D12Device* pd3dDevice, int nConstantBufferViews, ID3D12Resource* pd3dConstantBuffers, UINT nStride);
	static D3D12_GPU_DESCRIPTOR_HANDLE CreateConstantBufferView(ID3D12Device* pd3dDevice, ID3D12Resource* pd3dConstantBuffer, UINT nStride);
	static D3D12_GPU_DESCRIPTOR_HANDLE CreateConstantBufferView(ID3D12Device* pd3dDevice, D3D12_GPU_VIRTUAL_ADDRESS d3dGpuVirtualAddress, UINT nStride);
	static void CreateShaderResourceViews(ID3D12Device* pd3dDevice, CTexture* pTexture, UINT nDescriptorHeapIndex, UINT nRootParameterStartIndex);
	static void CreateShaderResourceView(ID3D12Device* pd3dDevice, CTexture* pTexture, int nIndex, UINT nRootParameterStartIndex);
	static void CreateShaderResourceView(ID3D12Device* pd3dDevice, CTexture* pTexture, int nIndex);

	static D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandleForHeapStart() { return(m_pDescriptorHeap->m_pd3dCbvSrvDescriptorHeap->GetCPUDescriptorHandleForHeapStart()); }
	static D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandleForHeapStart() { return(m_pDescriptorHeap->m_pd3dCbvSrvDescriptorHeap->GetGPUDescriptorHandleForHeapStart()); }

	static D3D12_CPU_DESCRIPTOR_HANDLE GetCPUCbvDescriptorStartHandle() { return(m_pDescriptorHeap->m_d3dCbvCPUDescriptorStartHandle); }
	static D3D12_GPU_DESCRIPTOR_HANDLE GetGPUCbvDescriptorStartHandle() { return(m_pDescriptorHeap->m_d3dCbvGPUDescriptorStartHandle); }
	static D3D12_GPU_DESCRIPTOR_HANDLE GetGPUCbvDescriptorNextHandle() { return(m_pDescriptorHeap->m_d3dCbvGPUDescriptorNextHandle); }
	static D3D12_CPU_DESCRIPTOR_HANDLE GetCPUSrvDescriptorStartHandle() { return(m_pDescriptorHeap->m_d3dSrvCPUDescriptorStartHandle); }
	static D3D12_GPU_DESCRIPTOR_HANDLE GetGPUSrvDescriptorStartHandle() { return(m_pDescriptorHeap->m_d3dSrvGPUDescriptorStartHandle); }

private:
	// 스파클 파티클
	struct SparkleParticle
	{
		XMFLOAT3 position;      // 현재 위치
		XMFLOAT3 direction;      // 퍼져나가는 방향 (정규화된 벡터)
		float speed;            // 속도
		float lifeTime;         // 생명주기 (0.0 ~ 1.0)
		float maxDistance;      // 최대 거리
	};

	// 스파클 상수 버퍼
	struct SparkleConstantBuffer
	{
		XMFLOAT3 center;
		float maxDistance;
	};

	// 새로운 SparkleSystem 구조체 추가
	struct SparkleSystem
	{
		SparkleParticle* pParticles = NULL;
		int nParticles = 0;
		XMFLOAT3 center;
		float maxRadius = 0.0f;
		float time = 0.0f;
		bool bActive = false;

		// 렌더링 관련
		CPointMesh* pMesh = NULL;
		CGameObject* pObject = NULL;
		ID3D12Resource* pd3dcbSparkle = NULL;
		SparkleConstantBuffer* pcbMappedSparkle = NULL;
	};

	// 기존 단일 스파클 변수
	//SparkleParticle* m_pSparkleParticles = NULL;
	//int m_nSparkleParticles = 0;
	//XMFLOAT3 m_xmf3SparkleCenter = XMFLOAT3(920.0f, 745.0f, 1270.0f); // 중심점
	//float m_fSparkleRadius = 0.0f; // 초기 반지름
	//float m_fSparkleMaxRadius = 15.0f; // 최대 반지름
	//float m_fSparkleTime = 0.0f; // 경과 시간

	// 새로운 배열 변수
	SparkleSystem* m_pSparkleSystems = NULL;
	int m_nSparkleSystems = 0;
	int m_nSparkleSystemsCapacity = 10;  // 최대 10개 시스템

	// 스파클 상수 버퍼 변수
	//ID3D12Resource* m_pd3dcbSparkle = NULL;
	//SparkleConstantBuffer* m_pcbMappedSparkle = NULL;

	// Tessellation LOD 상수 버퍼
	struct TessellationConstantBuffer
	{
		XMFLOAT3 cameraPosition;        // 카메라 위치
		float tessellationFactor;       // 기본 Factor
		float minTessellationFactor;    // 최소 Factor
		float maxTessellationFactor;    // 최대 Factor
		float tessellationDistance;     // 거리 기준
	};

	ID3D12Resource* m_pd3dcbTessellation = NULL;
	TessellationConstantBuffer* m_pcbMappedTessellation = NULL;
};
