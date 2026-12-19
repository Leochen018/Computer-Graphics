#define _USE_MATH_DEFINES
#include "Mesh.h"
#include "GEMLoader.h"
#include <fstream>
#include <sstream>

void ScreenSpaceTriangle::init(Core* core)
{
	PRIM_VERTEX vertices[3];
	vertices[0].position = Vec3(0, 1.0f, 0);
	vertices[0].colour = Color(0, 1.0f, 0);
	vertices[1].position = Vec3(-1.0f, -1.0f, 0);
	vertices[1].colour = Color(1.0f, 0, 0);
	vertices[2].position = Vec3(1.0f, -1.0f, 0);
	vertices[2].colour = Color(0, 0, 1.0f);

	init(core, &vertices[0], sizeof(PRIM_VERTEX), 3);

	inputLayout[0] = { "POSITION" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 };
	inputLayout[1] = { "COLOUR" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 };
	inputLayout[2] = { "TANGENT" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 };
	inputLayout[3] = { "TEXCOORD" , 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 };
	inputLayoutDesc.NumElements = 4;
	inputLayoutDesc.pInputElementDescs = inputLayout;
}
void ScreenSpaceTriangle::init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices)
{
	D3D12_HEAP_PROPERTIES heapprops = {};
	heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
	heapprops.CreationNodeMask = 1;
	heapprops.VisibleNodeMask = 1;


	D3D12_RESOURCE_DESC vbDesc = {};
	vbDesc.Width = numVertices * vertexSizeInBytes;
	vbDesc.Height = 1;
	vbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	vbDesc.DepthOrArraySize = 1;
	vbDesc.MipLevels = 1;
	vbDesc.SampleDesc.Count = 1;
	vbDesc.SampleDesc.Quality = 0;
	vbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &vbDesc,
		D3D12_RESOURCE_STATE_COMMON, NULL, IID_PPV_ARGS(&vertexBuffer));

	core->uploadResource(vertexBuffer, vertices, numVertices * vertexSizeInBytes,
		D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

	vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vbView.StrideInBytes = vertexSizeInBytes;
	vbView.SizeInBytes = numVertices * vertexSizeInBytes;
}
void ScreenSpaceTriangle::draw(Core* core)
{
	core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	core->getCommandList()->IASetVertexBuffers(0, 1, &vbView);
	core->getCommandList()->DrawInstanced(3, 1, 0, 0);
}


std::string ScreenPrim::file(std::string filename)
{
	std::ifstream file(filename);
	std::stringstream buffer;
	buffer << file.rdbuf();
	return buffer.str();
}
void ScreenPrim::init(Core* core)
{

	std::string vertexShaderStr = file("triangle_vertex_shader.txt");
	std::string pixelShaderStr = file("triangle_pixel_shader.txt");
	ID3DBlob* status;
	HRESULT hr = D3DCompile(vertexShaderStr.c_str(), strlen(vertexShaderStr.c_str()), NULL,
		NULL, NULL, "VS", "vs_5_0", 0, 0, &vertexShader, &status);

	hr = D3DCompile(pixelShaderStr.c_str(), strlen(pixelShaderStr.c_str()), NULL, NULL,
		NULL, "PS", "ps_5_0", 0, 0, &pixelShader, &status);

	if (FAILED(hr))
	{
		MessageBoxA(NULL, (char*)status->GetBufferPointer(), "Shader Compile Error", 0);

		exit(0);
	}

	shader.reflect(core, vertexShader, shader.vsConstantBuffers);
	shader.reflect(core, pixelShader, shader.psConstantBuffers);

	prim.init(core);
	psos.createPSO(core, "Triangle", vertexShader, pixelShader, prim.inputLayoutDesc);
}
void ScreenPrim::draw(Core* core, float time, Vec4* lights) {
	core->beginRenderPass();
	psos.bind(core, "Triangle");
	shader.psConstantBuffers[0].update("time", &time);
	shader.psConstantBuffers[0].update("lights", lights);
	shader.apply(core);
	prim.draw(core);
}


const D3D12_INPUT_LAYOUT_DESC& VertexLayoutCache::getStaticLayout() 
{
	static const D3D12_INPUT_ELEMENT_DESC inputLayoutStatic[] = {
	{ "POSITION" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
	{ "NORMAL" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
	{ "TANGENT" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0,
	D3D12_APPEND_ALIGNED_ELEMENT , D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
	{ "TEXCOORD" , 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
	};
	static const D3D12_INPUT_LAYOUT_DESC desc = { inputLayoutStatic , 4 };
	return desc;
}
const D3D12_INPUT_LAYOUT_DESC& VertexLayoutCache::getAnimatedLayout() 
{
	static const D3D12_INPUT_ELEMENT_DESC inputLayoutAnimated[] = {
	{ "POSITION" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
	{ "NORMAL" , 0, DXGI_FORMAT_R32G32B32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
	{ "TANGENT" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
	{ "TEXCOORD" , 0, DXGI_FORMAT_R32G32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
	{ "BONEIDS" , 0, DXGI_FORMAT_R32G32B32A32_UINT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
	{ "BONEWEIGHTS" , 0, DXGI_FORMAT_R32G32B32A32_FLOAT , 0, D3D12_APPEND_ALIGNED_ELEMENT ,
	D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA , 0 },
	};
	static const D3D12_INPUT_LAYOUT_DESC desc = { inputLayoutAnimated , 6 };
	return desc;
}

void Mesh::init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices,
	unsigned int* indices, int numIndices)
{
	D3D12_HEAP_PROPERTIES heapprops = {};
	heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
	heapprops.CreationNodeMask = 1;
	heapprops.VisibleNodeMask = 1;


	D3D12_RESOURCE_DESC vbDesc = {};
	vbDesc.Width = numVertices * vertexSizeInBytes;
	vbDesc.Height = 1;
	vbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	vbDesc.DepthOrArraySize = 1;
	vbDesc.MipLevels = 1;
	vbDesc.SampleDesc.Count = 1;
	vbDesc.SampleDesc.Quality = 0;
	vbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	HRESULT hr;
	hr = core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &vbDesc,
		D3D12_RESOURCE_STATE_COMMON, NULL, IID_PPV_ARGS(&vertexBuffer));
	core->uploadResource(vertexBuffer, vertices, numVertices * vertexSizeInBytes,
		D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

	vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vbView.StrideInBytes = vertexSizeInBytes;
	vbView.SizeInBytes = numVertices * vertexSizeInBytes;

	D3D12_RESOURCE_DESC ibDesc;
	memset(&ibDesc, 0, sizeof(D3D12_RESOURCE_DESC));
	ibDesc.Width = numIndices * sizeof(unsigned int);
	ibDesc.Height = 1;
	ibDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	ibDesc.DepthOrArraySize = 1;
	ibDesc.MipLevels = 1;
	ibDesc.SampleDesc.Count = 1;
	ibDesc.SampleDesc.Quality = 0;
	ibDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
	hr = core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &ibDesc,
		D3D12_RESOURCE_STATE_COMMON, NULL, IID_PPV_ARGS(&indexBuffer));
	core->uploadResource(indexBuffer, indices, numIndices * sizeof(unsigned int),
		D3D12_RESOURCE_STATE_INDEX_BUFFER);

	ibView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
	ibView.Format = DXGI_FORMAT_R32_UINT;
	ibView.SizeInBytes = numIndices * sizeof(unsigned int);
	numMeshIndices = numIndices;
}
void Mesh::init(Core* core, std::vector <ANIMATED_VERTEX > vertices, std::vector <unsigned int > indices)
{
	init(core, &vertices[0], sizeof(ANIMATED_VERTEX), vertices.size(), &indices[0], indices.size());
	inputLayoutDesc = VertexLayoutCache::getAnimatedLayout();
}
void Mesh::init(Core* core, std::vector <STATIC_VERTEX > vertices, std::vector <unsigned int > indices)
{
	init(core, &vertices[0], sizeof(STATIC_VERTEX), vertices.size(), &indices[0], indices.size());
	inputLayoutDesc = VertexLayoutCache::getStaticLayout();
}

void Mesh::draw(Core* core)
{
	core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	core->getCommandList()->IASetVertexBuffers(0, 1, &vbView);
	core->getCommandList()->IASetIndexBuffer(&ibView);
	core->getCommandList()->DrawIndexedInstanced(numMeshIndices, 1, 0, 0, 0);
}
void StaticMesh::draw(Core* core, Matrix& world, Matrix& vp)
{
	psos.bind(core, "StaticMesh");
	shader->vsConstantBuffers[0].update("W", &world);   //  slide line 1
	shader->vsConstantBuffers[0].update("VP", &vp);     //  slide line 2
	shader->apply(core);
	for (int i = 0; i < meshes.size(); i++)
	{
		shader->updateTexturePS(core, "tex", materialOffsets[i]);
		meshes[i]->draw(core);
	}

}
void StaticMesh::init(Core* core, const std::string filename, TextureManager* _textures, ShaderManager* shaders)
{
	GEMLoader::GEMModelLoader loader;
	std::vector <GEMLoader::GEMMesh> gemmeshes;
	textures = _textures;
	loader.load(filename, gemmeshes);
	for (int i = 0; i < gemmeshes.size(); i++) {
		Mesh* mesh = new Mesh();
		std::vector <STATIC_VERTEX > vertices;
		for (int j = 0; j < gemmeshes[i].verticesStatic.size(); j++)
		{
			STATIC_VERTEX v;
			memcpy(&v, &gemmeshes[i].verticesStatic[j], sizeof(STATIC_VERTEX));
			boundsMin = Vec3(fminf(boundsMin.x, v.pos.x), fminf(boundsMin.y, v.pos.y), fminf(boundsMin.z, v.pos.z));
			boundsMax = Vec3(fmaxf(boundsMax.x, v.pos.x), fmaxf(boundsMax.y, v.pos.y), fmaxf(boundsMax.z, v.pos.z));

			vertices.push_back(v);
		}
		std::string albedo = gemmeshes[i].material.find("albedo").getValue();

		std::string nh = gemmeshes[i].material.find("nh").getValue();

		unsigned int albedoID = textures->load(core, TextureManager::texturePath(filename, albedo), true); //sRGB colour
		unsigned int normalID = textures->load(core, TextureManager::texturePath(filename, nh), false); // linear data
		textureIDs.push_back(albedoID);


		int first = textures->find(albedoID)->createSRV(core);   // t0
		textures->find(normalID)->createSRV(core);
		materialOffsets.push_back(first);

		mesh->init(core, vertices, gemmeshes[i].indices);
		meshes.push_back(mesh);
	}
	shader = shaders->load(core, "Static", "vertex_shader.txt", "pixel_shader.txt");
	psos.createPSO(core, "StaticMesh", shader->vertexShader, shader->pixelShader, meshes[0]->inputLayoutDesc);
}
STATIC_VERTEX addVertex(Vec3 p, Vec3 n, float tu, float tv)
{
	STATIC_VERTEX v;
	v.pos = p;
	v.normal = n;
	v.tangent = Vec4(0, 0, 0, 1.0f); // For now
	v.tu = tu;
	v.tv = tv;
	return v;
}
std::string Plane::file(std::string filename)
{
	std::ifstream file(filename);
	std::stringstream buffer;
	buffer << file.rdbuf();
	return buffer.str();
}
void Plane::compileShader
()
{
	std::string vertexShaderStr = file("vertex_shader.txt");
	std::string pixelShaderStr = file("pixel_shader.txt");
	ID3DBlob* status;
	HRESULT hr = D3DCompile(vertexShaderStr.c_str(), strlen(vertexShaderStr.c_str()), NULL,
		NULL, NULL, "VS", "vs_5_0", 0, 0, &vertexShader, &status);

	hr = D3DCompile(pixelShaderStr.c_str(), strlen(pixelShaderStr.c_str()), NULL, NULL,
		NULL, "PS", "ps_5_0", 0, 0, &pixelShader, &status);

	if (FAILED(hr))
	{
		MessageBoxA(NULL, (char*)status->GetBufferPointer(), "Shader Compile Error", 0);
		exit(0);
	}
}
void Plane::init(Core* core)
{

	std::vector <STATIC_VERTEX > vertices;
	vertices.push_back(addVertex(Vec3(-15, 0, -15), Vec3(0, 1, 0), 0, 0));
	vertices.push_back(addVertex(Vec3(15, 0, -15), Vec3(0, 1, 0), 1, 0));
	vertices.push_back(addVertex(Vec3(-15, 0, 15), Vec3(0, 1, 0), 0, 1));
	vertices.push_back(addVertex(Vec3(15, 0, 15), Vec3(0, 1, 0), 1, 1));
	std::vector <unsigned int > indices;
	indices.push_back(2); indices.push_back(1); indices.push_back(0);
	indices.push_back(1); indices.push_back(2); indices.push_back(3);
	mesh.init(core, vertices, indices);

	compileShader();
	shader.reflect(core, vertexShader, shader.vsConstantBuffers);
	shader.reflect(core, pixelShader, shader.psConstantBuffers);
	psos.createPSO(core, "Plane", vertexShader, pixelShader, mesh.inputLayoutDesc);
}
void Plane::draw(Core* core, Matrix& world, Matrix& vp)
{
	psos.bind(core, "Plane");
	shader.vsConstantBuffers[0].update("W", &world);   // ← slide line 1
	shader.vsConstantBuffers[0].update("VP", &vp);     // ← slide line 2
	shader.apply(core);
	mesh.draw(core);
}
std::string Cube::file(std::string filename)
{
	std::ifstream file(filename);
	std::stringstream buffer;
	buffer << file.rdbuf();
	return buffer.str();
}
void Cube::compileShader
()
{
	std::string vertexShaderStr = file("vertex_shader.txt");
	std::string pixelShaderStr = file("pixel_shader.txt");
	ID3DBlob* status;
	HRESULT hr = D3DCompile(vertexShaderStr.c_str(), strlen(vertexShaderStr.c_str()), NULL,
		NULL, NULL, "VS", "vs_5_0", 0, 0, &vertexShader, &status);

	hr = D3DCompile(pixelShaderStr.c_str(), strlen(pixelShaderStr.c_str()), NULL, NULL,
		NULL, "PS", "ps_5_0", 0, 0, &pixelShader, &status);

	if (FAILED(hr))
	{
		MessageBoxA(NULL, (char*)status->GetBufferPointer(), "Shader Compile Error", 0);
		exit(0);
	}
}
void Cube::draw(Core* core, Matrix& world, Matrix& vp)
{
	psos.bind(core, "Cube");
	shader.vsConstantBuffers[0].update("W", &world);   // ← slide line 1
	shader.vsConstantBuffers[0].update("VP", &vp);     // ← slide line 2
	shader.apply(core);
	mesh.draw(core);
}
void Cube::init(Core* core)
{
	std::vector <STATIC_VERTEX > vertices;
	Vec3 p0 = Vec3(-1.0f, -1.0f, -1.0f);
	Vec3 p1 = Vec3(1.0f, -1.0f, -1.0f);
	Vec3 p2 = Vec3(1.0f, 1.0f, -1.0f);
	Vec3 p3 = Vec3(-1.0f, 1.0f, -1.0f);
	Vec3 p4 = Vec3(-1.0f, -1.0f, 1.0f);
	Vec3 p5 = Vec3(1.0f, -1.0f, 1.0f);
	Vec3 p6 = Vec3(1.0f, 1.0f, 1.0f);
	Vec3 p7 = Vec3(-1.0f, 1.0f, 1.0f);

	vertices.push_back(addVertex(p0, Vec3(0.0f, 0.0f, -1.0f), 0.0f, 1.0f));
	vertices.push_back(addVertex(p1, Vec3(0.0f, 0.0f, -1.0f), 1.0f, 1.0f));
	vertices.push_back(addVertex(p2, Vec3(0.0f, 0.0f, -1.0f), 1.0f, 0.0f));
	vertices.push_back(addVertex(p3, Vec3(0.0f, 0.0f, -1.0f), 0.0f, 0.0f));
	vertices.push_back(addVertex(p5, Vec3(0.0f, 0.0f, 1.0f), 0.0f, 1.0f));
	vertices.push_back(addVertex(p4, Vec3(0.0f, 0.0f, 1.0f), 1.0f, 1.0f));
	vertices.push_back(addVertex(p7, Vec3(0.0f, 0.0f, 1.0f), 1.0f, 0.0f));
	vertices.push_back(addVertex(p6, Vec3(0.0f, 0.0f, 1.0f), 0.0f, 0.0f));
	vertices.push_back(addVertex(p4, Vec3(-1.0f, 0.0f, 0.0f), 0.0f, 1.0f));
	vertices.push_back(addVertex(p0, Vec3(-1.0f, 0.0f, 0.0f), 1.0f, 1.0f));
	vertices.push_back(addVertex(p3, Vec3(-1.0f, 0.0f, 0.0f), 1.0f, 0.0f));
	vertices.push_back(addVertex(p7, Vec3(-1.0f, 0.0f, 0.0f), 0.0f, 0.0f));

	vertices.push_back(addVertex(p1, Vec3(1.0f, 0.0f, 0.0f), 0.0f, 1.0f));
	vertices.push_back(addVertex(p5, Vec3(1.0f, 0.0f, 0.0f), 1.0f, 1.0f));
	vertices.push_back(addVertex(p6, Vec3(1.0f, 0.0f, 0.0f), 1.0f, 0.0f));
	vertices.push_back(addVertex(p2, Vec3(1.0f, 0.0f, 0.0f), 0.0f, 0.0f));
	vertices.push_back(addVertex(p3, Vec3(0.0f, 1.0f, 0.0f), 0.0f, 1.0f));
	vertices.push_back(addVertex(p2, Vec3(0.0f, 1.0f, 0.0f), 1.0f, 1.0f));
	vertices.push_back(addVertex(p6, Vec3(0.0f, 1.0f, 0.0f), 1.0f, 0.0f));
	vertices.push_back(addVertex(p7, Vec3(0.0f, 1.0f, 0.0f), 0.0f, 0.0f));
	vertices.push_back(addVertex(p4, Vec3(0.0f, -1.0f, 0.0f), 0.0f, 1.0f));
	vertices.push_back(addVertex(p5, Vec3(0.0f, -1.0f, 0.0f), 1.0f, 1.0f));
	vertices.push_back(addVertex(p1, Vec3(0.0f, -1.0f, 0.0f), 1.0f, 0.0f));
	vertices.push_back(addVertex(p0, Vec3(0.0f, -1.0f, 0.0f), 0.0f, 0.0f));

	std::vector <unsigned int > indices;
	indices.push_back(0); indices.push_back(1); indices.push_back(2);
	indices.push_back(0); indices.push_back(2); indices.push_back(3);
	indices.push_back(4); indices.push_back(5); indices.push_back(6);
	indices.push_back(4); indices.push_back(6); indices.push_back(7);
	indices.push_back(8); indices.push_back(9); indices.push_back(10);
	indices.push_back(8); indices.push_back(10); indices.push_back(11);
	indices.push_back(12); indices.push_back(13); indices.push_back(14);
	indices.push_back(12); indices.push_back(14); indices.push_back(15);
	indices.push_back(16); indices.push_back(17); indices.push_back(18);
	indices.push_back(16); indices.push_back(18); indices.push_back(19);
	indices.push_back(20); indices.push_back(21); indices.push_back(22);
	indices.push_back(20); indices.push_back(22); indices.push_back(23);

	mesh.init(core, vertices, indices);
	compileShader();
	shader.reflect(core, vertexShader, shader.vsConstantBuffers);
	shader.reflect(core, pixelShader, shader.psConstantBuffers);
	psos.createPSO(core, "Cube", vertexShader, pixelShader, mesh.inputLayoutDesc);
}
std::string Sphere::file(std::string filename)
{
	std::ifstream file(filename);
	std::stringstream buffer;
	buffer << file.rdbuf();
	return buffer.str();
}
void Sphere::compileShader()
{
	std::string vertexShaderStr = file("vertex_shader.txt");
	std::string pixelShaderStr = file("pixel_shader.txt");
	ID3DBlob* status;
	HRESULT hr = D3DCompile(vertexShaderStr.c_str(), strlen(vertexShaderStr.c_str()), NULL,
		NULL, NULL, "VS", "vs_5_0", 0, 0, &vertexShader, &status);
	if (FAILED(hr))
	{
		MessageBoxA(NULL, (char*)status->GetBufferPointer(), "Vertex Shader Compile Error", 0);
		exit(0);
	}

	hr = D3DCompile(pixelShaderStr.c_str(), strlen(pixelShaderStr.c_str()), NULL, NULL,
		NULL, "PS", "ps_5_0", 0, 0, &pixelShader, &status);

	if (FAILED(hr))
	{
		MessageBoxA(NULL, (char*)status->GetBufferPointer(), "Pixle Shader Compile Error", 0);
		exit(0);
	}
}
void Sphere::draw(Core* core, Matrix& world, Matrix& vp)
{
	psos.bind(core, "Sphere");
	shader.vsConstantBuffers[0].update("W", &world);
	shader.vsConstantBuffers[0].update("VP", &vp);
	shader.apply(core);
	mesh.draw(core);
}
void Sphere::init(Core* core, int rings, int segments, float radius)
{
	std::vector <STATIC_VERTEX> vertices;
	for (int lat = 0; lat <= rings; lat++) {
		float theta = lat * M_PI / rings;
		float sinTheta = sinf(theta);
		float cosTheta = cosf(theta);
		for (int lon = 0; lon <= segments; lon++) {
			float phi = lon * 2.0f * M_PI / segments;
			float sinPhi = sinf(phi);
			float cosPhi = cosf(phi);
			Vec3 position(radius * sinTheta * cosPhi, radius * cosTheta,
				radius * sinTheta * sinPhi);
			Vec3 normal = position.Normalize();
			float tu = 1.0f - (float)lon / segments;
			float tv = 1.0f - (float)lat / rings;
			vertices.push_back(addVertex(position, normal, tu, tv));
		}
	}
	std::vector<unsigned int> indices;
	for (int lat = 0; lat < rings; lat++)
	{
		for (int lon = 0; lon < segments; lon++)
		{
			int current = lat * (segments + 1) + lon;
			int next = current + segments + 1;
			indices.push_back(current);
			indices.push_back(next);
			indices.push_back(current + 1);
			indices.push_back(current + 1);
			indices.push_back(next);
			indices.push_back(next + 1);
		}

	}
	mesh.init(core, vertices, indices);
	compileShader();
	shader.reflect(core, vertexShader, shader.vsConstantBuffers);
	shader.reflect(core, pixelShader, shader.psConstantBuffers);
	psos.createPSO(core, "Sphere", vertexShader, pixelShader, mesh.inputLayoutDesc);
}
void Skybox::init(Core* core, ShaderManager* shaders, const std::string& folder)
{

	std::string faceSkyboxFiles[6] = { "right.png", "left.png", "up.png", "down.png", "front.png", "back.png" };
	Vec3 forward[6] = { Vec3(1,0,0),  Vec3(-1,0,0), Vec3(0,1,0),  Vec3(0,-1,0), Vec3(0,0,1), Vec3(0,0,-1) };
	Vec3 right[6] = { Vec3(0,0,-1), Vec3(0,0,1),  Vec3(1,0,0),  Vec3(1,0,0),  Vec3(1,0,0), Vec3(-1,0,0) };
	Vec3 up[6] = { Vec3(0,1,0),  Vec3(0,1,0),  Vec3(0,0,-1), Vec3(0,0,1),  Vec3(0,1,0), Vec3(0,1,0) };

	const float e = 0.001f;

	std::vector<STATIC_VERTEX> vertices;
	std::vector<unsigned int> indices;
	std::vector<std::string> paths;

	for (int i = 0; i < 6; i++)
	{
		Vec3 f = forward[i];
		Vec3 r = right[i];
		Vec3 u = up[i];
		Vec3 n = forward[i] * -1.0f;

		STATIC_VERTEX v0 = addVertex(f - r + u, n, e, e);       v0.tangent.w = (float)i;
		STATIC_VERTEX v1 = addVertex(f + r + u, n, 1 - e, e);       v1.tangent.w = (float)i;
		STATIC_VERTEX v2 = addVertex(f - r - u, n, e, 1 - e);   v2.tangent.w = (float)i;
		STATIC_VERTEX v3 = addVertex(f + r - u, n, 1 - e, 1 - e);   v3.tangent.w = (float)i;
		vertices.push_back(v0);
		vertices.push_back(v1);
		vertices.push_back(v2);
		vertices.push_back(v3);

		unsigned int b = 4 * i;
		indices.push_back(b + 0); indices.push_back(b + 1); indices.push_back(b + 2);
		indices.push_back(b + 2); indices.push_back(b + 1); indices.push_back(b + 3);
		paths.push_back(folder + faceSkyboxFiles[i]);
	}
	mesh.init(core, vertices, indices);
	textures.init(core, paths, true);
	shader = shaders->load(core, "Sky", "vertex_shader.txt", "sky_pixel_shader.txt");
	psos.createPSO(core, "Sky", shader->vertexShader, shader->pixelShader, mesh.inputLayoutDesc);
}
void Skybox::draw(Core* core, Matrix& world, Matrix& vp)
{
	psos.bind(core, "Sky");
	shader->vsConstantBuffers[0].update("W", &world);
	shader->vsConstantBuffers[0].update("VP", &vp);
	shader->apply(core);
	shader->updateTexturePS(core, "faces", textures.heapOffset);   // one SRV = all 6 slices
	mesh.draw(core);                                                   // one draw call
}
void Ground::init(Core* core, TextureManager* textures, ShaderManager* shaders, const std::string& folder, float size, float tiles)
{
	float h = size * 0.5f; // centred at 0,0
	Vec3 up(0.0f, 1.0f, 0.0f);
	std::vector<STATIC_VERTEX> vertices;
	vertices.push_back(addVertex(Vec3(-h, 0.0f, -h), up, 0.0f, tiles));
	vertices.push_back(addVertex(Vec3(h, 0.0f, -h), up, tiles, tiles));
	vertices.push_back(addVertex(Vec3(-h, 0.0f, h), up, 0.0f, 0.0f));
	vertices.push_back(addVertex(Vec3(h, 0.0f, h), up, tiles, 0.0f));

	for (int i = 0; i < 4; i++)
	{
		vertices[i].tangent = Vec4(1.0f, 0.0f, 0.0f, 1.0f);
	}
	std::vector<unsigned int> indices = { 0, 2, 1,   1, 2, 3 };   // 2 triangles
	mesh.init(core, vertices, indices);

	unsigned int albedoID = textures->load(core, folder + "ground_albedo.jpg", true);    // sRGB colour
	unsigned int normalID = textures->load(core, folder + "ground_normal.jpg", false);   // linear data
	unsigned int heightID = textures->load(core, folder + "ground_height.jpg", false);
	textureOffset = textures->find(albedoID)->createSRV(core); //t0 t1 t2
	textures->find(normalID)->createSRV(core);
	textures->find(heightID)->createSRV(core);

	shader = shaders->load(core, "Ground", "ground_vertex_shader.txt", "ground_pixel_shader.txt");
	psos.createPSO(core, "Ground", shader->vertexShader, shader->pixelShader, mesh.inputLayoutDesc);
}

void Ground::draw(Core* core, Matrix& vp, Vec3& cameraPos)
{
	Matrix w;  
	psos.bind(core, "Ground");
	shader->vsConstantBuffers[0].update("W", &w);
	shader->vsConstantBuffers[0].update("VP", &vp);
	shader->psConstantBuffers[0].update("cameraPos", &cameraPos);
	shader->apply(core);
	shader->updateTexturePS(core, "tex", textureOffset);
	mesh.draw(core);
}