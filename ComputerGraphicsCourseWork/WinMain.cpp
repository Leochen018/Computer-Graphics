#define _USE_MATH_DEFINES
#include "Window.h"
#include "Core.h"
#include "Math.h"
#include <fstream >
#include <sstream >
#include "Mesh.h"
#include "Timer.h"
#include "Animation.h"
#include "AnimationController.h"
#include "GEMLoader.h"
#include "Texture.h"
//do animation controller- good marks
// do texture manager

extern "C" {
	_declspec (dllexport) DWORD NvOptimusEnablement = 0x00000001;
}
class AnimatedModel
{
public:
	std::vector <Mesh> meshes;
	Animation animation;
	PSOManager psos;
	Shader shader;

	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;

	std::vector<unsigned int> textureIDs;
	TextureManager* textures;
	
	std::string file(std::string filename)
	{
		std::ifstream f(filename);
		std::stringstream buffer;
		buffer << f.rdbuf();
		return buffer.str();
	}

	void listAnimationNames(const GEMLoader::GEMAnimation& gemanimation)
	{
		for (int i = 0; i < gemanimation.animations.size(); i++)
		{
			//std::cout << gemanimation.animations[i].name << std::endl;
			OutputDebugStringA((gemanimation.animations[i].name + "\n").c_str());
		}
	}
	void compileShader()
	{
		std::string vertexShaderStr = file("Animated_vertex_shader.txt");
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
	void init(Core* core, std::string filename, TextureManager* _textures)
	{
		GEMLoader::GEMModelLoader loader;
		std::vector <GEMLoader::GEMMesh> gemmeshes;
		GEMLoader::GEMAnimation gemanimation;
		textures = _textures;
		loader.load(filename, gemmeshes, gemanimation);
		listAnimationNames(gemanimation);
		for (int i = 0; i < gemmeshes.size(); i++) {
			Mesh mesh;
			std::vector <ANIMATED_VERTEX > vertices;
			for (int j = 0; j < gemmeshes[i].verticesAnimated.size(); j++) {
				ANIMATED_VERTEX v;
				memcpy(&v, &gemmeshes[i].verticesAnimated[j], sizeof(ANIMATED_VERTEX));
				vertices.push_back(v);
			}
			//looks up the property by name and return string
			std::string albedo = gemmeshes[i].material.find("albedo").getValue();
			textureIDs.push_back(textures->load(core, TextureManager::texturePath(filename, albedo)));
			mesh.init(core, vertices, gemmeshes[i].indices);
			meshes.push_back(mesh);
		}
		for (int i = 0; i < gemanimation.bones.size(); i++)
		{
			Bone bone;
			bone.name = gemanimation.bones[i].name;
			memcpy(&bone.offset, &gemanimation.bones[i].offset, 16 * sizeof(float));
			bone.parentIndex = gemanimation.bones[i].parentIndex;
			animation.skeleton.bones.push_back(bone);
		}
		memcpy(&animation.skeleton.globalInverse, &gemanimation.globalInverse, 16 * sizeof(float));

		for (int i = 0; i < gemanimation.animations.size(); i++)
		{
			std::string name = gemanimation.animations[i].name;
			AnimationSequence aseq;
			aseq.ticksPerSecond = gemanimation.animations[i].ticksPerSecond;
			for (int n = 0; n < gemanimation.animations[i].frames.size(); n++)
			{
				AnimationFrame frame;
				for (int index = 0; index < gemanimation.animations[i].frames[n].positions.size(); index++)
				{
					Vec3 p;
					Quaternion q;
					Vec3 s;
					memcpy(&p, &gemanimation.animations[i].frames[n].positions[index], sizeof(Vec3));
					frame.positions.push_back(p);
					memcpy(&q, &gemanimation.animations[i].frames[n].rotations[index], sizeof(Quaternion));
					frame.rotations.push_back(q);
					memcpy(&s, &gemanimation.animations[i].frames[n].scales[index], sizeof(Vec3));
					frame.scales.push_back(s);
				}
				aseq.frames.push_back(frame);
			}
			animation.animations.insert({ name, aseq });
		}
		compileShader();
		shader.reflect(core, vertexShader, shader.vsConstantBuffers);
		shader.reflect(core, pixelShader, shader.psConstantBuffers);
		psos.createPSO(core, "AnimatedModel", vertexShader, pixelShader, VertexLayoutCache::getAnimatedLayout());
	}
	// add a shader manager
	void draw(Core* core, Matrix& w, Matrix& vp, AnimationInstance* instance)
	{
		psos.bind(core, "AnimatedModel");
		shader.vsConstantBuffers[0].update("W", &w);
		shader.vsConstantBuffers[0].update("VP", &vp);
		shader.vsConstantBuffers[0].update("bones", instance->matrices);

		shader.apply(core);
		for (int i = 0; i < meshes.size(); i++)
		{
			shader.updateTexturePS(core, "tex" , textures->heapOffset(textureIDs[i]));
			meshes[i].draw(core);
		}
	}
};


	int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow)
	{
		Window window;
		Core core;
		Timer timer; //need gamesengineeringbase.h deltatime
		
		StaticMesh staticMesh;
		window.create(1024, 1024, "My Window");
		core.init(window.hwnd, 1024, 1024);

		TextureManager textures;
		
		StaticMesh tree;
		tree.init(&core, "../Models/Trees/fir.gem", &textures);
		staticMesh.init(&core, "../Models/Models/APC_001.gem", &textures);

		AnimatedModel trex;
		trex.init(&core, "../Models/TRex/TRex.gem", & textures);

		float time = 0.0f;
		Matrix proj = Matrix::perspectiveProjMatrix(60, 1.0f, 100.0f, 0.1f);

		//testing Trex animations
		float distanceToTarget = 50.0f;   // pretend player is far away
		float trexHealth = 100.0f;

		AnimationController trexController;
		trexController.init(&trex.animation);
		trexController.names = AnimationNames::TRex();
	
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

			
			Vec3 from = Vec3(0, 10, -20); // camera position
			Matrix v = Matrix::lookAt(from, Vec3(0, 1, 0), Vec3(0, 1, 0));
			Matrix vp = proj * v;

			
			trexController.update(dt, distanceToTarget, trexHealth);
			Matrix trexW = Matrix::Translate(20,0,0) * Matrix::Scale(0.02f, 0.02f, 0.02f);              // position at 0,0,0 with scale 0.02
			trex.draw(&core, trexW, vp, &trexController.instance);

			Matrix apcW = Matrix::Translate(0, 0, 0) * Matrix::RotateY(M_PI / 2.0f) * Matrix::Scale(0.01f, 0.01f, 0.01f);
			staticMesh.draw(&core, apcW, vp);
			
			Matrix treeW = Matrix::Translate(-10, 0, 0) * Matrix::Scale(0.007f, 0.007f, 0.007f);
			tree.draw(&core, treeW, vp);

			core.finishFrame();

		
		}

		core.flushGraphicsQueue();
		textures.release();
		return 0;

	}



