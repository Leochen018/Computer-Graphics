#pragma once
#include "Math.h"
#include "Core.h"
#include "Reflection.h"
#include "Texture.h"
#include <vector>
#include <string>
#include <cfloat>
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

	PSOManager psos;
	Shader* shader = nullptr;
	std::vector<unsigned int> textureIDs;
	std::vector<unsigned int> materialOffsets;
	TextureManager* textures = nullptr;
	Vec3 boundsMin = Vec3(FLT_MAX, FLT_MAX, FLT_MAX);
	Vec3 boundsMax = Vec3(-FLT_MAX, -FLT_MAX, -FLT_MAX);


	void draw(Core* core, Matrix& world, Matrix& vp);
	void init(Core* core, const std::string filename, TextureManager* _textures, ShaderManager* shaders);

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
class Skybox
{
public:
	Mesh mesh;
	TextureArray textures;
	PSOManager psos;
	Shader* shader = nullptr;

	void init(Core* core, ShaderManager* shaders, const std::string& folder);
	void draw(Core* core, Matrix& world, Matrix& vp);
	void release() { textures.release(); }
};
class Ground
{
public:
	Mesh mesh;
	PSOManager psos;
	Shader* shader = nullptr;
	int textureOffset = 0;

	void init(Core* core, TextureManager* textures, ShaderManager* shaders,
		const std::string& folder, float size, float tiles);
	void draw(Core* core, Matrix& vp, Vec3& cameraPos);
};