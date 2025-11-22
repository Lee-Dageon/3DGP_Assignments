#include "stdafx.h"
#include "BillboardObject.h"
#include "Mesh.h"

CBillboardObject::CBillboardObject(ID3D12Device* pd3dDevice, ID3D12GraphicsCommandList* pd3dCommandList, ID3D12RootSignature* pd3dGraphicsRootSignature, XMFLOAT3 xmf3Position, CShader* pShader, CTexture* pTexture)
    : CGameObject(1, 1) // 메시 1, 오브젝트 1
{
    // Create a CPointMesh for the billboard
    XMFLOAT3* pxmf3Positions = new XMFLOAT3[1];
    pxmf3Positions[0] = xmf3Position;
    CMesh* pMesh = new CPointMesh(pd3dDevice, pd3dCommandList, 1, pxmf3Positions);
    SetMesh(0, pMesh);
    delete[] pxmf3Positions; // The mesh copies the data, so we can delete the array

    // Create a material for the billboard
    CMaterial* pMaterial = new CMaterial();
    pMaterial->SetShader(pShader);
    pMaterial->SetTexture(pTexture);
    SetMaterial(0, pMaterial);

    // Set the initial position of the billboard
    SetPosition(xmf3Position);

    // Update the world transform
    UpdateTransform(NULL);
}

CBillboardObject::~CBillboardObject()
{
}

void CBillboardObject::Render(ID3D12GraphicsCommandList* pd3dCommandList, CCamera* pCamera)
{
    //디버깅
    //XMFLOAT3 pos = GetPosition();
    //WCHAR debugMessage[256];
    //swprintf_s(debugMessage, 
    //    L"Billboard X: %.2f, Y: %.2f, Z: %.2f\n", pos.x, pos.y, pos.z);
    //OutputDebugString(debugMessage);

    CGameObject::Render(pd3dCommandList, pCamera);
}
