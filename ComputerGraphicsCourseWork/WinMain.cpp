#define _USE_MATH_DEFINES
#include "Window.h"
#include "Core.h"
#include "Math.h"
#include <fstream >
#include <sstream >
#include "Reflection.h"
#include "GEMLoader.h"

extern "C" {
	_declspec (dllexport) DWORD NvOptimusEnablement = 0x00000001;
}

struct PRIM_VERTEX
{
	Vec3 position;
	Color colour;
};

class Timer
{
private:
	LARGE_INTEGER freq;   // Frequency of the performance counter
	LARGE_INTEGER start;  // Starting time

public:
	// Constructor that initializes the frequency
	Timer()
	{
		QueryPerformanceFrequency(&freq);
		reset();
	}

	// Resets the timer
	void reset()
	{
		QueryPerformanceCounter(&start);
	}

	// Returns the elapsed time since the last reset in seconds. Note this should only be called once per frame as it resets the timer.
	float dt()
	{
		LARGE_INTEGER cur;
		QueryPerformanceCounter(&cur);
		float value = static_cast<float>(cur.QuadPart - start.QuadPart) / freq.QuadPart;
		reset();
		return value;
	}
};

class ScreenSpaceTriangle
{
public:
	ID3D12Resource* vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vbView;
	D3D12_INPUT_ELEMENT_DESC inputLayout[4];
	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc;


	void init(Core* core)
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
	void init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices)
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

	void draw(Core* core)
	{
		core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		core->getCommandList()->IASetVertexBuffers(0, 1, &vbView);
		core->getCommandList()->DrawInstanced(3, 1, 0, 0);
	}
};

class ScreenPrim
{
public:
	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;
	PSOManager psos;
	ScreenSpaceTriangle prim;
	Shader shader;
	std::string file(std::string filename)
	{
		std::ifstream file(filename);
		std::stringstream buffer;
		buffer << file.rdbuf();
		return buffer.str();
	}
	void init(Core *core)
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
	void draw(Core* core, float time, Vec4* lights) {
		core->beginRenderPass();
		psos.bind(core, "Triangle");
		shader.psConstantBuffers[0].update("time", &time);
		shader.psConstantBuffers[0].update("lights", lights);
		shader.apply(core);
		prim.draw(core);
	}
};

struct STATIC_VERTEX
{
	Vec3 pos;
	Vec3 normal;
	Vec4 tangent;
	float tu;
	float tv;
};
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

class VertexLayoutCache
{
public:


	static const D3D12_INPUT_LAYOUT_DESC& getStaticLayout() {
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

	void init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices,
		unsigned int* indices, int numIndices)
	{

	}

};

class Mesh
{
public:
	ID3D12Resource* vertexBuffer;
	ID3D12Resource* indexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vbView;
	D3D12_INDEX_BUFFER_VIEW ibView;
	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc;
	unsigned int numMeshIndices;

	void init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices,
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
	void init(Core* core, std::vector <STATIC_VERTEX > vertices, std::vector <unsigned int > indices)
	{
		init(core, &vertices[0], sizeof(STATIC_VERTEX), vertices.size(), &indices[0], indices.size());
		inputLayoutDesc = VertexLayoutCache::getStaticLayout();
	}

	void draw(Core* core)
	{
		core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		core->getCommandList()->IASetVertexBuffers(0, 1, &vbView);
		core->getCommandList()->IASetIndexBuffer(&ibView);
		core->getCommandList()->DrawIndexedInstanced(numMeshIndices, 1, 0, 0, 0);
	}
};
class StaticMesh
{
public:
	std::vector<Mesh*> meshes;
	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;
	PSOManager psos;
	Shader shader;

	std::string file(std::string filename)
	{
		std::ifstream file(filename);
		std::stringstream buffer;
		buffer << file.rdbuf();
		return buffer.str();
	}
	void compileShader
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
	void draw(Core* core, Matrix& world, Matrix& vp)
	{
		psos.bind(core, "StaticMesh");
		shader.vsConstantBuffers[0].update("W", &world);   // ← slide line 1
		shader.vsConstantBuffers[0].update("VP", &vp);     // ← slide line 2
		shader.apply(core);
		for (int i = 0; i < meshes.size(); i++ )
		{
			meshes[i]->draw(core);
		}
		
	}
	
	void init(Core* core, const std::string filename)
	{
		GEMLoader::GEMModelLoader loader;
		std::vector <GEMLoader::GEMMesh> gemmeshes;
		loader.load(filename, gemmeshes);
		for (int i = 0; i < gemmeshes.size(); i++) {
			Mesh* mesh = new Mesh();
			std::vector <STATIC_VERTEX > vertices;
			for (int j = 0; j < gemmeshes[i].verticesStatic.size(); j++)
			{
				STATIC_VERTEX v;
				memcpy(&v, &gemmeshes[i].verticesStatic[j], sizeof(STATIC_VERTEX));
				vertices.push_back(v);
			}
			mesh->init(core, vertices, gemmeshes[i].indices);
			meshes.push_back(mesh);
		}
		compileShader();
		shader.reflect(core, vertexShader, shader.vsConstantBuffers);
		shader.reflect(core, pixelShader, shader.psConstantBuffers);
		psos.createPSO(core, "StaticMesh", vertexShader, pixelShader, meshes[0]->inputLayoutDesc);
	}
};

class Plane
{
public:
	Mesh mesh;
	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;
	PSOManager psos;
	ConstantBuffer constantBuffer;
	ScreenSpaceTriangle prim;
	Shader shader;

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
	std::string file(std::string filename)
	{
		std::ifstream file(filename);
		std::stringstream buffer;
		buffer << file.rdbuf();
		return buffer.str();
	}
	void compileShader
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
	void init(Core * core)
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
		compileShader();
		shader.reflect(core, vertexShader, shader.vsConstantBuffers);
		shader.reflect(core, pixelShader, shader.psConstantBuffers);
		psos.createPSO(core, "Plane", vertexShader, pixelShader, mesh.inputLayoutDesc);
		

		

	}
	void draw(Core* core, Matrix& world, Matrix& vp)
	{
		psos.bind(core, "Plane");
		shader.vsConstantBuffers[0].update("W", &world);   // ← slide line 1
		shader.vsConstantBuffers[0].update("VP", &vp);     // ← slide line 2
		shader.apply(core);
		mesh.draw(core);
	}
		

	
};
class Cube
{
public:
	Mesh mesh;
	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;
	PSOManager psos;
	Shader shader;

	std::string file(std::string filename)
	{
		std::ifstream file(filename);
		std::stringstream buffer;
		buffer << file.rdbuf();
		return buffer.str();
	}
	void compileShader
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
	void draw(Core* core, Matrix& world, Matrix& vp)
	{
		psos.bind(core, "Cube");
		shader.vsConstantBuffers[0].update("W", &world);   // ← slide line 1
		shader.vsConstantBuffers[0].update("VP", &vp);     // ← slide line 2
		shader.apply(core);
		mesh.draw(core);
	}
	void init(Core* core)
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
};

class Sphere
{
public:
	Mesh mesh;
	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;
	PSOManager psos;
	Shader shader;

	std::string file(std::string filename)
	{
		std::ifstream file(filename);
		std::stringstream buffer;
		buffer << file.rdbuf();
		return buffer.str();
	}
	void compileShader
	()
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
	void draw(Core* core, Matrix& world, Matrix& vp)
	{
		psos.bind(core, "Sphere");
		shader.vsConstantBuffers[0].update("W", &world);   
		shader.vsConstantBuffers[0].update("VP", &vp);     
		shader.apply(core);
		mesh.draw(core);
	}

	void init(Core* core, int rings, int segments, float radius)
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
	};



	int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow)
	{
		Window window;
		Core core;
		Timer timer; //need gamesengineeringbase.h deltatime
		Mesh mesh;
		Plane plane;
		Cube cube;
		Sphere sphere;
		StaticMesh staticMesh;
		
		window.create(1024, 1024, "My Window");
		core.init(window.hwnd, 1024, 1024);
		plane.init(&core);
		cube.init(&core);
		sphere.init(&core, 16, 24, 2.0f);
		staticMesh.init(&core, "../Models/Models/mountain_001.gem");

		float time = 0.0f;
		Matrix proj = Matrix::perspectiveProjMatrix(60, 1.0f, 100.0f, 0.1f);

		while (true)
		{
			float dt = timer.dt();

			time += dt;

			core.beginFrame();
			window.processMessages();

			if (window.keys[VK_ESCAPE] == 1)
			{
				break;
			}


			core.beginRenderPass();

			// Vec3 from: this is where the camera moves about from
			Vec3 from = Vec3(25 * cosf(time), 5, 25 * sinf(time)); // (circle radius, height, circle radius)
			Matrix v = Matrix::lookAt(from, Vec3(0, 1, 0), Vec3(0, 1, 0));
			Matrix vp = proj * v;

			
			Matrix modelW = Matrix::Translate(0, 0, 0)* Matrix::Scale(0.01f,0.01f,0.01f);   // position * scale
			staticMesh.draw(&core, modelW, vp);

			core.finishFrame();

		
		}
		core.flushGraphicsQueue();
		return 0;

	}



