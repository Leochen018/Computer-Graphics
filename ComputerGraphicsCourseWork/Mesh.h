#pragma once
#include "Math.h"
#include "Core.h"
#include "Reflection.h"
#include "Texture.h"
#include <vector>
#include <string>

struct PRIM_VERTEX
{
	Vec3 position;
	Color colour;
};
class ScreenSpaceTriangle
{
public:
	ID3D12Resource* vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vbView;
	D3D12_INPUT_ELEMENT_DESC inputLayout[4];
	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc;

	void init(Core* core);
	void init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices);
	void draw(Core* core);
};
class ScreenPrim
{
public:
	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;
	PSOManager psos;
	ScreenSpaceTriangle prim;
	Shader shader;

	std::string file(std::string filename);
	void init(Core* core);
	void draw(Core* core, float time, Vec4* lights);

	
};
struct STATIC_VERTEX
{
	Vec3 pos;
	Vec3 normal;
	Vec4 tangent;
	float tu;
	float tv;
};
struct ANIMATED_VERTEX
{
	Vec3 pos;
	Vec3 normal;
	Vec4 tangent;
	float tu;
	float tv;
	unsigned int bonesIDs[4];
	float boneWeights[4];
};

STATIC_VERTEX addVertex(Vec3 p, Vec3 n, float tu, float tv);

class VertexLayoutCache
{
public:
	static const D3D12_INPUT_LAYOUT_DESC& getStaticLayout();
	static const D3D12_INPUT_LAYOUT_DESC& getAnimatedLayout();
	void init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices,
		unsigned int* indices, int numIndices);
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
		unsigned int* indices, int numIndices);

	void init(Core* core, std::vector<ANIMATED_VERTEX> vertices, std::vector<unsigned int> indices);

	void init(Core* core, std::vector <STATIC_VERTEX > vertices, std::vector <unsigned int > indices);
	void draw(Core* core);
};
class StaticMesh
{
public:
	std::vector<Mesh*> meshes;
	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;
	PSOManager psos;
	Shader shader;
	std::vector<unsigned int> textureIDs;
	TextureManager* textures = nullptr;

	std::string file(std::string filename);
	void compileShader();
	void draw(Core* core, Matrix& world, Matrix& vp);
	void init(Core* core, const std::string filename, TextureManager* _textures);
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

	std::string file(std::string filename);
	void compileShader();
	void init(Core* core);
	void draw(Core* core, Matrix& world, Matrix& vp);
};
class Cube
{
public:
	Mesh mesh;
	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;
	PSOManager psos;
	Shader shader;

	std::string file(std::string filename);
	void compileShader();

	void draw(Core* core, Matrix& world, Matrix& vp);

	void init(Core* core);
};
class Sphere
{
public:
	Mesh mesh;
	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;
	PSOManager psos;
	Shader shader;

	std::string file(std::string filename);

	void compileShader();

	void draw(Core* core, Matrix& world, Matrix& vp);

	void init(Core* core, int rings, int segments, float radius);
};