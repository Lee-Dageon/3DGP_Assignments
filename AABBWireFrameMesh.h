#pragma once
#include "Mesh.h"

// AABB 박스를 Wireframe으로 렌더링하는 메시
class CAABBWireframeMesh : public CMesh
{
public:
    CAABBWireframeMesh(ID3D12Device* pd3dDevice, ID3D12GraphicsCommandList* pd3dCommandList,
        const XMFLOAT3& min, const XMFLOAT3& max);
    virtual ~CAABBWireframeMesh();

    // UpdateAABB 함수 선언 수정
    void UpdateAABB(ID3D12GraphicsCommandList* pd3dCommandList,
        const XMFLOAT3& min, const XMFLOAT3& max);

    virtual void ReleaseUploadBuffers();
    virtual void Render(ID3D12GraphicsCommandList* pd3dCommandList, int nSubSet);

private:
    XMFLOAT3 m_xmf3Min;
    XMFLOAT3 m_xmf3Max;
    UINT* m_pnIndices = NULL;
    ID3D12Resource* m_pd3dIndexBuffer = NULL;
    ID3D12Resource* m_pd3dIndexUploadBuffer = NULL;
    D3D12_INDEX_BUFFER_VIEW m_d3dIndexBufferView;
    UINT m_nIndices = 0;
};

