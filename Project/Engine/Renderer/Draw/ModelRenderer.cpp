#include "pch.h"
#include "Renderer/Draw/ModelRenderer.h"
#include <cassert>
#include "Graphics/Buffers/FrameUploader.h"

using namespace GameEngine;

ID3D12GraphicsCommandList* ModelRenderer::sCommandList = nullptr;
D3D12_GPU_VIRTUAL_ADDRESS ModelRenderer::sCameraAddress = 0;
SrvManager* ModelRenderer::sSrvManager = nullptr;
FrameUploader* ModelRenderer::sFrameUploader = nullptr;

void ModelRenderer::StaticInitialize(ID3D12GraphicsCommandList* commandList, SrvManager* srvManager, FrameUploader* frameUploader) {
	sCommandList = commandList;
	sSrvManager = srvManager;
	sFrameUploader = frameUploader;
}

void ModelRenderer::SetCamera(D3D12_GPU_VIRTUAL_ADDRESS cameraAddress) {
	sCameraAddress = cameraAddress;
}

void ModelRenderer::Draw(const Model* model, WorldTransform& worldTransform, const GpuResource* material, const Matrix4x4* localMatrix) {
	// カメラ座標に変換
	if (localMatrix != nullptr) {
		worldTransform.SetWVPMatrix(*localMatrix);
	} else if (model->IsLoad()) {
		worldTransform.SetWVPMatrix(model->GetLocalMatrix());
	}

	// メッシュを取得
	const std::vector<std::unique_ptr<Mesh>>& meshes = model->GetMeshes();

	for (uint32_t i = 0; i < meshes.size(); ++i) {
		BindMesh(*meshes[i]);

		BindMaterial(0, model, meshes[i]->GetMaterialName(), material);
		sCommandList->SetGraphicsRootConstantBufferView(1, sFrameUploader->UploadConstant(worldTransform.GetGpuData()));
		sCommandList->SetGraphicsRootDescriptorTable(2, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());
		sCommandList->SetGraphicsRootConstantBufferView(3, sCameraAddress);

		DrawMesh(*meshes[i], 1);
	}
}

void ModelRenderer::DrawInstancing(const Model* model, const uint32_t& numInstance, WorldTransforms& worldTransforms, const GpuResource* material) {

	// 描画するのが0以下の場合は早期リターン
	if (numInstance <= 0) { return; }

	// カメラ座標に変換
	if (model->IsLoad()) {
		worldTransforms.SetWVPMatrix(numInstance, model->GetLocalMatrix());
	} else {
		worldTransforms.SetWVPMatrix(numInstance);
	}

	// メッシュを取得
	const std::vector<std::unique_ptr<Mesh>>& meshes = model->GetMeshes();

	for (uint32_t i = 0; i < meshes.size(); ++i) {
		BindMesh(*meshes[i]);

		BindMaterial(0, model, meshes[i]->GetMaterialName(), material);

		sCommandList->SetGraphicsRootDescriptorTable(1, worldTransforms.GetInstancingSrvGPU());
		sCommandList->SetGraphicsRootDescriptorTable(2, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());
		sCommandList->SetGraphicsRootConstantBufferView(3, sCameraAddress);

		DrawMesh(*meshes[i], numInstance);
	}
}

void ModelRenderer::DrawWboitInstancing(const Model* model, const uint32_t& numInstance, WorldTransforms& worldTransforms, const GpuResource* wboit, const GpuResource* material) {
	// 描画するのが0以下の場合は早期リターン
	if (numInstance <= 0) { return; }

	// カメラ座標に変換
	if (model->IsLoad()) {
		worldTransforms.SetWVPMatrix(numInstance, model->GetLocalMatrix());
	} else {
		worldTransforms.SetWVPMatrix(numInstance);
	}

	// メッシュを取得
	const std::vector<std::unique_ptr<Mesh>>& meshes = model->GetMeshes();

	for (uint32_t i = 0; i < meshes.size(); ++i) {
		BindMesh(*meshes[i]);

		sCommandList->SetGraphicsRootConstantBufferView(0, sCameraAddress);
		sCommandList->SetGraphicsRootDescriptorTable(1, worldTransforms.GetInstancingSrvGPU());
		sCommandList->SetGraphicsRootDescriptorTable(2, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());
		sCommandList->SetGraphicsRootConstantBufferView(3, wboit->GetGpuVirtualAddress());

		BindMaterial(4, model, meshes[i]->GetMaterialName(), material);
		
		DrawMesh(*meshes[i], numInstance);
	}
}

void ModelRenderer::DrawParticleCS(const Model* model, const uint32_t& numInstance, const SrvResource* particle, const GpuResource* camera) {
	// 描画するのが0以下の場合は早期リターン
	if (numInstance <= 0) { return; }

	// メッシュを取得
	const std::vector<std::unique_ptr<Mesh>>& meshes = model->GetMeshes();

	for (uint32_t i = 0; i < meshes.size(); ++i) {
		BindMesh(*meshes[i]);

		sCommandList->SetGraphicsRootDescriptorTable(0, particle->GetSrvGpuHandle());
		sCommandList->SetGraphicsRootConstantBufferView(1, camera->GetGpuVirtualAddress());
		sCommandList->SetGraphicsRootDescriptorTable(2, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());

		// マテリアルを設定
		//const Material* drawMaterial = model->GetMaterial(meshes[i]->GetMaterialName());
		//sCommandList->SetGraphicsRootConstantBufferView(4, drawMaterial->GetGpuVirtualAddress());

		DrawMesh(*meshes[i], numInstance);
	}
}

void ModelRenderer::DrawFracture(const Model* model, FractureInstance& fractureInstance, ID3D12CommandSignature* sig, GpuResource* lightGroupResource, const GpuResource* material) {

	for (auto& [groupName, chunks] : model->GetFractureChunks()) {
		PackedGeometryBuffer* buffer = model->GetFractureBuffers().at(groupName).get();

		// 破片の頂点とインスタンス番号
		D3D12_VERTEX_BUFFER_VIEW vbViews[2] = { buffer->GetVertexBufferView(), fractureInstance.GetInstanceIndexBufferView() };
		auto ibView = buffer->GetIndexBufferView();
		sCommandList->IASetVertexBuffers(0, 2, vbViews);
		sCommandList->IASetIndexBuffer(&ibView);
		sCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		BindMaterial(0, model, chunks.begin()->materialName, material);

		sCommandList->SetGraphicsRootDescriptorTable(1, fractureInstance.GetInstancingSrvGPU());
		sCommandList->SetGraphicsRootDescriptorTable(2, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());
		sCommandList->SetGraphicsRootConstantBufferView(3, sCameraAddress);
		sCommandList->SetGraphicsRootConstantBufferView(4, lightGroupResource->GetGpuVirtualAddress());

		// 破片ごとに異なる範囲を、引数バッファを使って1回の命令でまとめて描画
		sCommandList->ExecuteIndirect(
			sig, // コマンドシグネチャ
			fractureInstance.GetNumInstance(),
			fractureInstance.GetArgumentBuffer().GetResource(),
			0, nullptr, 0
		);
	}
}

void ModelRenderer::DrawRuntimeCutFragments(FractureInstance& fractureInstance, ID3D12CommandSignature* sig, GpuResource* lightGroupResource, const GpuResource* material) {

	assert(fractureInstance.HasRuntimeGeometry() && "ランタイムカットで構築されたFractureInstanceではありません");

	// 破片の頂点とインスタンス番号
	D3D12_VERTEX_BUFFER_VIEW vbViews[2] = { fractureInstance.GetRuntimeVertexBufferView(), fractureInstance.GetInstanceIndexBufferView() };
	sCommandList->IASetVertexBuffers(0, 2, vbViews);
	sCommandList->IASetIndexBuffer(&fractureInstance.GetRuntimeIndexBufferView());
	sCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	sCommandList->SetGraphicsRootConstantBufferView(0, material->GetGpuVirtualAddress());
	sCommandList->SetGraphicsRootDescriptorTable(1, fractureInstance.GetInstancingSrvGPU());
	sCommandList->SetGraphicsRootDescriptorTable(2, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());
	sCommandList->SetGraphicsRootConstantBufferView(3, sCameraAddress);
	sCommandList->SetGraphicsRootConstantBufferView(4, lightGroupResource->GetGpuVirtualAddress());

	// 破片ごとに異なる範囲を、引数バッファを使って1回の命令でまとめて描画
	sCommandList->ExecuteIndirect(
		sig, fractureInstance.GetNumInstance(),
		fractureInstance.GetArgumentBuffer().GetResource(), 0, nullptr, 0);
}

void ModelRenderer::DrawAnimation(const Model* model, WorldTransform& worldTransform, GpuResource* lightGroupResource, const GpuResource* material, const SkinCluster* skinCluster) {

	// メッシュを取得
	const std::vector<std::unique_ptr<Mesh>>& meshes = model->GetMeshes();
	const auto* skeleton = model->GetSkeleton();

	// 個体ごとのパレットが無ければモデルが持つパレットを使う
	if (skinCluster == nullptr) {
		skinCluster = skeleton->GetSkinClusterData();
	}

	for (uint32_t i = 0; i < meshes.size(); ++i) {

		// 頂点に加えて、影響するボーンの番号と重みも渡す
		D3D12_VERTEX_BUFFER_VIEW vbvs[2] = {
			meshes[i]->GetVertexBufferView(),
			skeleton->GetInfluenceBufferData(i)->GetView()
		};

		sCommandList->IASetVertexBuffers(0, 2, vbvs);
		sCommandList->IASetIndexBuffer(&meshes[i]->GetIndexBufferView());
		sCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		BindMaterial(0, model, meshes[i]->GetMaterialName(), material);
		sCommandList->SetGraphicsRootConstantBufferView(1, sFrameUploader->UploadConstant(worldTransform.GetGpuData()));
		sCommandList->SetGraphicsRootDescriptorTable(2, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());

		sCommandList->SetGraphicsRootDescriptorTable(3, skinCluster->wellBuffer.GetSrvGpuHandle());
		sCommandList->SetGraphicsRootConstantBufferView(4, sCameraAddress);

		sCommandList->SetGraphicsRootConstantBufferView(5, lightGroupResource->GetGpuVirtualAddress());
		sCommandList->SetGraphicsRootDescriptorTable(6, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());
		sCommandList->SetGraphicsRootDescriptorTable(7, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());

		DrawMesh(*meshes[i], 1);
	}
}

void ModelRenderer::DrawGrid(const Model* model, WorldTransform& worldTransform) {

	// メッシュを取得
	const std::vector<std::unique_ptr<Mesh>>& meshes = model->GetMeshes();

	BindMesh(*meshes[0]);
	sCommandList->SetGraphicsRootConstantBufferView(0, sFrameUploader->UploadConstant(worldTransform.GetGpuData()));
	sCommandList->SetGraphicsRootConstantBufferView(1, sCameraAddress);
	sCommandList->DrawIndexedInstanced(meshes[0]->GetTotalIndices(), 1, 0, 0, 0);
}

void ModelRenderer::DrawDebugLine(const D3D12_VERTEX_BUFFER_VIEW& vertexView, const uint32_t& totalVertices) {
	if (totalVertices < 2) { return; }
	// 頂点バッファを設定
	sCommandList->IASetVertexBuffers(0, 1, &vertexView);
	sCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_LINELIST);
	sCommandList->SetGraphicsRootConstantBufferView(0, sCameraAddress);
	sCommandList->DrawInstanced(totalVertices, 1, 0, 0);
}

void ModelRenderer::DrawSkybox(const Model* model, WorldTransform& worldTransform, const GpuResource* material) {
	// カメラ座標に変換
	if (model->IsLoad()) {
		worldTransform.SetWVPMatrix(model->GetLocalMatrix());
	}

	// メッシュを取得
	const std::vector<std::unique_ptr<Mesh>>& meshes = model->GetMeshes();

	for (uint32_t i = 0; i < meshes.size(); ++i) {
		BindMesh(*meshes[i]);

		BindMaterial(0, model, meshes[i]->GetMaterialName(), material);
		sCommandList->SetGraphicsRootDescriptorTable(2, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());
		sCommandList->SetGraphicsRootConstantBufferView(1, sFrameUploader->UploadConstant(worldTransform.GetGpuData()));
		sCommandList->SetGraphicsRootConstantBufferView(3, sCameraAddress);

		DrawMesh(*meshes[i], 1);
	}
}

void ModelRenderer::DrawShadowMap(const Model* model, WorldTransform& worldTransform) {
	// カメラ座標に変換
	if (model->IsLoad()) {
		worldTransform.SetWVPMatrix(model->GetLocalMatrix());
	}

	// メッシュを取得
	const std::vector<std::unique_ptr<Mesh>>& meshes = model->GetMeshes();

	for (uint32_t i = 0; i < meshes.size(); ++i) {
		BindMesh(*meshes[i]);

		sCommandList->SetGraphicsRootConstantBufferView(0, sFrameUploader->UploadConstant(worldTransform.GetGpuData()));
		sCommandList->SetGraphicsRootConstantBufferView(1, sCameraAddress);

		DrawMesh(*meshes[i], 1);
	}
}

void ModelRenderer::DrawLight(GpuResource* lightGroupResource) {
	sCommandList->SetGraphicsRootConstantBufferView(4, lightGroupResource->GetGpuVirtualAddress());
	sCommandList->SetGraphicsRootDescriptorTable(5, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());
	sCommandList->SetGraphicsRootDescriptorTable(6, sSrvManager->GetSRVHeap()->GetGPUDescriptorHandleForHeapStart());
}

void ModelRenderer::DrawRaytracing(const Model* model, WorldTransform& worldTransform) {
	model;
	worldTransform;
	//auto blasList = model->GetBLASList();
	//
	//for (const auto& blas : blasList) {
	//
	//}
}

void ModelRenderer::BindMesh(const Mesh& mesh) {
	sCommandList->IASetVertexBuffers(0, 1, &mesh.GetVertexBufferView());
	sCommandList->IASetIndexBuffer(&mesh.GetIndexBufferView());
	sCommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

void ModelRenderer::DrawMesh(const Mesh& mesh, uint32_t instanceCount) {
	// インデックスが無いモデルは、頂点の順番通りに描画する
	if (mesh.GetTotalIndices() != 0) {
		sCommandList->DrawIndexedInstanced(mesh.GetTotalIndices(), instanceCount, 0, 0, 0);
	} else {
		sCommandList->DrawInstanced(mesh.GetTotalVertices(), instanceCount, 0, 0);
	}
}

void ModelRenderer::BindMaterial(uint32_t rootIndex, const Model* model, const std::string& materialName, const GpuResource* material) {
	// マテリアルが設定されていなければデフォルトのマテリアルを使う
	if (material == nullptr) {
		const Material* drawMaterial = model->GetMaterial(materialName);
		sCommandList->SetGraphicsRootConstantBufferView(rootIndex, drawMaterial->GetGpuVirtualAddress());
	} else {
		sCommandList->SetGraphicsRootConstantBufferView(rootIndex, material->GetGpuVirtualAddress());
	}
}
