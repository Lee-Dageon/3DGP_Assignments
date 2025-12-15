//-----------------------------------------------------------------------------
// File: CScene.cpp
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "Scene.h"
#include "GameFramework.h"
#include "FullScreenMesh.h"
#include "Shader.h"
#include "WaterShader.h"
#include "SparkleShader.h"

CDescriptorHeap* CScene::m_pDescriptorHeap = NULL;

CDescriptorHeap::CDescriptorHeap()
{
	m_d3dSrvCPUDescriptorStartHandle.ptr = NULL;
	m_d3dSrvGPUDescriptorStartHandle.ptr = NULL;
}

CDescriptorHeap::~CDescriptorHeap()
{
	if (m_pd3dCbvSrvDescriptorHeap) m_pd3dCbvSrvDescriptorHeap->Release();
}

void CScene::CreateCbvSrvDescriptorHeaps(ID3D12Device* pd3dDevice, int nConstantBufferViews, int nShaderResourceViews)
{
	D3D12_DESCRIPTOR_HEAP_DESC d3dDescriptorHeapDesc;
	d3dDescriptorHeapDesc.NumDescriptors = nConstantBufferViews + nShaderResourceViews; //CBVs + SRVs 
	d3dDescriptorHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	d3dDescriptorHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
	d3dDescriptorHeapDesc.NodeMask = 0;
	pd3dDevice->CreateDescriptorHeap(&d3dDescriptorHeapDesc, __uuidof(ID3D12DescriptorHeap), (void**)&m_pDescriptorHeap->m_pd3dCbvSrvDescriptorHeap);

	m_pDescriptorHeap->m_d3dCbvCPUDescriptorStartHandle = m_pDescriptorHeap->m_pd3dCbvSrvDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
	m_pDescriptorHeap->m_d3dCbvGPUDescriptorStartHandle = m_pDescriptorHeap->m_pd3dCbvSrvDescriptorHeap->GetGPUDescriptorHandleForHeapStart();
	m_pDescriptorHeap->m_d3dSrvCPUDescriptorStartHandle.ptr = m_pDescriptorHeap->m_d3dCbvCPUDescriptorStartHandle.ptr + (::gnCbvSrvDescriptorIncrementSize * nConstantBufferViews);
	m_pDescriptorHeap->m_d3dSrvGPUDescriptorStartHandle.ptr = m_pDescriptorHeap->m_d3dCbvGPUDescriptorStartHandle.ptr + (::gnCbvSrvDescriptorIncrementSize * nConstantBufferViews);

	m_pDescriptorHeap->m_d3dCbvCPUDescriptorNextHandle = m_pDescriptorHeap->m_d3dCbvCPUDescriptorStartHandle;
	m_pDescriptorHeap->m_d3dCbvGPUDescriptorNextHandle = m_pDescriptorHeap->m_d3dCbvGPUDescriptorStartHandle;
	m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle = m_pDescriptorHeap->m_d3dSrvCPUDescriptorStartHandle;
	m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle = m_pDescriptorHeap->m_d3dSrvGPUDescriptorStartHandle;
}

void CScene::CreateConstantBufferViews(ID3D12Device* pd3dDevice, int nConstantBufferViews, ID3D12Resource* pd3dConstantBuffers, UINT nStride)
{
	D3D12_GPU_VIRTUAL_ADDRESS d3dGpuVirtualAddress = pd3dConstantBuffers->GetGPUVirtualAddress();
	D3D12_CONSTANT_BUFFER_VIEW_DESC d3dCBVDesc;
	d3dCBVDesc.SizeInBytes = nStride;
	for (int j = 0; j < nConstantBufferViews; j++)
	{
		d3dCBVDesc.BufferLocation = d3dGpuVirtualAddress + (nStride * j);
		pd3dDevice->CreateConstantBufferView(&d3dCBVDesc, m_pDescriptorHeap->m_d3dCbvCPUDescriptorNextHandle);
		m_pDescriptorHeap->m_d3dCbvCPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
		m_pDescriptorHeap->m_d3dCbvGPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
	}
}

D3D12_GPU_DESCRIPTOR_HANDLE CScene::CreateConstantBufferView(ID3D12Device* pd3dDevice, ID3D12Resource* pd3dConstantBuffer, UINT nStride)
{
	D3D12_CONSTANT_BUFFER_VIEW_DESC d3dCBVDesc;
	d3dCBVDesc.SizeInBytes = nStride;
	d3dCBVDesc.BufferLocation = pd3dConstantBuffer->GetGPUVirtualAddress();
	pd3dDevice->CreateConstantBufferView(&d3dCBVDesc, m_pDescriptorHeap->m_d3dCbvCPUDescriptorNextHandle);
	D3D12_GPU_DESCRIPTOR_HANDLE d3dCbvGPUDescriptorHandle = m_pDescriptorHeap->m_d3dCbvGPUDescriptorNextHandle;
	m_pDescriptorHeap->m_d3dCbvCPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
	m_pDescriptorHeap->m_d3dCbvGPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;

	return(d3dCbvGPUDescriptorHandle);
}

D3D12_GPU_DESCRIPTOR_HANDLE CScene::CreateConstantBufferView(ID3D12Device* pd3dDevice, D3D12_GPU_VIRTUAL_ADDRESS d3dGpuVirtualAddress, UINT nStride)
{
	D3D12_CONSTANT_BUFFER_VIEW_DESC d3dCBVDesc;
	d3dCBVDesc.SizeInBytes = nStride;
	d3dCBVDesc.BufferLocation = d3dGpuVirtualAddress;
	pd3dDevice->CreateConstantBufferView(&d3dCBVDesc, m_pDescriptorHeap->m_d3dCbvCPUDescriptorNextHandle);
	D3D12_GPU_DESCRIPTOR_HANDLE d3dCbvGPUDescriptorHandle = m_pDescriptorHeap->m_d3dCbvGPUDescriptorNextHandle;
	m_pDescriptorHeap->m_d3dCbvCPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
	m_pDescriptorHeap->m_d3dCbvGPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;

	return(d3dCbvGPUDescriptorHandle);
}

void CScene::CreateShaderResourceViews(ID3D12Device* pd3dDevice, CTexture* pTexture, UINT nDescriptorHeapIndex, UINT nRootParameterStartIndex)
{
	m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle.ptr += (::gnCbvSrvDescriptorIncrementSize * nDescriptorHeapIndex);
	m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle.ptr += (::gnCbvSrvDescriptorIncrementSize * nDescriptorHeapIndex);

	int nTextures = pTexture->GetTextures();
	for (int i = 0; i < nTextures; i++)
	{
		ID3D12Resource* pShaderResource = pTexture->GetResource(i);
		D3D12_SHADER_RESOURCE_VIEW_DESC d3dShaderResourceViewDesc = pTexture->GetShaderResourceViewDesc(i);
		pd3dDevice->CreateShaderResourceView(pShaderResource, &d3dShaderResourceViewDesc, m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle);
		m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;

		pTexture->SetGpuDescriptorHandle(i, m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle);
		m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
	}
	int nRootParameters = pTexture->GetRootParameters();
	for (int i = 0; i < nRootParameters; i++) pTexture->SetRootParameterIndex(i, nRootParameterStartIndex + i);
}

void CScene::CreateShaderResourceView(ID3D12Device* pd3dDevice, CTexture* pTexture, int nIndex, UINT nRootParameterStartIndex)
{
	ID3D12Resource* pShaderResource = pTexture->GetResource(nIndex);
	D3D12_GPU_DESCRIPTOR_HANDLE d3dGpuDescriptorHandle = pTexture->GetGpuDescriptorHandle(nIndex);
	if (pShaderResource && !d3dGpuDescriptorHandle.ptr)
	{
		D3D12_SHADER_RESOURCE_VIEW_DESC d3dShaderResourceViewDesc = pTexture->GetShaderResourceViewDesc(nIndex);
		pd3dDevice->CreateShaderResourceView(pShaderResource, &d3dShaderResourceViewDesc, m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle);
		m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;

		pTexture->SetGpuDescriptorHandle(nIndex, m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle);
		m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;

		pTexture->SetRootParameterIndex(nIndex, nRootParameterStartIndex + nIndex);
	}
}

void CScene::CreateShaderResourceView(ID3D12Device* pd3dDevice, CTexture* pTexture, int nIndex)
{
	ID3D12Resource* pShaderResource = pTexture->GetResource(nIndex);
	D3D12_GPU_DESCRIPTOR_HANDLE d3dGpuDescriptorHandle = pTexture->GetGpuDescriptorHandle(nIndex);
	if (pShaderResource && !d3dGpuDescriptorHandle.ptr)
	{
		D3D12_SHADER_RESOURCE_VIEW_DESC d3dShaderResourceViewDesc = pTexture->GetShaderResourceViewDesc(nIndex);
		pd3dDevice->CreateShaderResourceView(pShaderResource, &d3dShaderResourceViewDesc, m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle);
		m_pDescriptorHeap->m_d3dSrvCPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;

		pTexture->SetGpuDescriptorHandle(nIndex, m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle);
		m_pDescriptorHeap->m_d3dSrvGPUDescriptorNextHandle.ptr += ::gnCbvSrvDescriptorIncrementSize;
	}
}

CScene::CScene(CGameFramework* pGameFramework)
{
	m_pGameFramework = pGameFramework;
}

CScene::~CScene()
{
}

void CScene::BuildDefaultLightsAndMaterials()
{
	m_nLights = 4;
	m_pLights = new LIGHT[m_nLights];
	::ZeroMemory(m_pLights, sizeof(LIGHT) * m_nLights);

	m_xmf4GlobalAmbient = XMFLOAT4(0.15f, 0.15f, 0.15f, 1.0f);

	m_pLights[0].m_bEnable = true;
	m_pLights[0].m_nType = POINT_LIGHT;
	m_pLights[0].m_fRange = 1000.0f;
	m_pLights[0].m_xmf4Ambient = XMFLOAT4(0.1f, 0.0f, 0.0f, 1.0f);
	m_pLights[0].m_xmf4Diffuse = XMFLOAT4(0.8f, 0.0f, 0.0f, 1.0f);
	m_pLights[0].m_xmf4Specular = XMFLOAT4(0.5f, 0.5f, 0.5f, 0.0f);
	m_pLights[0].m_xmf3Position = XMFLOAT3(30.0f, 30.0f, 30.0f);
	m_pLights[0].m_xmf3Direction = XMFLOAT3(0.0f, 0.0f, 0.0f);
	m_pLights[0].m_xmf3Attenuation = XMFLOAT3(1.0f, 0.001f, 0.0001f);
	m_pLights[1].m_bEnable = true;
	m_pLights[1].m_nType = SPOT_LIGHT;
	m_pLights[1].m_fRange = 500.0f;
	m_pLights[1].m_xmf4Ambient = XMFLOAT4(0.1f, 0.1f, 0.1f, 1.0f);
	m_pLights[1].m_xmf4Diffuse = XMFLOAT4(0.4f, 0.4f, 0.4f, 1.0f);
	m_pLights[1].m_xmf4Specular = XMFLOAT4(0.3f, 0.3f, 0.3f, 0.0f);
	m_pLights[1].m_xmf3Position = XMFLOAT3(-50.0f, 20.0f, -5.0f);
	m_pLights[1].m_xmf3Direction = XMFLOAT3(0.0f, 0.0f, 1.0f);
	m_pLights[1].m_xmf3Attenuation = XMFLOAT3(1.0f, 0.01f, 0.0001f);
	m_pLights[1].m_fFalloff = 8.0f;
	m_pLights[1].m_fPhi = (float)cos(XMConvertToRadians(40.0f));
	m_pLights[1].m_fTheta = (float)cos(XMConvertToRadians(20.0f));
	m_pLights[2].m_bEnable = true;
	m_pLights[2].m_nType = DIRECTIONAL_LIGHT;
	m_pLights[2].m_xmf4Ambient = XMFLOAT4(0.3f, 0.3f, 0.3f, 1.0f);
	m_pLights[2].m_xmf4Diffuse = XMFLOAT4(0.7f, 0.7f, 0.7f, 1.0f);
	m_pLights[2].m_xmf4Specular = XMFLOAT4(0.4f, 0.4f, 0.4f, 0.0f);
	m_pLights[2].m_xmf3Direction = XMFLOAT3(1.0f, 0.0f, 0.0f); 
	m_pLights[3].m_bEnable = true;
	m_pLights[3].m_nType = SPOT_LIGHT;
	m_pLights[3].m_fRange = 600.0f;
	m_pLights[3].m_xmf4Ambient = XMFLOAT4(0.3f, 0.3f, 0.3f, 1.0f);
	m_pLights[3].m_xmf4Diffuse = XMFLOAT4(0.3f, 0.7f, 0.0f, 1.0f);
	m_pLights[3].m_xmf4Specular = XMFLOAT4(0.3f, 0.3f, 0.3f, 0.0f);
	m_pLights[3].m_xmf3Position = XMFLOAT3(50.0f, 30.0f, 30.0f);
	m_pLights[3].m_xmf3Direction = XMFLOAT3(0.0f, 1.0f, 1.0f);
	m_pLights[3].m_xmf3Attenuation = XMFLOAT3(1.0f, 0.01f, 0.0001f);
	m_pLights[3].m_fFalloff = 8.0f;
	m_pLights[3].m_fPhi = (float)cos(XMConvertToRadians(90.0f));
	m_pLights[3].m_fTheta = (float)cos(XMConvertToRadians(30.0f));
}

//void CScene::CreateSparkleParticles(int nParticles)
//{
//	// 기존 파티클 해제
//	if (m_pSparkleParticles)
//	{
//		delete[] m_pSparkleParticles;
//		m_pSparkleParticles = NULL;
//	}
//
//	m_nSparkleParticles = nParticles;
//	m_pSparkleParticles = new SparkleParticle[nParticles];
//
//	// 구 표면에 균등 분포로 점 생성
//	// Fibonacci 방식 사용 (간단하고 효율적)
//	float goldenAngle = 3.14159265359f * (3.0f - sqrt(5.0f)); // 황금각
//
//	for (int i = 0; i < nParticles; i++)
//	{
//		float theta = goldenAngle * i; // 각도
//		float y = 1.0f - (2.0f * i) / (nParticles - 1.0f); // -1 ~ 1
//		float radius = sqrt(1.0f - y * y); // 구면 반지름
//
//		// 구면 좌표를 3D 좌표로 변환
//		XMFLOAT3 direction = XMFLOAT3(
//			cos(theta) * radius,
//			y,
//			sin(theta) * radius
//		);
//
//		// 정규화
//		float length = sqrt(direction.x * direction.x +
//			direction.y * direction.y +
//			direction.z * direction.z);
//		if (length > 0.001f)
//		{
//			direction.x /= length;
//			direction.y /= length;
//			direction.z /= length;
//		}
//
//		// ========== 수정 부분 ==========
//		// 구 표면에 점 배치 (초기 반지름 사용)
//		float initialRadius = 0.0f; // 테스트용 작은 반지름
//		m_pSparkleParticles[i].position = XMFLOAT3(
//			m_xmf3SparkleCenter.x + direction.x * initialRadius,
//			m_xmf3SparkleCenter.y + direction.y * initialRadius,
//			m_xmf3SparkleCenter.z + direction.z * initialRadius
//		);
//		// ===============================
//		m_pSparkleParticles[i].direction = direction;
//		m_pSparkleParticles[i].speed = 50.0f + (rand() % 50); // 50~100 속도
//		m_pSparkleParticles[i].lifeTime = 0.0f;
//		m_pSparkleParticles[i].maxDistance = m_fSparkleMaxRadius;
//	}
//}

int CScene::CreateSparkleSystemAt(ID3D12Device* pd3dDevice,
	ID3D12GraphicsCommandList* pd3dCommandList,
	XMFLOAT3 position,
	int nParticles)
{
	// 빈 슬롯 찾기
	for (int i = 0; i < m_nSparkleSystemsCapacity; i++)
	{
		if (!m_pSparkleSystems[i].bActive)
		{
			SparkleSystem& system = m_pSparkleSystems[i];

			// ========== 1. 파티클 생성 ==========
			system.nParticles = nParticles;
			system.center = position;
			system.maxRadius = 30.0f;  // 최대 반지름
			system.time = 0.0f;
			system.bActive = true;

			system.pParticles = new SparkleParticle[nParticles];

			// Fibonacci sphere 알고리즘으로 파티클 생성
			float goldenAngle = 3.14159265359f * (3.0f - sqrt(5.0f));

			for (int j = 0; j < nParticles; j++)
			{
				float theta = goldenAngle * j;
				float y = 1.0f - (2.0f * j) / (nParticles - 1.0f);
				float radius = sqrt(1.0f - y * y);

				// 구면 좌표를 3D 좌표로 변환
				XMFLOAT3 direction = XMFLOAT3(
					cos(theta) * radius,
					y,
					sin(theta) * radius
				);

				// 정규화
				float length = sqrt(direction.x * direction.x +
					direction.y * direction.y +
					direction.z * direction.z);
				if (length > 0.001f)
				{
					direction.x /= length;
					direction.y /= length;
					direction.z /= length;
				}

				// 초기 위치 (중심에서 시작)
				float initialRadius = 0.0f;
				system.pParticles[j].position = XMFLOAT3(
					system.center.x + direction.x * initialRadius,
					system.center.y + direction.y * initialRadius,
					system.center.z + direction.z * initialRadius
				);

				system.pParticles[j].direction = direction;
				system.pParticles[j].speed = 50.0f + (rand() % 50); // 50~100 속도
				system.pParticles[j].lifeTime = 0.0f;
				system.pParticles[j].maxDistance = system.maxRadius;
			}
			// ======================================

			// ========== 2. 메시 생성 ==========
			// 점 위치 배열 생성
			XMFLOAT3* pSparklePositions = new XMFLOAT3[nParticles];
			for (int j = 0; j < nParticles; j++)
			{
				pSparklePositions[j] = system.pParticles[j].position;
			}

			// CPointMesh 생성 (pd3dDevice, pd3dCommandList 필요)
			// 주의: 이 함수는 BuildObjects에서 호출되므로 파라미터로 받아야 함
			// 또는 멤버 변수로 저장해두고 사용
			// 일단 여기서는 NULL 체크 후 생성
			if (m_pd3dDevice && pd3dCommandList)
			{
				system.pMesh = new CPointMesh(m_pd3dDevice, pd3dCommandList,
					nParticles, pSparklePositions);
			}

			delete[] pSparklePositions;
			// ======================================

			// ========== 3. 오브젝트 생성 ==========
			system.pObject = new CGameObject(1, 1);
			if (system.pMesh)
			{
				system.pObject->SetMesh(0, system.pMesh);
			}

			// 월드 변환 행렬을 Identity로 설정
			XMMATRIX mtxIdentity = XMMatrixIdentity();
			XMStoreFloat4x4(&system.pObject->m_xmf4x4Transform, mtxIdentity);
			XMStoreFloat4x4(&system.pObject->m_xmf4x4World, mtxIdentity);
			system.pObject->UpdateTransform(NULL);

			// 머티리얼 설정 (셰이더는 공유)
			if (m_pSparkleShader)
			{
				CMaterial* pSparkleMaterial = new CMaterial();
				pSparkleMaterial->SetShader(m_pSparkleShader);
				system.pObject->SetMaterial(0, pSparkleMaterial);
			}
			// ======================================

			// ========== 4. 상수 버퍼 생성 ==========
			if (m_pd3dDevice && pd3dCommandList)
			{
				UINT ncbSparkleBytes = ((sizeof(SparkleConstantBuffer) + 255) & ~255);
				system.pd3dcbSparkle = ::CreateBufferResource(m_pd3dDevice, pd3dCommandList, NULL,
					ncbSparkleBytes, D3D12_HEAP_TYPE_UPLOAD,
					D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER, NULL);

				system.pd3dcbSparkle->Map(0, NULL, (void**)&system.pcbMappedSparkle);

				// 초기값 설정
				if (system.pcbMappedSparkle)
				{
					system.pcbMappedSparkle->center = system.center;
					system.pcbMappedSparkle->maxDistance = system.maxRadius;
				}
			}
			// ======================================

			m_nSparkleSystems++;
			return i;  // 시스템 인덱스 반환
		}
	}
	return -1;  // 실패 (용량 초과)
}

void CScene::UpdateSparkleSystem(int nIndex, float fTimeElapsed)
{
	// 유효성 검사
	if (nIndex < 0 || nIndex >= m_nSparkleSystemsCapacity)
		return;

	SparkleSystem& system = m_pSparkleSystems[nIndex];
	if (!system.bActive || !system.pParticles)
		return;

	// 시간 업데이트
	system.time += fTimeElapsed;

	// 각 파티클 위치 업데이트 (기존 AnimateObjects 로직 활용)
	for (int i = 0; i < system.nParticles; i++)
	{
		SparkleParticle& particle = system.pParticles[i];

		// 거리 계산 (시간에 따라 증가)
		float initialRadius = 0.0f;
		float distance = initialRadius + (particle.speed * system.time);

		// 최대 거리 제한
		if (distance > particle.maxDistance)
		{
			distance = particle.maxDistance;
		}

		// 새 위치 계산 (중심 + 방향 * 거리)
		particle.position.x = system.center.x + particle.direction.x * distance;
		particle.position.y = system.center.y + particle.direction.y * distance;
		particle.position.z = system.center.z + particle.direction.z * distance;

		// 생명주기 업데이트 (0.0 ~ 1.0)
		particle.lifeTime = system.time / 5.0f; // 5초에 걸쳐 0~1
		if (particle.lifeTime > 1.0f)
		{
			particle.lifeTime = 1.0f;
		}
	}

	// 상수 버퍼 업데이트
	if (system.pcbMappedSparkle)
	{
		system.pcbMappedSparkle->center = system.center;
		system.pcbMappedSparkle->maxDistance = system.maxRadius;
	}
}

void CScene::RemoveSparkleSystem(int nIndex)
{
	// 유효성 검사
	if (nIndex < 0 || nIndex >= m_nSparkleSystemsCapacity)
		return;

	SparkleSystem& system = m_pSparkleSystems[nIndex];
	if (!system.bActive)
		return;

	// ========== 1. 파티클 배열 해제 ==========
	if (system.pParticles)

	{
		delete[] system.pParticles;
		system.pParticles = NULL;
	}
	// ======================================

	// ========== 2. 메시 해제(필요 없음) ==========
	//if (system.pMesh)
	//{
	//	system.pMesh->Release();
	//	system.pMesh = NULL;
	//}
	// ======================================

	// ========== 3. 오브젝트 해제 ==========
	if (system.pObject)
	{
		//// 머티리얼 해제(필요 없음)
		//if (system.pObject->m_ppMaterials && system.pObject->m_ppMaterials[0])
		//{
		//	system.pObject->m_ppMaterials[0]->Release();
		//	system.pObject->m_ppMaterials[0] = NULL;
		//}
	
		system.pObject->Release();
		system.pObject = NULL;
	}
	// ======================================

	// ========== 4. 상수 버퍼 해제 ==========
	if (system.pd3dcbSparkle)
	{
		if (system.pcbMappedSparkle)
		{
			system.pd3dcbSparkle->Unmap(0, NULL);
			system.pcbMappedSparkle = NULL;
		}
		system.pd3dcbSparkle->Release();
		system.pd3dcbSparkle = NULL;
	}
	// ======================================

	// ========== 5. 상태 초기화 ==========
	system.bActive = false;
	system.nParticles = 0;
	system.time = 0.0f;
	m_nSparkleSystems--;
	// ======================================
}

void CScene::UpdateSparkleSystemBuffer(ID3D12GraphicsCommandList* pd3dCommandList, int nIndex)
{
	// 유효성 검사
	if (nIndex < 0 || nIndex >= m_nSparkleSystemsCapacity)
		return;

	SparkleSystem& system = m_pSparkleSystems[nIndex];
	if (!system.bActive || !system.pParticles || !system.pObject ||
		!system.pObject->m_ppMeshes || !system.pObject->m_ppMeshes[0])
		return;

	CPointMesh* pMesh = (CPointMesh*)system.pObject->m_ppMeshes[0];

	// 위치 배열 준비
	XMFLOAT3* pPositions = new XMFLOAT3[system.nParticles];
	for (int i = 0; i < system.nParticles; i++)
	{
		pPositions[i] = system.pParticles[i].position;
	}

	// 버퍼 업데이트
	pMesh->UpdatePositions(pd3dCommandList, pPositions, system.nParticles);

	delete[] pPositions;
}

//void CScene::UpdateSparkleBuffer(ID3D12GraphicsCommandList* pd3dCommandList)
//{
//	if (m_pSparkleParticles && m_nSparkleParticles > 0 &&
//		m_pSparkleObject && m_pSparkleObject->m_ppMeshes && m_pSparkleObject->m_ppMeshes[0])
//	{
//		CPointMesh* pMesh = (CPointMesh*)m_pSparkleObject->m_ppMeshes[0];  // 직접 접근
//
//		// 위치 배열 준비
//		XMFLOAT3* pPositions = new XMFLOAT3[m_nSparkleParticles];
//		for (int i = 0; i < m_nSparkleParticles; i++)
//		{
//			pPositions[i] = m_pSparkleParticles[i].position;
//		}
//
//		// 버퍼 업데이트
//		pMesh->UpdatePositions(pd3dCommandList, pPositions, m_nSparkleParticles);
//
//		delete[] pPositions;
//	}
//}

// 빌드 오브젝트
void CScene::BuildObjects(ID3D12Device* pd3dDevice, ID3D12GraphicsCommandList* pd3dCommandList)
{
	m_pd3dGraphicsRootSignature = CreateGraphicsRootSignature(pd3dDevice);

	// 디바이스 저장
	m_pd3dDevice = pd3dDevice;

	// 디스크립터 힙 생성 시 메뉴 텍스처를 위한 SRV 1개 추가
	m_pDescriptorHeap = new CDescriptorHeap();
	CreateCbvSrvDescriptorHeaps(pd3dDevice, 0, 500); //SuperCobra(17), Gunship(2), Player(1), Skybox(1), Terrain(3), MainMenu(1) + Billboards(20) = 45

	BuildDefaultLightsAndMaterials();

	// 셰이더 배열 크기를 3으로 늘림 (Object + UI + Billboard)
	m_nShaders = 3;
	m_ppShaders = new CShader * [m_nShaders];

	CObjectsShader* pObjectsShader = new CObjectsShader();
	pObjectsShader->AddRef(); // 셰이더의 참조 횟수를 1로 만듦
	pObjectsShader->CreateShader(pd3dDevice, pd3dCommandList, m_pd3dGraphicsRootSignature);
	pObjectsShader->BuildObjects(pd3dDevice, pd3dCommandList, m_pd3dGraphicsRootSignature, NULL);
	m_ppShaders[0] = pObjectsShader;

	m_pSkyBox = new CSkyBox(pd3dDevice, pd3dCommandList, m_pd3dGraphicsRootSignature);

	XMFLOAT3 xmf3Scale(18.0f, 6.0f, 18.0f);
	XMFLOAT4 xmf4Color(0.0f, 0.5f, 0.0f, 0.0f);
	m_pTerrain = new CHeightMapTerrain(pd3dDevice, pd3dCommandList, m_pd3dGraphicsRootSignature, _T("Terrain/HeightMap.raw"), 257, 257, 257, 257, xmf3Scale, xmf4Color);

	// UI Shader
	CUIShader* pUIShader = new CUIShader();
	pUIShader->AddRef(); // 셰이더의 참조 횟수를 1로 만듦
	pUIShader->CreateShader(pd3dDevice, pd3dCommandList);
	m_ppShaders[1] = pUIShader;

	m_pMainMenuObject = new CGameObject(1, 1);

	CFullScreenMesh* pScreenQuadMesh = new CFullScreenMesh(pd3dDevice, pd3dCommandList);
	m_pMainMenuObject->SetMesh(0, pScreenQuadMesh);

	// 1 Texture, 0 Static Sampler, 1 Root Parameter
	CTexture* pMainMenuTexture = new CTexture(1, RESOURCE_TEXTURE2D, 0, 1);
	pMainMenuTexture->LoadTextureFromDDSFile(pd3dDevice, pd3dCommandList, L"Model/Textures/StartImage.dds", RESOURCE_TEXTURE2D, 0);
	// SRV for Main Menu Texture
	CScene::CreateShaderResourceView(pd3dDevice, pMainMenuTexture, 0);
	pMainMenuTexture->SetRootParameterIndex(0, 0); // CUIShader의 루트 시그니처에서 텍스처는 0번 파라미터임

	CMaterial* pMainMenuMaterial = new CMaterial();
	pMainMenuMaterial->SetTexture(pMainMenuTexture);
	pMainMenuMaterial->SetShader(pUIShader);

	m_pMainMenuObject->SetMaterial(0, pMainMenuMaterial);

	// Scene.cpp의 BuildObjects 함수에서, 빌보드 생성 전에 추가:

	// ObjectMap.raw 로드 (빌보드 배치용)
	// ObjectMap 크기는 HeightMap과 동일해야 함 (257x257)
	XMFLOAT3 terrainScale = m_pTerrain->GetScale();
	int nObjectMapWidth = m_pTerrain->GetRawImageWidth();  // 257
	int nObjectMapLength = m_pTerrain->GetRawImageLength(); // 257
	m_pObjectMap = new CRawFormatImage(_T("Terrain/ObjectsMap.raw"), nObjectMapWidth, nObjectMapLength, true);

	// 빌보드 셰이더 생성
	m_pBillboardShader = new CBillboardShader(); // Assign to member
	m_pBillboardShader->AddRef();
	m_pBillboardShader->CreateShader(pd3dDevice, pd3dCommandList, m_pd3dGraphicsRootSignature);
	m_ppShaders[2] = m_pBillboardShader;

	// 디버그 셰이더 생성 (AABB Wireframe 렌더링용)
	m_pDebugShader = new CDebugShader();
	m_pDebugShader->AddRef();
	m_pDebugShader->CreateShader(pd3dDevice, pd3dCommandList, m_pd3dGraphicsRootSignature);

	// 빌보드 텍스처 로드
	m_pBillboardTexture = new CTexture(1, RESOURCE_TEXTURE2D, 0, 1);
	m_pBillboardTexture->LoadTextureFromDDSFile(pd3dDevice, pd3dCommandList, L"Model/Textures/Flower01.dds", RESOURCE_TEXTURE2D, 0); // Example texture
	CScene::CreateShaderResourceView(pd3dDevice, m_pBillboardTexture, 0);
	m_pBillboardTexture->SetRootParameterIndex(0, 12); // 빌보드 텍스처 루트 파라미터 인덱스 (t17)
	
	// 빌보드 객체 배열 할당
	m_nBillboardObjects = 1;
	m_ppBillboardObjects = new CGameObject * [1];
	m_ppBillboardObjects[0] = NULL;  // 초기화


	// ObjectMap을 순회하면서 빌보드 위치 수집
	std::vector<XMFLOAT3> billboardPositions;
	int nMapWidth = m_pObjectMap->GetRawImageWidth();
	int nMapLength = m_pObjectMap->GetRawImageLength();

	for (int z = 0; z < nMapLength; z++)
	{
		for (int x = 0; x < nMapWidth; x++)
		{
			BYTE objectValue = m_pObjectMap->GetRawImagePixel(x, z);

			if (objectValue >=200)  // 빌보드 배치 영역
			{
				// 픽셀 좌표를 월드 좌표로 변환
				float worldX = x * terrainScale.x;
				float worldZ = z * terrainScale.z;
				float worldY = m_pTerrain->GetHeight(worldX, worldZ) + 1.0f;

				billboardPositions.push_back(XMFLOAT3(worldX, worldY, worldZ));
			}
		}
	}

	// 벡터를 배열로 변환
	int nValidBillboards = (int)billboardPositions.size();
	XMFLOAT3* pBillboardPositions = new XMFLOAT3[nValidBillboards];
	for (int i = 0; i < nValidBillboards; i++)
	{
		pBillboardPositions[i] = billboardPositions[i];
	}

	CPointMesh* pBillboardMesh =
		new CPointMesh(pd3dDevice, pd3dCommandList, nValidBillboards, pBillboardPositions);
	delete[] pBillboardPositions; // 메시가 복사했으니 삭제


	// 하나의 CGameObject 생성
	CGameObject* pBillboardObject = new CGameObject(1, 1);
	pBillboardObject->SetMesh(0, pBillboardMesh);

	// 월드 변환 행렬을 Identity로 설정 (빌보드 위치가 이미 월드 좌표)
	XMMATRIX mtxIdentity = XMMatrixIdentity();
	XMStoreFloat4x4(&pBillboardObject->m_xmf4x4Transform, mtxIdentity);
	XMStoreFloat4x4(&pBillboardObject->m_xmf4x4World, mtxIdentity);
	pBillboardObject->UpdateTransform(NULL); // Identity 행렬로 초기화

	// 머티리얼 설정
	CMaterial* pBillboardMaterial = new CMaterial();
	pBillboardMaterial->SetShader(m_pBillboardShader);
	pBillboardMaterial->SetTexture(m_pBillboardTexture);
	pBillboardObject->SetMaterial(0, pBillboardMaterial);

	m_ppBillboardObjects[0] = pBillboardObject;

	// ========== 스파클 배열 추가 ==========
	m_nSparkleSystemsCapacity = 10;
	m_pSparkleSystems = new SparkleSystem[m_nSparkleSystemsCapacity];
	for (int i = 0; i < m_nSparkleSystemsCapacity; i++)
	{
		m_pSparkleSystems[i].bActive = false;
		m_pSparkleSystems[i].pParticles = NULL;
		m_pSparkleSystems[i].pMesh = NULL;
		m_pSparkleSystems[i].pObject = NULL;
		m_pSparkleSystems[i].pd3dcbSparkle = NULL;
		m_pSparkleSystems[i].pcbMappedSparkle = NULL;
	}

	// 스파클 셰이더 생성
	m_pSparkleShader = new CSparkleShader();
	m_pSparkleShader->AddRef();
	m_pSparkleShader->CreateShader(pd3dDevice, pd3dCommandList, m_pd3dGraphicsRootSignature);

	//// 스파클 객체 생성
	//m_pSparkleObject = new CGameObject(1, 1);
	//m_pSparkleObject->SetMesh(0, pSparkleMesh);

	//// 월드 변환 행렬을 Identity로 설정
	//XMStoreFloat4x4(&m_pSparkleObject->m_xmf4x4Transform, mtxIdentity);
	//XMStoreFloat4x4(&m_pSparkleObject->m_xmf4x4World, mtxIdentity);
	//m_pSparkleObject->UpdateTransform(NULL);

	//// 머티리얼 설정
	//CMaterial* pSparkleMaterial = new CMaterial();
	//pSparkleMaterial->SetShader(m_pSparkleShader);
	//// 텍스처는 나중에 추가 (일단 없어도 됨)
	//m_pSparkleObject->SetMaterial(0, pSparkleMaterial);

	//m_fSparkleTime = 0.0f; // 초기화

	// ======================================

	CreateShaderVariables(pd3dDevice, pd3dCommandList);

	/////////////////////// 호수 생성 코드 ///////////////////////
	// 호수 생성
	m_pWater = new CGameObject(1, 1);

	// 호수 메시 생성 (평면)
	float fLakeSize = 50000.0f;  // 호수 크기
	float fLakeY = 450.0f;  // 호수 높이 (지형 높이에 맞춰 조정)
	CTexturedRectMesh* pWaterMesh = new CTexturedRectMesh(pd3dDevice, pd3dCommandList, fLakeSize, 0.0f, fLakeSize, 0.0f, fLakeY, 0.0f);
	m_pWater->SetMesh(0, pWaterMesh);

	// 물 셰이더 생성
	m_pWaterShader = new CWaterShader();
	m_pWaterShader->AddRef();
	m_pWaterShader->CreateShader(pd3dDevice, pd3dCommandList, m_pd3dGraphicsRootSignature);

	// 물 텍스처 로드
	m_pWaterTexture = new CTexture(1, RESOURCE_TEXTURE2D, 0, 1);
	m_pWaterTexture->LoadTextureFromDDSFile(pd3dDevice, pd3dCommandList, L"Image/Water_Detail_Texture_0.dds", RESOURCE_TEXTURE2D, 0);
	CScene::CreateShaderResourceView(pd3dDevice, m_pWaterTexture, 0);
	m_pWaterTexture->SetRootParameterIndex(0, 13); // t18 사용 (Root Signature에 추가 필요)

	// 머티리얼 설정
	CMaterial* pWaterMaterial = new CMaterial();
	pWaterMaterial->SetShader(m_pWaterShader);
	pWaterMaterial->SetTexture(m_pWaterTexture);
	m_pWater->SetMaterial(0, pWaterMaterial);

	// ========== AABB 메시 생성 (디버그용) ==========
	// 플레이어 AABB 메시 생성 (초기값으로 생성, 나중에 UpdateAABB로 업데이트)
	XMFLOAT3 dummyMin(-1.0f, -1.0f, -1.0f);
	XMFLOAT3 dummyMax(1.0f, 1.0f, 1.0f);
	m_pPlayerAABBMesh = new CAABBWireframeMesh(pd3dDevice, pd3dCommandList, dummyMin, dummyMax);

	// 헬리콥터 AABB 메시들 생성
	if (pObjectsShader)
	{
		int nObjects = pObjectsShader->GetNumberOfObjects();
		m_nHelicopterAABBMeshes = nObjects;
		m_ppHelicopterAABBMeshes = new CAABBWireframeMesh * [m_nHelicopterAABBMeshes];
		for (int i = 0; i < m_nHelicopterAABBMeshes; i++)
		{
			m_ppHelicopterAABBMeshes[i] = new CAABBWireframeMesh(pd3dDevice, pd3dCommandList, dummyMin, dummyMax);
		}
	}
	// ==========================================

	// 충돌한 헬리콥터 인덱스 배열 초기화
	m_nCollidedHelicopters = 0;
	m_nCollidedHelicoptersCapacity = 10;	//최대 충돌 헬리콥터 수
	m_pCollidedHelicopters = new CollidedHelicopter[m_nCollidedHelicoptersCapacity];
	m_fHelicopterRemovalDelay = 2.0f;  // 2초 후 제거

}

void CScene::ReleaseObjects()
{
	if (m_pMainMenuObject) m_pMainMenuObject->Release();

	if (m_pd3dGraphicsRootSignature) m_pd3dGraphicsRootSignature->Release();

	ReleaseShaderVariables();

	if (m_ppShaders)
	{
		for (int i = 0; i < m_nShaders; i++)
		{
			if (m_ppShaders[i])
			{
				m_ppShaders[i]->ReleaseShaderVariables();
				m_ppShaders[i]->ReleaseObjects();
				m_ppShaders[i]->Release();
			}
		}
		delete[] m_ppShaders;
	}

	if (m_pTerrain) delete m_pTerrain;
	if (m_pSkyBox) delete m_pSkyBox;

	// Water Object Release
	// 주의: m_pWater->Release()가 내부적으로 CMaterial을 해제하면서
	// m_pWaterShader와 m_pWaterTexture도 해제하므로 중복 해제하지 않음
	if (m_pWater)
	{
		m_pWater->Release();
		m_pWater = NULL;
	}

	// 이미 해제되었으므로 NULL로만 설정
	m_pWaterShader = NULL;
	m_pWaterTexture = NULL;

	// 빌보드 해제
	if (m_ppBillboardObjects)
	{
		if (m_ppBillboardObjects[0]) {
			m_ppBillboardObjects[0]->Release();
		}
		delete[] m_ppBillboardObjects;
	}
	//if (m_pSparkleObject)
	//{
	//	m_pSparkleObject->Release();
	//	m_pSparkleObject = NULL;
	//}

	//Sparkle Shader Release
	if (m_pSparkleShader)
	{
		m_pSparkleShader->ReleaseShaderVariables();
		m_pSparkleShader->ReleaseObjects();
		m_pSparkleShader->Release();
		m_pSparkleShader = NULL;
	}

	if (m_ppGameObjects)
	{
		for (int i = 0; i < m_nGameObjects; i++) if (m_ppGameObjects[i]) m_ppGameObjects[i]->Release();
		delete[] m_ppGameObjects;
	}

	if (m_pLights) delete[] m_pLights;

	// 디버그 셰이더 해제
	if (m_pDebugShader)
	{
		m_pDebugShader->ReleaseShaderVariables();
		m_pDebugShader->ReleaseObjects();
		m_pDebugShader->Release();
		m_pDebugShader = NULL;
	}

	// 플레이어 AABB 메시 해제
	if (m_pPlayerAABBMesh)
	{
		m_pPlayerAABBMesh->Release();
		m_pPlayerAABBMesh = NULL;
	}

	// 헬리콥터 AABB 메시들 해제
	if (m_ppHelicopterAABBMeshes)
	{
		for (int i = 0; i < m_nHelicopterAABBMeshes; i++)
		{
			if (m_ppHelicopterAABBMeshes[i])
			{
				m_ppHelicopterAABBMeshes[i]->Release();
				m_ppHelicopterAABBMeshes[i] = NULL;
			}
		}
		delete[] m_ppHelicopterAABBMeshes;
		m_ppHelicopterAABBMeshes = NULL;
	}
	m_nHelicopterAABBMeshes = 0;

	// 충돌한 헬리콥터 인덱스 배열 해제
	if (m_pCollidedHelicopters)
	{
		delete[] m_pCollidedHelicopters;
		m_pCollidedHelicopters = NULL;
	}
	m_nCollidedHelicopters = 0;
	m_nCollidedHelicoptersCapacity = 0;


	// Release Descriptor Heap Finally
	if (m_pDescriptorHeap) delete m_pDescriptorHeap;
}

ID3D12RootSignature* CScene::CreateGraphicsRootSignature(ID3D12Device* pd3dDevice)
{
	ID3D12RootSignature* pd3dGraphicsRootSignature = NULL;

	D3D12_DESCRIPTOR_RANGE pd3dDescriptorRanges[12];

	pd3dDescriptorRanges[0].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[0].NumDescriptors = 1;
	pd3dDescriptorRanges[0].BaseShaderRegister = 6; //t6: gtxtAlbedoTexture
	pd3dDescriptorRanges[0].RegisterSpace = 0;
	pd3dDescriptorRanges[0].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	pd3dDescriptorRanges[1].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[1].NumDescriptors = 1;
	pd3dDescriptorRanges[1].BaseShaderRegister = 7; //t7: gtxtSpecularTexture
	pd3dDescriptorRanges[1].RegisterSpace = 0;
	pd3dDescriptorRanges[1].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	pd3dDescriptorRanges[2].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[2].NumDescriptors = 1;
	pd3dDescriptorRanges[2].BaseShaderRegister = 8; //t8: gtxtNormalTexture
	pd3dDescriptorRanges[2].RegisterSpace = 0;
	pd3dDescriptorRanges[2].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	pd3dDescriptorRanges[3].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[3].NumDescriptors = 1;
	pd3dDescriptorRanges[3].BaseShaderRegister = 9; //t9: gtxtMetallicTexture
	pd3dDescriptorRanges[3].RegisterSpace = 0;
	pd3dDescriptorRanges[3].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	pd3dDescriptorRanges[4].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[4].NumDescriptors = 1;
	pd3dDescriptorRanges[4].BaseShaderRegister = 10; //t10: gtxtEmissionTexture
	pd3dDescriptorRanges[4].RegisterSpace = 0;
	pd3dDescriptorRanges[4].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	pd3dDescriptorRanges[5].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[5].NumDescriptors = 1;
	pd3dDescriptorRanges[5].BaseShaderRegister = 11; //t11: gtxtDetailAlbedoTexture
	pd3dDescriptorRanges[5].RegisterSpace = 0;
	pd3dDescriptorRanges[5].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	pd3dDescriptorRanges[6].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[6].NumDescriptors = 1;
	pd3dDescriptorRanges[6].BaseShaderRegister = 12; //t12: gtxtDetailNormalTexture
	pd3dDescriptorRanges[6].RegisterSpace = 0;
	pd3dDescriptorRanges[6].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	pd3dDescriptorRanges[7].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[7].NumDescriptors = 1;
	pd3dDescriptorRanges[7].BaseShaderRegister = 13; //t13: gtxtSkyBoxTexture
	pd3dDescriptorRanges[7].RegisterSpace = 0;
	pd3dDescriptorRanges[7].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	pd3dDescriptorRanges[8].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[8].NumDescriptors = 3;
	pd3dDescriptorRanges[8].BaseShaderRegister = 14; //t14~16: gtxtTerrainTexture
	pd3dDescriptorRanges[8].RegisterSpace = 0;
	pd3dDescriptorRanges[8].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	pd3dDescriptorRanges[9].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[9].NumDescriptors = 1;
	pd3dDescriptorRanges[9].BaseShaderRegister = 17; //t17: gtxtBillboards[]
	pd3dDescriptorRanges[9].RegisterSpace = 0;
	pd3dDescriptorRanges[9].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	// 물 텍스처 추가
	pd3dDescriptorRanges[10].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[10].NumDescriptors = 1;
	pd3dDescriptorRanges[10].BaseShaderRegister = 18; //t18: gtxtWaterTexture
	pd3dDescriptorRanges[10].RegisterSpace = 0;
	pd3dDescriptorRanges[10].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;

	// Shadow Map 텍스처 추가 (11번째)
	pd3dDescriptorRanges[11].RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
	pd3dDescriptorRanges[11].NumDescriptors = 1;
	pd3dDescriptorRanges[11].BaseShaderRegister = 19; //t19: gtxtShadowMap
	pd3dDescriptorRanges[11].RegisterSpace = 0;
	pd3dDescriptorRanges[11].OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;


	D3D12_ROOT_PARAMETER pd3dRootParameters[18];

	pd3dRootParameters[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	pd3dRootParameters[0].Descriptor.ShaderRegister = 1; //Camera
	pd3dRootParameters[0].Descriptor.RegisterSpace = 0;
	pd3dRootParameters[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	pd3dRootParameters[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
	pd3dRootParameters[1].Constants.Num32BitValues = 37;	//33->37
	pd3dRootParameters[1].Constants.ShaderRegister = 2; //GameObject
	pd3dRootParameters[1].Constants.RegisterSpace = 0;
	pd3dRootParameters[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	pd3dRootParameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	pd3dRootParameters[2].Descriptor.ShaderRegister = 4; //Lights
	pd3dRootParameters[2].Descriptor.RegisterSpace = 0;
	pd3dRootParameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	pd3dRootParameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[3].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[3].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[0]);
	pd3dRootParameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	pd3dRootParameters[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[4].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[4].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[1]);
	pd3dRootParameters[4].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	pd3dRootParameters[5].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[5].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[5].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[2]);
	pd3dRootParameters[5].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	pd3dRootParameters[6].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[6].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[6].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[3]);
	pd3dRootParameters[6].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	pd3dRootParameters[7].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[7].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[7].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[4]);
	pd3dRootParameters[7].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	pd3dRootParameters[8].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[8].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[8].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[5]);
	pd3dRootParameters[8].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	pd3dRootParameters[9].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[9].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[9].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[6]);
	pd3dRootParameters[9].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	pd3dRootParameters[10].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[10].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[10].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[7]);
	pd3dRootParameters[10].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	pd3dRootParameters[11].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[11].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[11].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[8]);
	pd3dRootParameters[11].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;	//Domain Shader도 사용할 수 있도록 ALL 로 수정
	
	// 빌보드 텍스처 파라미터 추가
	pd3dRootParameters[12].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[12].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[12].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[9]);
	pd3dRootParameters[12].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	// 물 텍스처 파라미터 추가
	pd3dRootParameters[13].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[13].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[13].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[10]);
	pd3dRootParameters[13].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	// 스파클 상수 버퍼 파라미터 추가
	pd3dRootParameters[14].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	pd3dRootParameters[14].Descriptor.ShaderRegister = 3; // register(b3)
	pd3dRootParameters[14].Descriptor.RegisterSpace = 0;
	pd3dRootParameters[14].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
	
	// Tessellation 상수 버퍼 파라미터 추가
	pd3dRootParameters[15].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	pd3dRootParameters[15].Descriptor.ShaderRegister = 5; // register(b5)
	pd3dRootParameters[15].Descriptor.RegisterSpace = 0;
	pd3dRootParameters[15].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	// Shadow Map 상수 버퍼 파라미터 추가 (새로운 파라미터)
	pd3dRootParameters[16].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
	pd3dRootParameters[16].Descriptor.ShaderRegister = 6; // register(b6) - Shadow Map 전용
	pd3dRootParameters[16].Descriptor.RegisterSpace = 0;
	pd3dRootParameters[16].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

	// Shadow Map 텍스처 파라미터 추가 (17번째)
	pd3dRootParameters[17].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
	pd3dRootParameters[17].DescriptorTable.NumDescriptorRanges = 1;
	pd3dRootParameters[17].DescriptorTable.pDescriptorRanges = &(pd3dDescriptorRanges[11]);
	pd3dRootParameters[17].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	// Static Sampler 설정(샘플러 규칙)
	D3D12_STATIC_SAMPLER_DESC pd3dSamplerDescs[3];
	// Wrap Sampler
	pd3dSamplerDescs[0].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
	pd3dSamplerDescs[0].AddressU = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	pd3dSamplerDescs[0].AddressV = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	pd3dSamplerDescs[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
	pd3dSamplerDescs[0].MipLODBias = 0;
	pd3dSamplerDescs[0].MaxAnisotropy = 1;
	pd3dSamplerDescs[0].ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
	pd3dSamplerDescs[0].MinLOD = 0;
	pd3dSamplerDescs[0].MaxLOD = D3D12_FLOAT32_MAX;
	pd3dSamplerDescs[0].ShaderRegister = 0;
	pd3dSamplerDescs[0].RegisterSpace = 0;
	pd3dSamplerDescs[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;	// Domain에서 사용할 수 있도록 ALL 로 수정
	
	// Clamp Sampler
	pd3dSamplerDescs[1].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
	pd3dSamplerDescs[1].AddressU = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
	pd3dSamplerDescs[1].AddressV = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
	pd3dSamplerDescs[1].AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
	pd3dSamplerDescs[1].MipLODBias = 0;
	pd3dSamplerDescs[1].MaxAnisotropy = 1;
	pd3dSamplerDescs[1].ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
	pd3dSamplerDescs[1].MinLOD = 0;
	pd3dSamplerDescs[1].MaxLOD = D3D12_FLOAT32_MAX;
	pd3dSamplerDescs[1].ShaderRegister = 1;
	pd3dSamplerDescs[1].RegisterSpace = 0;
	pd3dSamplerDescs[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

	// Shadow Map 비교용 Sampler (2번째)
	pd3dSamplerDescs[2].Filter = D3D12_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;
	pd3dSamplerDescs[2].AddressU = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
	pd3dSamplerDescs[2].AddressV = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
	pd3dSamplerDescs[2].AddressW = D3D12_TEXTURE_ADDRESS_MODE_BORDER;
	pd3dSamplerDescs[2].MipLODBias = 0;
	pd3dSamplerDescs[2].MaxAnisotropy = 1;
	pd3dSamplerDescs[2].ComparisonFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;  // Shadow Map 비교
	pd3dSamplerDescs[2].BorderColor = D3D12_STATIC_BORDER_COLOR_OPAQUE_WHITE;
	pd3dSamplerDescs[2].MinLOD = 0;
	pd3dSamplerDescs[2].MaxLOD = D3D12_FLOAT32_MAX;
	pd3dSamplerDescs[2].ShaderRegister = 2;  // register(s2)
	pd3dSamplerDescs[2].RegisterSpace = 0;
	pd3dSamplerDescs[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
	
	D3D12_ROOT_SIGNATURE_FLAGS d3dRootSignatureFlags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
		//| D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS 
		//| D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS;
	D3D12_ROOT_SIGNATURE_DESC d3dRootSignatureDesc;
	::ZeroMemory(&d3dRootSignatureDesc, sizeof(D3D12_ROOT_SIGNATURE_DESC));
	d3dRootSignatureDesc.NumParameters = _countof(pd3dRootParameters);
	d3dRootSignatureDesc.pParameters = pd3dRootParameters;
	d3dRootSignatureDesc.NumStaticSamplers = _countof(pd3dSamplerDescs);
	d3dRootSignatureDesc.pStaticSamplers = pd3dSamplerDescs;
	d3dRootSignatureDesc.Flags = d3dRootSignatureFlags;

	ID3DBlob* pd3dSignatureBlob = NULL;
	ID3DBlob* pd3dErrorBlob = NULL;
	D3D12SerializeRootSignature(&d3dRootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &pd3dSignatureBlob, &pd3dErrorBlob);
	pd3dDevice->CreateRootSignature(0, pd3dSignatureBlob->GetBufferPointer(), pd3dSignatureBlob->GetBufferSize(), __uuidof(ID3D12RootSignature), (void**)&pd3dGraphicsRootSignature);
	if (pd3dSignatureBlob) pd3dSignatureBlob->Release();
	if (pd3dErrorBlob) pd3dErrorBlob->Release();

	return(pd3dGraphicsRootSignature);
}

void CScene::CreateShaderVariables(ID3D12Device* pd3dDevice, ID3D12GraphicsCommandList* pd3dCommandList)
{
	// Create Lights Constant Buffer
	UINT ncbElementBytes = ((sizeof(LIGHTS) + 255) & ~255); //256 
	m_pd3dcbLights = ::CreateBufferResource(pd3dDevice, pd3dCommandList, NULL, ncbElementBytes, D3D12_HEAP_TYPE_UPLOAD, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER, NULL);

	m_pd3dcbLights->Map(0, NULL, (void**)&m_pcbMappedLights);

	// Tessellation 상수 버퍼 생성
	UINT ncbTessBytes = ((sizeof(TessellationConstantBuffer) + 255) & ~255);
	m_pd3dcbTessellation = ::CreateBufferResource(pd3dDevice, pd3dCommandList, NULL,
		ncbTessBytes, D3D12_HEAP_TYPE_UPLOAD,
		D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER, NULL);

	m_pd3dcbTessellation->Map(0, NULL, (void**)&m_pcbMappedTessellation);

	// 초기값 설정
	if (m_pcbMappedTessellation)
	{
		m_pcbMappedTessellation->cameraPosition = XMFLOAT3(0.0f, 0.0f, 0.0f);
		m_pcbMappedTessellation->tessellationFactor = 1.0f;
		m_pcbMappedTessellation->minTessellationFactor = 1.0f;
		m_pcbMappedTessellation->maxTessellationFactor = 64.0f;
		m_pcbMappedTessellation->tessellationDistance = 1000.0f;
	}
}

// 셰이더 변수 업데이트
void CScene::UpdateShaderVariables(ID3D12GraphicsCommandList* pd3dCommandList, CCamera* pCamera)
{
	::memcpy(m_pcbMappedLights->m_pLights, m_pLights, sizeof(LIGHT) * m_nLights);
	::memcpy(&m_pcbMappedLights->m_xmf4GlobalAmbient, &m_xmf4GlobalAmbient, sizeof(XMFLOAT4));
	::memcpy(&m_pcbMappedLights->m_nLights, &m_nLights, sizeof(int));

	// Tessellation 상수 버퍼 업데이트
	if (m_pcbMappedTessellation && pCamera)
	{
		XMFLOAT3 cameraPos = pCamera->GetPosition();
		m_pcbMappedTessellation->cameraPosition = cameraPos;
		// 다른 값들은 CreateShaderVariables에서 설정한 값 유지
	}
}

void CScene::ReleaseShaderVariables()
{
	if (m_pd3dcbLights)
	{
		m_pd3dcbLights->Unmap(0, NULL);
		m_pd3dcbLights->Release();
	}

	if (m_pTerrain) m_pTerrain->ReleaseShaderVariables();
	if (m_pSkyBox) m_pSkyBox->ReleaseShaderVariables();

	// Tessellation 상수 버퍼 해제
	if (m_pd3dcbTessellation)
	{
		m_pd3dcbTessellation->Unmap(0, NULL);
		m_pd3dcbTessellation->Release();
		m_pd3dcbTessellation = NULL;
		m_pcbMappedTessellation = NULL;
	}
}

void CScene::ReleaseUploadBuffers()
{
	if (m_pTerrain) m_pTerrain->ReleaseUploadBuffers();
	if (m_pSkyBox) m_pSkyBox->ReleaseUploadBuffers();

	for (int i = 0; i < m_nShaders; i++) m_ppShaders[i]->ReleaseUploadBuffers();
	for (int i = 0; i < m_nGameObjects; i++) m_ppGameObjects[i]->ReleaseUploadBuffers();
}

bool CScene::OnProcessingMouseMessage(HWND hWnd, UINT nMessageID, WPARAM wParam, LPARAM lParam)
{
	return(false);
}

bool CScene::OnProcessingKeyboardMessage(HWND hWnd, UINT nMessageID, WPARAM wParam, LPARAM lParam)
{
	switch (nMessageID)
	{
	case WM_KEYDOWN:
		switch (wParam)
		{
			/*
		case 'W': m_ppGameObjects[0]->MoveForward(+1.0f); break;
		case 'S': m_ppGameObjects[0]->MoveForward(-1.0f); break;
		case 'A': m_ppGameObjects[0]->MoveStrafe(-1.0f); break;
		case 'D': m_ppGameObjects[0]->MoveStrafe(+1.0f); break;
		case 'Q': m_ppGameObjects[0]->MoveUp(+1.0f); break;
		case 'R': m_ppGameObjects[0]->MoveUp(-1.0f); break;*/
		default:
			break;
		}
		break;
	default:
		break;
	}
	return(false);
}

bool CScene::ProcessInput(UCHAR* pKeysBuffer)
{
	return(false);
}

void CScene::AnimateObjects(float fTimeElapsed, ID3D12GraphicsCommandList* pd3dCommandList)
{
	for (int i = 0; i < m_nGameObjects; i++) if (m_ppGameObjects[i]) m_ppGameObjects[i]->Animate(fTimeElapsed, NULL);
	for (int i = 0; i < m_nGameObjects; i++) if (m_ppGameObjects[i]) m_ppGameObjects[i]->UpdateTransform(NULL);

	for (int i = 0; i < m_nShaders; i++) if (m_ppShaders[i]) m_ppShaders[i]->AnimateObjects(fTimeElapsed);

	if (m_pLights)
	{
		m_pLights[1].m_xmf3Position = m_pPlayer->GetPosition();
		m_pLights[1].m_xmf3Direction = m_pPlayer->GetLookVector();
	}

	m_fTime += fTimeElapsed;  // 시간 누적

	// 물 셰이더에 시간 전달
	if (m_pWaterShader)
	{
		m_pWaterShader->SetTime(m_fTime);
	}


	// ========== 스파클 시스템 업데이트 ==========
	if (m_pSparkleSystems)
	{
		for (int i = 0; i < m_nSparkleSystemsCapacity; i++)
		{
			if (m_pSparkleSystems[i].bActive)
			{
				UpdateSparkleSystem(i, fTimeElapsed);

				// 생명주기 체크 (5초 후 제거)
				if (m_pSparkleSystems[i].time >= 5.0f)
				{
					RemoveSparkleSystem(i);
				}
			}
		}
	}
	// ==========================================

	// ========== 헬리콥터들이 플레이어를 바라보도록 회전 ==========
	if (m_pPlayer && m_ppShaders && m_ppShaders[0])
	{
		CObjectsShader* pObjectsShader = dynamic_cast<CObjectsShader*>(m_ppShaders[0]);
		if (pObjectsShader)
		{
			XMFLOAT3 playerPosition = m_pPlayer->GetPosition();
			int nObjects = pObjectsShader->GetNumberOfObjects();

			for (int i = 0; i < nObjects; i++)
			{
				CGameObject* pHelicopter = pObjectsShader->GetObject(i);
				if (pHelicopter)
				{
					XMFLOAT3 heliPosition = pHelicopter->GetPosition();

					// 플레이어를 향하는 방향 벡터 (수평면에서만)
					float dx = playerPosition.x - heliPosition.x;
					float dz = playerPosition.z - heliPosition.z;

					// 거리가 너무 가까우면 회전 안 함
					float distance = sqrtf(dx * dx + dz * dz);
					if (distance > 0.1f)
					{
						// Y축 회전 각도 계산 (atan2: -180도 ~ 180도)
						float fYaw = XMConvertToDegrees(atan2f(dx, dz));

						// 헬리콥터의 현재 위치 가져오기
						XMFLOAT3 currentPos = pHelicopter->GetPosition();

						// 회전 행렬과 위치 행렬 조합
						XMMATRIX mtxRotation = XMMatrixRotationY(XMConvertToRadians(fYaw));
						XMMATRIX mtxTranslation = XMMatrixTranslation(currentPos.x, currentPos.y, currentPos.z);
						XMMATRIX mtxWorld = mtxRotation * mtxTranslation;

						XMFLOAT4X4 xmf4x4World;
						XMStoreFloat4x4(&xmf4x4World, mtxWorld);
						pHelicopter->m_xmf4x4Transform = xmf4x4World;
					}
				}
			}
		}
	}
	// ============================================================
	// ========== 충돌 검사 추가 부분 ==========
   // 플레이어와 다른 헬리콥터들 간의 충돌 검사
	if (m_pPlayer && m_ppShaders && m_ppShaders[0])
	{
		// 플레이어의 월드 AABB 계산
		XMFLOAT3 playerMin, playerMax;
		m_pPlayer->GetWorldAABB(playerMin, playerMax);

		// ========== 여기에 스케일 다운 코드 추가 ==========
		// AABB 크기를 축소 (더 작게 보이게)
		XMFLOAT3 center = XMFLOAT3(
			(playerMin.x + playerMax.x) * 0.5f,
			(playerMin.y + playerMax.y) * 0.5f,
			(playerMin.z + playerMax.z) * 0.5f
		);
		XMFLOAT3 size = XMFLOAT3(
			(playerMax.x - playerMin.x) * 0.5f,
			(playerMax.y - playerMin.y) * 0.5f,
			(playerMax.z - playerMin.z) * 0.5f
		);

		playerMin = XMFLOAT3(center.x - size.x * 0.5f, center.y - size.y * 0.5f, center.z - size.z * 0.5f);
		playerMax = XMFLOAT3(center.x + size.x * 0.5f, center.y + size.y * 0.5f, center.z + size.z * 0.5f);
		// ================================================

		// CObjectsShader로 캐스팅해서 헬리콥터 객체들에 접근
		CObjectsShader* pObjectsShader = dynamic_cast<CObjectsShader*>(m_ppShaders[0]);
		if (pObjectsShader)
		{
			int nObjects = pObjectsShader->GetNumberOfObjects();

			// 각 헬리콥터와 플레이어 간 충돌 검사
			for (int i = 0; i < nObjects; i++)
			{
				CGameObject* pHelicopter = pObjectsShader->GetObject(i);
				if (pHelicopter)
				{
					// 헬리콥터의 월드 AABB 계산
					XMFLOAT3 heliMin, heliMax;

					pHelicopter->UpdateTransform(NULL);

					pHelicopter->GetWorldAABB(heliMin, heliMax);

					// 충돌 검사
					// 튕겨져 나가는 효과 구현
					if (CGameObject::CheckAABBCollision(playerMin, playerMax, heliMin, heliMax))
					{
						// ========== 튕겨나가는 효과 + 위치 분리 ==========

						// 1. 플레이어와 헬리콥터의 중심점 계산
						XMFLOAT3 playerCenter = XMFLOAT3(
							(playerMin.x + playerMax.x) * 0.5f,
							(playerMin.y + playerMax.y) * 0.5f,
							(playerMin.z + playerMax.z) * 0.5f
						);

						XMFLOAT3 heliCenter = XMFLOAT3(
							(heliMin.x + heliMax.x) * 0.5f,
							(heliMin.y + heliMax.y) * 0.5f,
							(heliMin.z + heliMax.z) * 0.5f
						);

						// 2. 충돌 방향 벡터 계산 (플레이어에서 헬리콥터로)
						XMFLOAT3 collisionDir = XMFLOAT3(
							heliCenter.x - playerCenter.x,
							heliCenter.y - playerCenter.y,
							heliCenter.z - playerCenter.z
						);

						// 정규화
						float dirLength = sqrtf(
							collisionDir.x * collisionDir.x +
							collisionDir.y * collisionDir.y +
							collisionDir.z * collisionDir.z
						);

						if (dirLength > 0.001f && isfinite(dirLength) && dirLength < 10000.0f)
						{
							XMFLOAT3 normal = XMFLOAT3(
								collisionDir.x / dirLength,
								collisionDir.y / dirLength,
								collisionDir.z / dirLength
							);

							// 3. 충돌 깊이 계산 (겹침 정도)
							// AABB 크기 합의 절반 정도를 최소 분리 거리로 사용
							float playerSize = sqrtf(
								(playerMax.x - playerMin.x) * (playerMax.x - playerMin.x) +
								(playerMax.y - playerMin.y) * (playerMax.y - playerMin.y) +
								(playerMax.z - playerMin.z) * (playerMax.z - playerMin.z)
							);

							float heliSize = sqrtf(
								(heliMax.x - heliMin.x) * (heliMax.x - heliMin.x) +
								(heliMax.y - heliMin.y) * (heliMax.y - heliMin.y) +
								(heliMax.z - heliMin.z) * (heliMax.z - heliMin.z)
							);

							float minSeparation = (playerSize + heliSize) * 0.5f;  // 최소 분리 거리

							// 4. 위치 분리 (중요!)
							// 플레이어는 반대 방향으로, 헬리콥터는 정방향으로 이동
							float separationDistance = minSeparation * 0.5f;  // 각각 절반씩 이동

							XMFLOAT3 playerPosition = m_pPlayer->GetPosition();
							XMFLOAT3 heliPosition = pHelicopter->GetPosition();

							// 플레이어 위치 분리 (반대 방향)
							XMFLOAT3 playerSeparation = XMFLOAT3(
								-normal.x * separationDistance,
								-normal.y * separationDistance * 0.3f,  // Y축은 약하게
								-normal.z * separationDistance
							);

							XMFLOAT3 newPlayerPos = XMFLOAT3(
								playerPosition.x + playerSeparation.x,
								playerPosition.y + playerSeparation.y,
								playerPosition.z + playerSeparation.z
							);

							// 헬리콥터 위치 분리 (정방향)
							XMFLOAT3 heliSeparation = XMFLOAT3(
								normal.x * separationDistance * 2.0f,
								normal.y * separationDistance * 0.3f,
								normal.z * separationDistance * 2.0f
							);

							XMFLOAT3 newHeliPos = XMFLOAT3(
								heliPosition.x + heliSeparation.x,
								heliPosition.y + heliSeparation.y,
								heliPosition.z + heliSeparation.z
							);

							// 위치 업데이트
							m_pPlayer->SetPosition(newPlayerPos);
							pHelicopter->SetPosition(newHeliPos.x, newHeliPos.y, newHeliPos.z);
							pHelicopter->UpdateTransform(NULL);

							// 5. 튕겨나가는 속도 설정 (반사 벡터 계산 없이)
							float fBounceForce = 20.0f;  // 튕김 강도


							XMFLOAT3 playerVelocity = m_pPlayer->GetVelocity();


							// 충돌 방향으로 튕김
							XMFLOAT3 bounceVelocity = XMFLOAT3(
								-normal.x * fBounceForce,
								-normal.y * fBounceForce * 0.3f,
								-normal.z * fBounceForce
							);

							// bounceVelocity 유효성 검사
							if (!isfinite(bounceVelocity.x)) bounceVelocity.x = 0.0f;
							if (!isfinite(bounceVelocity.y)) bounceVelocity.y = 0.0f;
							if (!isfinite(bounceVelocity.z)) bounceVelocity.z = 0.0f;

							// 기존 속도는 80% 유지하고 튕김 속도 추가 (70% -> 80%로 증가)
							XMFLOAT3 newPlayerVelocity = XMFLOAT3(
								playerVelocity.x * 0.8f + bounceVelocity.x,  // 기존 속도 유지!
								playerVelocity.y * 0.8f + bounceVelocity.y,
								playerVelocity.z * 0.8f + bounceVelocity.z
							);

							m_pPlayer->SetVelocity(newPlayerVelocity);

							// 헬리콥터도 약간 튕김 (선택사항)
							// 헬리콥터는 정지 상태로 가정하고, 충돌 방향으로 약간 이동
						}
						// ==========================================

						// 충돌한 헬리콥터 인덱스 저장 (제거는 나중에)
						if (m_nCollidedHelicopters < m_nCollidedHelicoptersCapacity)
						{
							// 중복 체크 (같은 헬리콥터가 여러 번 추가되지 않도록)
							bool bAlreadyAdded = false;
							for (int k = 0; k < m_nCollidedHelicopters; k++)
							{
								if (m_pCollidedHelicopters[k].nIndex == i)
								{
									bAlreadyAdded = true;
									break;
								}
							}

							if (!bAlreadyAdded)
							{
								m_pCollidedHelicopters[m_nCollidedHelicopters].nIndex = i;
								m_pCollidedHelicopters[m_nCollidedHelicopters].fCollisionTime = m_fTime;  // 현재 시간 저장
								m_nCollidedHelicopters++;
							}
						}
						// ==========================================
					}
				}
			}

			// ========== 충돌한 헬리콥터들 시간 체크 후 제거 ==========
			if (m_nCollidedHelicopters > 0 && m_ppShaders && m_ppShaders[0])
			{
				CObjectsShader* pObjectsShader = dynamic_cast<CObjectsShader*>(m_ppShaders[0]);
				if (pObjectsShader)
				{
					// 제거할 헬리콥터 인덱스 배열
					int* pIndicesToRemove = new int[m_nCollidedHelicopters];
					int nIndicesToRemove = 0;

					// 시간이 지난 헬리콥터 찾기
					for (int k = 0; k < m_nCollidedHelicopters; k++)
					{
						float fTimeElapsed = m_fTime - m_pCollidedHelicopters[k].fCollisionTime;

						// 충돌 후 일정 시간이 지났으면 제거 목록에 추가
						if (fTimeElapsed >= m_fHelicopterRemovalDelay)
						{
							pIndicesToRemove[nIndicesToRemove++] = m_pCollidedHelicopters[k].nIndex;
						}
					}

					// 제거할 헬리콥터가 있으면
					if (nIndicesToRemove > 0)
					{
						// 인덱스를 내림차순으로 정렬 (큰 인덱스부터 제거)
						for (int i = 0; i < nIndicesToRemove - 1; i++)
						{
							for (int j = 0; j < nIndicesToRemove - 1 - i; j++)
							{
								if (pIndicesToRemove[j] < pIndicesToRemove[j + 1])
								{
									int temp = pIndicesToRemove[j];
									pIndicesToRemove[j] = pIndicesToRemove[j + 1];
									pIndicesToRemove[j + 1] = temp;
								}
							}
						}

						// 큰 인덱스부터 제거
						for (int k = 0; k < nIndicesToRemove; k++)
						{
							int nIndex = pIndicesToRemove[k];
							CGameObject* pHelicopter = pObjectsShader->GetObject(nIndex);
							// 헬리콥터 제거
							if (pHelicopter)
							{
								// ========== 스파클 바로 생성 ==========
								XMFLOAT3 heliPosition = pHelicopter->GetPosition();
								if (m_pd3dDevice && pd3dCommandList)
								{
									CreateSparkleSystemAt(m_pd3dDevice, pd3dCommandList,
										heliPosition, 200);
								}
								// ======================================
								// 헬리콥터 제거
								pHelicopter->Release();
								pObjectsShader->SetObject(nIndex, NULL);

								// AABB 메시도 해제
								if (nIndex < m_nHelicopterAABBMeshes && m_ppHelicopterAABBMeshes[nIndex])
								{
									m_ppHelicopterAABBMeshes[nIndex]->Release();
									m_ppHelicopterAABBMeshes[nIndex] = NULL;
								}
							}
						}

						// 제거된 헬리콥터를 배열에서 제거
						for (int k = 0; k < nIndicesToRemove; k++)
						{
							int nIndexToRemove = pIndicesToRemove[k];

							// 배열에서 해당 인덱스 찾아서 제거
							for (int i = 0; i < m_nCollidedHelicopters; i++)
							{
								if (m_pCollidedHelicopters[i].nIndex == nIndexToRemove)
								{
									// 배열에서 제거 (뒤의 요소들을 앞으로 이동)
									for (int j = i; j < m_nCollidedHelicopters - 1; j++)
									{
										m_pCollidedHelicopters[j] = m_pCollidedHelicopters[j + 1];
									}
									m_nCollidedHelicopters--;
									break;
								}
							}
						}
					}

					delete[] pIndicesToRemove;
				}
			}
			// ==========================================
		}
	}
	// ==========================================
}

void CScene::RenderShadowMap(ID3D12GraphicsCommandList* pd3dCommandList, CShadowMapShader* pShadowMapShader)
{
	// Shadow Map Pipeline State를 명시적으로 설정
	if (pShadowMapShader)
	{
		pShadowMapShader->Render(pd3dCommandList, NULL);
	}

	static int nCallCount = 0;
	nCallCount++;

	// 첫 호출 시 정보 출력
	if (nCallCount == 1)
	{
		char szMsg[256];
		sprintf_s(szMsg, "=== Scene::RenderShadowMap() Called ===\n");
		OutputDebugStringA(szMsg);
	}

	// 3D Objects 렌더링 (헬리콥터 등) - 중복 제거
	if (m_ppShaders && m_ppShaders[0])
	{
		CObjectsShader* pObjectsShader = dynamic_cast<CObjectsShader*>(m_ppShaders[0]);
		if (pObjectsShader)
		{
			int nObjects = pObjectsShader->GetNumberOfObjects();

			// 디버깅
			// 첫 호출 시 정보 출력
			if (nCallCount == 1)
			{
				char szMsg[256];
				sprintf_s(szMsg, "Objects to render: %d\n", nObjects);
				OutputDebugStringA(szMsg);
			}

			int nRendered = 0;
			for (int i = 0; i < nObjects; i++)
			{
				CGameObject* pObject = pObjectsShader->GetObject(i);
				if (pObject)
				{
					// 오브젝트의 월드 행렬 업데이트
					pObject->UpdateShaderVariable(pd3dCommandList, &pObject->m_xmf4x4World);

					// 오브젝트의 메시 직접 렌더링
					if (pObject->m_ppMeshes)
					{
						for (int j = 0; j < pObject->m_nMeshes; j++)
						{
							if (pObject->m_ppMeshes[j])
							{
								pObject->m_ppMeshes[j]->Render(pd3dCommandList, 0);
								nRendered++;
							}
						}
					}

					// 자식 오브젝트도 재귀적으로 렌더링
					if (pObject->m_pChild)
					{
						RenderGameObjectShadowMap(pd3dCommandList, pObject->m_pChild, pShadowMapShader, nRendered);
					}
				}
			}

			///디버깅
			if (nCallCount == 1)
			{
				char szMsg[256];
				sprintf_s(szMsg, "Top-level objects: %d, Total meshes rendered: %d\n", nObjects, nRendered);
				OutputDebugStringA(szMsg);
			}
		}
	}

	// Player 렌더링
	if (m_pPlayer)
	{
		// Player의 월드 행렬 업데이트
		m_pPlayer->UpdateShaderVariable(pd3dCommandList, &m_pPlayer->m_xmf4x4World);

		// Player의 메시 직접 렌더링
		if (m_pPlayer->m_ppMeshes)
		{
			for (int j = 0; j < m_pPlayer->m_nMeshes; j++)
			{
				if (m_pPlayer->m_ppMeshes[j])
				{
					m_pPlayer->m_ppMeshes[j]->Render(pd3dCommandList, 0);
				}
			}
		}

		// Player의 자식도 렌더링
		if (m_pPlayer->m_pChild)
		{
			int nDummy = 0;
			RenderGameObjectShadowMap(pd3dCommandList, m_pPlayer->m_pChild,pShadowMapShader, nDummy);
		}
	}

	// Terrain 렌더링 (Shadow Map에 추가)
	if (m_pTerrain)
	{
		// Terrain의 월드 행렬 업데이트
		XMMATRIX mtxTerrainWorld = XMMatrixIdentity();
		XMFLOAT4X4 xmf4x4TerrainWorld;
		XMStoreFloat4x4(&xmf4x4TerrainWorld, XMMatrixTranspose(mtxTerrainWorld));
		m_pTerrain->UpdateShaderVariable(pd3dCommandList, &xmf4x4TerrainWorld);

		// Terrain의 메시 직접 렌더링
		if (m_pTerrain->m_ppMeshes)
		{
			for (int j = 0; j < m_pTerrain->m_nMeshes; j++)
			{
				if (m_pTerrain->m_ppMeshes[j])
				{
					m_pTerrain->m_ppMeshes[j]->Render(pd3dCommandList, 0);
				}
			}
		}
	}
}

// 헬퍼 함수 수정 (1693줄부터)
void CScene::RenderGameObjectShadowMap(ID3D12GraphicsCommandList* pd3dCommandList, CGameObject* pObject, CShadowMapShader* pShadowMapShader, int& nRendered)
{
	if (!pObject) return;

	// Pipeline State가 바뀌었을 수 있으므로 다시 설정 (안전을 위해)
	if (pShadowMapShader)
	{
		pShadowMapShader->Render(pd3dCommandList, NULL);
	}

	// 월드 행렬 업데이트
	pObject->UpdateShaderVariable(pd3dCommandList, &pObject->m_xmf4x4World);

	// 메시 렌더링
	if (pObject->m_ppMeshes)
	{
		for (int j = 0; j < pObject->m_nMeshes; j++)
		{
			if (pObject->m_ppMeshes[j])
			{
				pObject->m_ppMeshes[j]->Render(pd3dCommandList, 0);
				nRendered++;
			}
		}
	}

	// 형제와 자식도 재귀적으로 렌더링
	if (pObject->m_pSibling)
		RenderGameObjectShadowMap(pd3dCommandList, pObject->m_pSibling, pShadowMapShader, nRendered);
	if (pObject->m_pChild)
		RenderGameObjectShadowMap(pd3dCommandList, pObject->m_pChild, pShadowMapShader, nRendered);
}

void CScene::Render(ID3D12GraphicsCommandList* pd3dCommandList, CCamera* pCamera)
{
	if (m_pGameFramework->GetGameState() == GameState::MainMenu)
	{
		// View Port and Scissor Rect Setting
		if (m_pGameFramework->GetCamera()) m_pGameFramework->GetCamera()->SetViewportsAndScissorRects(pd3dCommandList);

		if (m_pMainMenuObject && m_ppShaders[1])
		{
			// UI Root Signature
			CUIShader* pUIShader = (CUIShader*)m_ppShaders[1];
			pd3dCommandList->SetGraphicsRootSignature(pUIShader->GetGraphicsRootSignature());
			// UI Descriptor Heaps
			ID3D12DescriptorHeap* ppHeaps[] = { m_pDescriptorHeap->m_pd3dCbvSrvDescriptorHeap };
			pd3dCommandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);

			m_pMainMenuObject->Render(pd3dCommandList, NULL);
		}
	}
	else
	{
		// Main 3D Scene Rendering
		pd3dCommandList->SetGraphicsRootSignature(m_pd3dGraphicsRootSignature);
		// 3D Descriptor Heaps setting
		ID3D12DescriptorHeap* ppHeaps[] = { m_pDescriptorHeap->m_pd3dCbvSrvDescriptorHeap };
		pd3dCommandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);

		pCamera->SetViewportsAndScissorRects(pd3dCommandList);
		pCamera->UpdateShaderVariables(pd3dCommandList);

		UpdateShaderVariables(pd3dCommandList, pCamera);
		
		// Lights Constant Buffer binding
		D3D12_GPU_VIRTUAL_ADDRESS d3dcbLightsGpuVirtualAddress = m_pd3dcbLights->GetGPUVirtualAddress();
		pd3dCommandList->SetGraphicsRootConstantBufferView(2, d3dcbLightsGpuVirtualAddress); //Lights

		// Tessellation 상수 버퍼 바인딩
		if (m_pd3dcbTessellation)
		{
			D3D12_GPU_VIRTUAL_ADDRESS d3dcbTessellationGpuVirtualAddress =
				m_pd3dcbTessellation->GetGPUVirtualAddress();
			pd3dCommandList->SetGraphicsRootConstantBufferView(15, d3dcbTessellationGpuVirtualAddress);
		}

		// Shadow Map 상수 버퍼 바인딩 (Root Signature 설정 후 다시 바인딩)
		CGameFramework* pGameFramework = m_pGameFramework;
		if (pGameFramework && pGameFramework->GetShadowMapConstantBuffer())
		{
			D3D12_GPU_VIRTUAL_ADDRESS d3dcbShadowMapGpuVirtualAddress =
				pGameFramework->GetShadowMapConstantBuffer()->GetGPUVirtualAddress();
			pd3dCommandList->SetGraphicsRootConstantBufferView(16, d3dcbShadowMapGpuVirtualAddress);
		}

		// Shadow Map SRV 바인딩 (Root Signature 설정 후 다시 바인딩)
		if (pGameFramework)
		{
			D3D12_GPU_DESCRIPTOR_HANDLE d3dShadowMapSrvGPUDescriptorHandle =
				pGameFramework->GetShadowMapSrvGPUDescriptorHandle();
			pd3dCommandList->SetGraphicsRootDescriptorTable(17, d3dShadowMapSrvGPUDescriptorHandle);
		}

		// 배경 렌더링
		if (m_pSkyBox) m_pSkyBox->Render(pd3dCommandList, pCamera);
		if (m_pTerrain) m_pTerrain->Render(pd3dCommandList, pCamera);

		// 3D objects rendering
		if (m_ppShaders[0]) {
			m_ppShaders[0]->Render(pd3dCommandList, pCamera);
		}

		// 플레이어를 렌더링
		if (m_pPlayer) m_pPlayer->Render(pd3dCommandList, pCamera);


		// 호수 렌더링 (지형 다음, 반투명 객체 전에)
		if (m_pWater)
		{
			// 시간을 상수 버퍼에 전달
			// cbGameObjectInfo: matrix(16) + MATERIAL(4) + uint(1) = 21개 float
			// packoffset(c9.x)는 9번째 float = 36번째 32비트 값 (0-based: 36)
			float fTime = m_fTime;
			pd3dCommandList->SetGraphicsRoot32BitConstants(1, 1, &fTime, 36);

			// 텍스처 바인딩
			if (m_pWaterTexture)
			{
				m_pWaterTexture->UpdateShaderVariables(pd3dCommandList);
			}

			m_pWater->Render(pd3dCommandList, pCamera);
		}


		// 변경:
		// 빌보드를 렌더링 (반투명 객체 마지막 렌더링)
		// Draw call for billboard objects 한 번만 호출(성능 개선)
		if (m_ppBillboardObjects[0])
		{
			m_ppBillboardObjects[0]->Render(pd3dCommandList, pCamera);
		}

		// ========== 스파클 시스템 렌더링 ==========
		if (m_pSparkleSystems)
		{
			for (int i = 0; i < m_nSparkleSystemsCapacity; i++)
			{
				if (m_pSparkleSystems[i].bActive && m_pSparkleSystems[i].pObject)
				{
					// 버퍼 업데이트
					UpdateSparkleSystemBuffer(pd3dCommandList, i);

					// 상수 버퍼 바인딩
					if (m_pSparkleSystems[i].pd3dcbSparkle)
					{
						D3D12_GPU_VIRTUAL_ADDRESS d3dcbSparkleGpuVirtualAddress =
							m_pSparkleSystems[i].pd3dcbSparkle->GetGPUVirtualAddress();
						pd3dCommandList->SetGraphicsRootConstantBufferView(14, d3dcbSparkleGpuVirtualAddress);
					}

					// 렌더링
					m_pSparkleSystems[i].pObject->Render(pd3dCommandList, pCamera);
				}
			}
		}
		// ==========================================

		// AABB 박스 렌더링 (디버그용)
	//	RenderAABBBoxes(pd3dCommandList, pCamera);
	}

}

void CScene::RenderAABBBoxes(ID3D12GraphicsCommandList* pd3dCommandList, CCamera* pCamera)
{
	if (!m_pDebugShader || !m_pPlayer) return;

	// 디버그 셰이더 설정
	m_pDebugShader->Render(pd3dCommandList, pCamera);

	// 카메라 상수 버퍼 업데이트
	if (pCamera) pCamera->UpdateShaderVariables(pd3dCommandList);

	// 플레이어 AABB 렌더링
	if (m_pPlayer && m_pPlayerAABBMesh)
	{
		XMFLOAT3 playerMin, playerMax;
		m_pPlayer->GetWorldAABB(playerMin, playerMax);

		// ========== 여기에 스케일 다운 코드 추가 ==========
		// 
		// AABB 크기를 80%로 축소 (더 작게 보이게)
		XMFLOAT3 center = XMFLOAT3(
			(playerMin.x + playerMax.x) * 0.5f,
			(playerMin.y + playerMax.y) * 0.5f,
			(playerMin.z + playerMax.z) * 0.5f
		);
		XMFLOAT3 size = XMFLOAT3(
			(playerMax.x - playerMin.x) * 0.5f,
			(playerMax.y - playerMin.y) * 0.5f,
			(playerMax.z - playerMin.z) * 0.5f
		);

		playerMin = XMFLOAT3(center.x - size.x * 0.5f, center.y - size.y * 0.5f, center.z - size.z * 0.5f);
		playerMax = XMFLOAT3(center.x + size.x * 0.5f, center.y + size.y * 0.5f, center.z + size.z * 0.5f);

		// ================================================
		// AABB 업데이트
		m_pPlayerAABBMesh->UpdateAABB(pd3dCommandList, playerMin, playerMax);

		// 플레이어 월드 행렬 설정 (CGameObject의 방식 사용)
		XMMATRIX mtxIdentity = XMMatrixIdentity();
		XMFLOAT4X4 xmf4x4Identity;
		XMStoreFloat4x4(&xmf4x4Identity, mtxIdentity);

		// CGameObject::UpdateShaderVariable 방식으로 직접 호출
		XMFLOAT4X4 xmf4x4World;
		XMStoreFloat4x4(&xmf4x4World, XMMatrixTranspose(XMLoadFloat4x4(&xmf4x4Identity)));
		pd3dCommandList->SetGraphicsRoot32BitConstants(1, 16, &xmf4x4World, 0);

		// 플레이어 AABB 렌더링
		m_pPlayerAABBMesh->Render(pd3dCommandList, 0);
	}

	// 헬리콥터들 AABB 렌더링
	if (m_ppShaders && m_ppShaders[0] && m_ppHelicopterAABBMeshes)
	{
		CObjectsShader* pObjectsShader = dynamic_cast<CObjectsShader*>(m_ppShaders[0]);
		if (pObjectsShader)
		{
			int nObjects = pObjectsShader->GetNumberOfObjects();

			// 각 헬리콥터의 AABB 렌더링
			for (int i = 0; i < nObjects && i < m_nHelicopterAABBMeshes; i++)
			{
				CGameObject* pHelicopter = pObjectsShader->GetObject(i);
				if (pHelicopter && m_ppHelicopterAABBMeshes[i])
				{
					pHelicopter->UpdateTransform(NULL);

					//// ========== 디버깅: 헬리콥터 실제 위치 확인 ==========
					//XMFLOAT3 heliPosition = pHelicopter->GetPosition();
					//char debugStr[256];
					//sprintf_s(debugStr, "Helicopter[%d] Position: (%.2f, %.2f, %.2f)\n",
					//	i, heliPosition.x, heliPosition.y, heliPosition.z);
					//OutputDebugStringA(debugStr);
					//// ==========================================

					XMFLOAT3 heliMin, heliMax;
					pHelicopter->GetWorldAABB(heliMin, heliMax);

					//// ========== 디버깅: 헬리콥터 AABB 값 출력 ==========
					//sprintf_s(debugStr, "Helicopter[%d] AABB - Min: (%.2f, %.2f, %.2f), Max: (%.2f, %.2f, %.2f)\n",
					//	i, heliMin.x, heliMin.y, heliMin.z, heliMax.x, heliMax.y, heliMax.z);
					//OutputDebugStringA(debugStr);

					// AABB 중심점 계산
					XMFLOAT3 aabbCenter = XMFLOAT3(
						(heliMin.x + heliMax.x) * 0.5f,
						(heliMin.y + heliMax.y) * 0.5f,
						(heliMin.z + heliMax.z) * 0.5f
					);
					//sprintf_s(debugStr, "  -> AABB Center: (%.2f, %.2f, %.2f), Position vs Center Diff: (%.2f, %.2f, %.2f)\n",
					//	aabbCenter.x, aabbCenter.y, aabbCenter.z,
					//	heliPosition.x - aabbCenter.x, heliPosition.y - aabbCenter.y, heliPosition.z - aabbCenter.z);
					//OutputDebugStringA(debugStr);
					// ==========================================

					// AABB 업데이트
					m_ppHelicopterAABBMeshes[i]->UpdateAABB(pd3dCommandList, heliMin, heliMax);

					// 헬리콥터 월드 행렬 설정 (CGameObject의 방식 사용)
					XMMATRIX mtxIdentity = XMMatrixIdentity();
					XMFLOAT4X4 xmf4x4Identity;
					XMStoreFloat4x4(&xmf4x4Identity, mtxIdentity);

					// CGameObject::UpdateShaderVariable 방식으로 직접 호출
					XMFLOAT4X4 xmf4x4World;
					XMStoreFloat4x4(&xmf4x4World, XMMatrixTranspose(XMLoadFloat4x4(&xmf4x4Identity)));
					pd3dCommandList->SetGraphicsRoot32BitConstants(1, 16, &xmf4x4World, 0);

					// 헬리콥터 AABB 렌더링
					m_ppHelicopterAABBMeshes[i]->Render(pd3dCommandList, 0);
				}
			}
		}
	}
}