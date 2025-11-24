#include "stdafx.h"
#include "AABBWireframeMesh.h"

CAABBWireframeMesh::CAABBWireframeMesh(ID3D12Device* pd3dDevice, ID3D12GraphicsCommandList* pd3dCommandList,
    const XMFLOAT3& min, const XMFLOAT3& max)
    : CMesh(pd3dDevice, pd3dCommandList)
{
    m_xmf3Min = min;
    m_xmf3Max = max;

    // AABB 박스의 8개 모서리 점 계산
    m_nVertices = 8;
    m_nType = VERTEXT_POSITION;
    m_d3dPrimitiveTopology = D3D_PRIMITIVE_TOPOLOGY_LINELIST;

    m_pxmf3Positions = new XMFLOAT3[m_nVertices];

    // 8개 모서리 점 정의
    // 0: min.x, min.y, min.z (왼쪽 아래 앞)
    // 1: max.x, min.y, min.z (오른쪽 아래 앞)
    // 2: min.x, max.y, min.z (왼쪽 위 앞)
    // 3: max.x, max.y, min.z (오른쪽 위 앞)
    // 4: min.x, min.y, max.z (왼쪽 아래 뒤)
    // 5: max.x, min.y, max.z (오른쪽 아래 뒤)
    // 6: min.x, max.y, max.z (왼쪽 위 뒤)
    // 7: max.x, max.y, max.z (오른쪽 위 뒤)

    m_pxmf3Positions[0] = XMFLOAT3(min.x, min.y, min.z);
    m_pxmf3Positions[1] = XMFLOAT3(max.x, min.y, min.z);
    m_pxmf3Positions[2] = XMFLOAT3(min.x, max.y, min.z);
    m_pxmf3Positions[3] = XMFLOAT3(max.x, max.y, min.z);
    m_pxmf3Positions[4] = XMFLOAT3(min.x, min.y, max.z);
    m_pxmf3Positions[5] = XMFLOAT3(max.x, min.y, max.z);
    m_pxmf3Positions[6] = XMFLOAT3(min.x, max.y, max.z);
    m_pxmf3Positions[7] = XMFLOAT3(max.x, max.y, max.z);

    // AABB 중심과 크기 계산 (CMesh의 멤버 변수 업데이트)
    m_xmf3AABBCenter = XMFLOAT3(
        (min.x + max.x) * 0.5f,
        (min.y + max.y) * 0.5f,
        (min.z + max.z) * 0.5f
    );
    m_xmf3AABBExtents = XMFLOAT3(
        (max.x - min.x) * 0.5f,
        (max.y - min.y) * 0.5f,
        (max.z - min.z) * 0.5f
    );

    // 정점 버퍼 생성
    m_pd3dPositionBuffer = ::CreateBufferResource(pd3dDevice, pd3dCommandList, m_pxmf3Positions,
        sizeof(XMFLOAT3) * m_nVertices, D3D12_HEAP_TYPE_DEFAULT,
        D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER, &m_pd3dPositionUploadBuffer);

    m_d3dPositionBufferView.BufferLocation = m_pd3dPositionBuffer->GetGPUVirtualAddress();
    m_d3dPositionBufferView.SizeInBytes = sizeof(XMFLOAT3) * m_nVertices;
    m_d3dPositionBufferView.StrideInBytes = sizeof(XMFLOAT3);

    // 인덱스 버퍼 생성 (12개 라인 = 24개 인덱스)
    m_nIndices = 24; // 12개 라인 * 2개 인덱스
    m_pnIndices = new UINT[m_nIndices];

    // 박스의 12개 엣지 정의
    // 바닥 4개 라인
    m_pnIndices[0] = 0; m_pnIndices[1] = 1;  // 앞면 아래
    m_pnIndices[2] = 1; m_pnIndices[3] = 3;  // 앞면 오른쪽
    m_pnIndices[4] = 3; m_pnIndices[5] = 2;  // 앞면 위
    m_pnIndices[6] = 2; m_pnIndices[7] = 0;  // 앞면 왼쪽

    // 천장 4개 라인
    m_pnIndices[8] = 4; m_pnIndices[9] = 5;   // 뒤면 아래
    m_pnIndices[10] = 5; m_pnIndices[11] = 7; // 뒤면 오른쪽
    m_pnIndices[12] = 7; m_pnIndices[13] = 6; // 뒤면 위
    m_pnIndices[14] = 6; m_pnIndices[15] = 4; // 뒤면 왼쪽

    // 세로 4개 라인
    m_pnIndices[16] = 0; m_pnIndices[17] = 4; // 왼쪽 아래
    m_pnIndices[18] = 1; m_pnIndices[19] = 5; // 오른쪽 아래
    m_pnIndices[20] = 2; m_pnIndices[21] = 6; // 왼쪽 위
    m_pnIndices[22] = 3; m_pnIndices[23] = 7; // 오른쪽 위

    // 인덱스 버퍼 생성
    m_pd3dIndexBuffer = ::CreateBufferResource(pd3dDevice, pd3dCommandList, m_pnIndices,
        sizeof(UINT) * m_nIndices, D3D12_HEAP_TYPE_DEFAULT,
        D3D12_RESOURCE_STATE_INDEX_BUFFER, &m_pd3dIndexUploadBuffer);

    m_d3dIndexBufferView.BufferLocation = m_pd3dIndexBuffer->GetGPUVirtualAddress();
    m_d3dIndexBufferView.SizeInBytes = sizeof(UINT) * m_nIndices;
    m_d3dIndexBufferView.Format = DXGI_FORMAT_R32_UINT;
}

CAABBWireframeMesh::~CAABBWireframeMesh()
{
    if (m_pd3dIndexBuffer) m_pd3dIndexBuffer->Release();
    if (m_pnIndices) delete[] m_pnIndices;
}

void CAABBWireframeMesh::UpdateAABB(ID3D12GraphicsCommandList* pd3dCommandList,
    const XMFLOAT3& min, const XMFLOAT3& max)
{
    m_xmf3Min = min;
    m_xmf3Max = max;

    // AABB 중심과 크기 업데이트
    m_xmf3AABBCenter = XMFLOAT3(
        (min.x + max.x) * 0.5f,
        (min.y + max.y) * 0.5f,
        (min.z + max.z) * 0.5f
    );
    m_xmf3AABBExtents = XMFLOAT3(
        (max.x - min.x) * 0.5f,
        (max.y - min.y) * 0.5f,
        (max.z - min.z) * 0.5f
    );

    // 버텍스 업데이트 (버텍스 배열 업데이트)
    if (m_pd3dPositionUploadBuffer && m_nVertices == 8)
    {
        // 버텍스 배열에 8개 모서리 점 생성
        XMFLOAT3 positions[8];
        positions[0] = XMFLOAT3(min.x, min.y, min.z);
        positions[1] = XMFLOAT3(max.x, min.y, min.z);
        positions[2] = XMFLOAT3(min.x, max.y, min.z);
        positions[3] = XMFLOAT3(max.x, max.y, min.z);
        positions[4] = XMFLOAT3(min.x, min.y, max.z);
        positions[5] = XMFLOAT3(max.x, min.y, max.z);
        positions[6] = XMFLOAT3(min.x, max.y, max.z);
        positions[7] = XMFLOAT3(max.x, max.y, max.z);

        D3D12_RANGE d3dReadRange = { 0, 0 };
        UINT8* pBufferDataBegin = NULL;
        HRESULT hr = m_pd3dPositionUploadBuffer->Map(0, &d3dReadRange, (void**)&pBufferDataBegin);

        if (SUCCEEDED(hr) && pBufferDataBegin)
        {
            memcpy(pBufferDataBegin, positions, sizeof(XMFLOAT3) * 8);
            m_pd3dPositionUploadBuffer->Unmap(0, NULL);

            // 리소스 상태를 COPY_DEST로 전환 (CopyResource 전에 필요)
            ::SynchronizeResourceTransition(pd3dCommandList, m_pd3dPositionBuffer,
                D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER,
                D3D12_RESOURCE_STATE_COPY_DEST);

            pd3dCommandList->CopyResource(m_pd3dPositionBuffer, m_pd3dPositionUploadBuffer);

            // 리소스 상태를 VERTEX_AND_CONSTANT_BUFFER로 다시 전환
            ::SynchronizeResourceTransition(pd3dCommandList, m_pd3dPositionBuffer,
                D3D12_RESOURCE_STATE_COPY_DEST,
                D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
        }
    }
}

void CAABBWireframeMesh::ReleaseUploadBuffers()
{
    CMesh::ReleaseUploadBuffers();

    if (m_pd3dIndexUploadBuffer)
    {
        m_pd3dIndexUploadBuffer->Release();
        m_pd3dIndexUploadBuffer = NULL;
    }
}

void CAABBWireframeMesh::Render(ID3D12GraphicsCommandList* pd3dCommandList, int nSubSet)
{
    pd3dCommandList->IASetPrimitiveTopology(m_d3dPrimitiveTopology);
    pd3dCommandList->IASetVertexBuffers(m_nSlot, 1, &m_d3dPositionBufferView);
    pd3dCommandList->IASetIndexBuffer(&m_d3dIndexBufferView);
    pd3dCommandList->DrawIndexedInstanced(m_nIndices, 1, 0, 0, 0);
}
