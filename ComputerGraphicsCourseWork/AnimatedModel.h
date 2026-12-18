#pragma once
#include "Mesh.h"           // Mesh, ANIMATED_VERTEX, VertexLayoutCache, Shader, PSOManager
#include "Texture.h"        // TextureManager
#include "Animation.h" 
#include "GEMLoader.h"
#include <vector>
#include <string>


class AnimatedModel
{
public:
	std::vector <Mesh> meshes;
	Animation animation;
	PSOManager psos;
	Shader* shader = nullptr;

	std::vector<unsigned int> textureIDs;
	std::vector<unsigned int> materialOffsets;
	TextureManager* textures;



	void listAnimationNames(const GEMLoader::GEMAnimation& gemanimation)
	{
		for (int i = 0; i < gemanimation.animations.size(); i++)
		{
			//std::cout << gemanimation.animations[i].name << std::endl;
			OutputDebugStringA((gemanimation.animations[i].name + "\n").c_str());
		}
	}

	void init(Core* core, std::string filename, TextureManager* _textures, ShaderManager* shaders)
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
			std::string nh = gemmeshes[i].material.find("nh").getValue();
			unsigned int albedoID = textures->load(core, TextureManager::texturePath(filename, albedo), true);   // sRGB colour
			unsigned int normalID = textures->load(core, TextureManager::texturePath(filename, nh), false); //linear data
			textureIDs.push_back(albedoID);


			int first = textures->find(albedoID)->createSRV(core);   // t0
			textures->find(normalID)->createSRV(core);
			materialOffsets.push_back(first);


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
		shader = shaders->load(core, "Animated", "animated_vertex_shader.txt", "pixel_shader.txt");
		psos.createPSO(core, "AnimatedModel", shader->vertexShader, shader->pixelShader, VertexLayoutCache::getAnimatedLayout());
	}
	// add a shader manager
	void draw(Core* core, Matrix& w, Matrix& vp, AnimationInstance* instance)
	{
		psos.bind(core, "AnimatedModel");
		shader->vsConstantBuffers[0].update("W", &w);
		shader->vsConstantBuffers[0].update("VP", &vp);
		shader->vsConstantBuffers[0].update("bones", instance->matrices);

		shader->apply(core);
		for (int i = 0; i < meshes.size(); i++)
		{
			shader->updateTexturePS(core, "tex", materialOffsets[i]);
			meshes[i].draw(core);
		}
	}
};
