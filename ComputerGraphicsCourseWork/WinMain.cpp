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
#include "Physics.h"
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
			shader->updateTexturePS(core, "tex" , materialOffsets[i]);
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
		ShaderManager shaders; 
		
		StaticMesh tree;
		tree.init(&core, "../Models/Trees/willow.gem", &textures,&shaders);
		staticMesh.init(&core, "../Models/Models/APC_001.gem", &textures,&shaders);
		Matrix apcW = Matrix::Translate(8, 0, 0) * Matrix::RotateY((float)M_PI / 2.0f) * Matrix::Scale(0.01f, 0.01f, 0.01f);
		Matrix treeW = Matrix::Translate(-8, 0, 0) * Matrix::Scale(0.007f, 0.007f, 0.007f);
		AnimatedModel trex;
		trex.init(&core, "../Models/TRex/TRex.gem", &textures, &shaders);
		Vec3 trexPos(0.0f, 0.0f, 0.0f);   // where the TRex stands
		float trexAngle = 0.0f;               // which way the Trex faces 
		const float trexWalkSpeed = 2.0f;  
		const float trexRunSpeed = 8.0f;   
		const float trexTurnSpeed = 2.5f;  
		const float trexStopDistance = 4.0f;

		float time = 0.0f;
		Matrix proj = Matrix::perspectiveProjMatrix(60, 1.0f, 100.0f, 0.1f);

		float trexHealth = 100.0f;

		AnimationController trexController;
		trexController.init(&trex.animation);
		trexController.names = AnimationNames::TRex();


		// Player and Camera state
		PlayerBody player;
		player.position = Vec3(0.0f, 0.0f, -24.0f);
		float eyeHeight = 2.0f;
		float yaw = 0.0f;                     // in radians, 0 = looking down +Z
		float pitch = -0.3f;                  // looking down
		const float mouseSensitivity = 0.0025f;   // radians per mouse count
		const float pitchLimit = 1.55f;           // stops the camera flipping over

		PhysicsWorld physics;
		physics.addBox(AABB::transformed(staticMesh.boundsMin, staticMesh.boundsMax, apcW)); //apc collisionbox
		AABB trunk;
		trunk.min = Vec3(-8.5f, 0.0f, -0.5f);
		trunk.max = Vec3(-7.5f, 6.0f, 0.5f);
		physics.addBox(trunk);

		timer.reset();
	
		while (true)
		{
			float dt = timer.dt();

			if (dt > 0.1f)
			{
				dt = 0.1f;
			}
			time += dt;
			core.beginFrame();
			window.processMessages();

			if (window.keys[VK_ESCAPE] == 1)
			{
				break;
			}
			core.beginRenderPass();

			
			// 1) mouse -> yaw / pitch
			int dx, dy;
			window.getMouseMovement(dx,dy);
			if (window.isMouseLocked)
			{
				yaw += dx * mouseSensitivity;   // mouse right -> turn right
				pitch -= dy * mouseSensitivity;   // mouse up (dy < 0) -> look up
				if (pitch > pitchLimit)
				{
					pitch = pitchLimit;
				}
				if (pitch < -pitchLimit)
				{
					pitch = -pitchLimit;
				}
			}
			// 2) yaw / pitch->look direction
			Vec3 lookDirection(sinf(yaw) * cosf(pitch),sinf(pitch),cosf(yaw) * cosf(pitch));

			// 3) movement directions on the ground (pitch ignored, so looking down doesn't slow you)
			Vec3 forward(sinf(yaw), 0.0f, cosf(yaw));
			Vec3 right(cosf(yaw), 0.0f, -sinf(yaw));   // = up x forward



			// 4) keys -> wish direction
			Vec3 moveDirection(0, 0, 0);
			if (window.keys['W'])
			{
				moveDirection = moveDirection + forward;
			}
			if (window.keys['S'])
			{
				moveDirection = moveDirection - forward;
			}
			if (window.keys['D'])
			{
				moveDirection = moveDirection + right;
			}
			if (window.keys['A'])
			{
				moveDirection = moveDirection - right;
			}
			moveDirection = moveDirection.Normalize();

			float speed = window.keys[VK_SHIFT] ? 12.0f : 6.0f;


			// move 
			physics.move(player, moveDirection, speed, window.keys[VK_SPACE], dt);
			Vec3 playerPos = player.position;
			// distance from Trex to player for the trex animation
			Vec3 toPlayer = playerPos - trexPos;
			toPlayer.y = 0.0f;
			float distanceToTarget = toPlayer.Length();

			// camera
			Vec3 cameraPos = playerPos + Vec3(0.0f, eyeHeight, 0.0f);
			Matrix v = Matrix::lookAt(cameraPos, cameraPos + lookDirection, Vec3(0, 1, 0));

			Matrix vp = proj * v;

			
			trexController.update(dt, distanceToTarget, trexHealth);
			AnimState trexState = trexController.state;

			if ((trexState == AnimState::Walk || trexState == AnimState::Run ||
				trexState == AnimState::Roar || trexState == AnimState::Attack) && 
				distanceToTarget > 0.01f)
			{
				float targetAngle = atan2f(toPlayer.x, toPlayer.z);   // the angle that points at the player
				float diff = targetAngle - trexAngle; // how far the trex has to turn
				//
				while (diff > (float)M_PI)
				{
					diff -= 2.0f * (float)M_PI;
				}
				while (diff < -(float)M_PI)
				{
					diff += 2.0f * (float)M_PI;
				}

				float maxTurn = trexTurnSpeed * dt;
				if (diff > maxTurn)
				{
					diff = maxTurn;
				}
				if (diff < -maxTurn)
				{
					diff = -maxTurn;
				}
				trexAngle += diff;

			}
			float trexSpeed = 0.0f;
			if (trexState == AnimState::Walk)
			{
				trexSpeed = trexWalkSpeed;
			}
			if (trexState == AnimState::Run)
			{
				trexSpeed = trexRunSpeed;
			}
			if (distanceToTarget > trexStopDistance)
			{
				Vec3 trexForward(sinf(trexAngle), 0.0f, cosf(trexAngle));
				trexPos = trexPos + trexForward * (trexSpeed * dt);
			}
			const float trexModelOffset = (float)M_PI;
			Matrix trexW = Matrix::Translate(trexPos.x, trexPos.y, trexPos.z) * Matrix::RotateY(trexAngle + trexModelOffset)* Matrix::Scale(0.02f, 0.02f, 0.02f);              // position at 0,0,0 with scale 0.02
			trex.draw(&core, trexW, vp, &trexController.instance);

			staticMesh.draw(&core, apcW, vp);
			
			tree.draw(&core, treeW, vp);

			core.finishFrame();

		
		}

		core.flushGraphicsQueue();
		textures.release();
		shaders.release();
		return 0;

	}



