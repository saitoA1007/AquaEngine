#include "pch.h"
#include "Renderer/Draw/SpriteRenderer.h"
#include <cassert>

using namespace GameEngine;

ID3D12GraphicsCommandList* SpriteRenderer::sCommandList = nullptr;
SrvManager* SpriteRenderer::sSrvManager = nullptr;

void SpriteRenderer::StaticInitialize(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager) {
	sCommandList = commandList;
	sSrvManager = srvManager;
}

void SpriteRenderer::Draw(const Sprite* sprite) {
	// Spriteの描画。
	sCommandList->IASetVertexBuffers(0, 1, &sprite->GetVertexBufferView());
	sCommandList->IASetIndexBuffer(&sprite->GetIndexBufferView());// IBVを設定
	sCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	sCommandList->SetGraphicsRootConstantBufferView(0, sprite->GetResource()->GetGPUVirtualAddress());
	sCommandList->SetGraphicsRootDescriptorTable(1, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());
	// 描画
	sCommandList->DrawIndexedInstanced(6, 1, 0, 0, 0);
}

void SpriteRenderer::Draw(const Text* text) {
	if (text->GetGlyphCount() == 0) { return; }

	// 頂点はVSでSV_VertexIDから生成するので頂点バッファは使わない
	sCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	sCommandList->SetGraphicsRootConstantBufferView(0, text->GetResource()->GetGPUVirtualAddress());
	sCommandList->SetGraphicsRootDescriptorTable(1, text->GetGlyphSrvHandle());
	sCommandList->SetGraphicsRootDescriptorTable(2, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());
	// 描画
	sCommandList->DrawInstanced(6, text->GetGlyphCount(), 0, 0);
}