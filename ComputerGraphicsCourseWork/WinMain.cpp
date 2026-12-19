#define _USE_MATH_DEFINES
#include "Window.h"
#include "Core.h"
#include "Math.h"
#include <fstream >
#include <sstream >
#include "Mesh.h"
#include "Timer.h"
#include "Trex.h"
#include "GEMLoader.h"
#include "Texture.h"
#include "Physics.h"
//do animation controller- good marks
// do texture manager

extern "C" {
	_declspec (dllexport) DWORD NvOptimusEnablement = 0x00000001;
}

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
		StaticMesh grass;
		grass.init(&core, "../Models/Models/grass_003.gem", &textures, &shaders);
		StaticMesh flower;
		flower.init(&core, "../Models/Trees/flower1.gem", &textures, &shaders);
		TRex trex;
		trex.init(&core, &textures, &shaders);

		staticMesh.init(&core, "../Models/Models/APC_001.gem", &textures,&shaders);
		Matrix apcW = Matrix::Translate(8, 0, 0) * Matrix::RotateY((float)M_PI / 2.0f) * Matrix::Scale(0.01f, 0.01f, 0.01f);
		Matrix treeW = Matrix::Translate(-8, 0, 0) * Matrix::Scale(0.007f, 0.007f, 0.007f);

		Skybox sky;
		sky.init(&core, &shaders, "../Models/Sky/");
		Ground ground;
		ground.init(&core, &textures, &shaders, "../Models/Ground/", 1000.0f, 200.0f);
		
		float time = 0.0f;
		Matrix proj = Matrix::perspectiveProjMatrix(60, 1.0f, 1000.0f, 0.1f);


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

		Vec3 grassSpots[] = {
		Vec3(-3, 0, -17), Vec3(2, 0, -14), Vec3(-6, 0, -10), Vec3(4, 0, -8),
		Vec3(-2, 0, -5),  Vec3(14, 0, -9), Vec3(-12, 0, 4),  Vec3(3, 0, 9)
		};
		Vec3 flowerSpots[] = {
		Vec3(-1, 0, -20), Vec3(1.5f, 0, -19), Vec3(-5, 0, -14), Vec3(6, 0, -12)
		};

		std::vector<Matrix> grassW;
		for (int i = 0; i < 8; i++)
		{
			grassW.push_back(Matrix::Translate(grassSpots[i]) * Matrix::RotateY(i * 2.0f) * Matrix::Scale(0.01f, 0.01f, 0.01f));
		}
		std::vector<Matrix> flowerW;
		for (int i = 0; i < 4; i++)
		{
			flowerW.push_back(Matrix::Translate(flowerSpots[i]) * Matrix::RotateY(i * 2.0f) * Matrix::Scale(0.01f, 0.01f, 0.01f));
		}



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

			
			//mouse = yaw / pitch
			int dx, dy;
			window.getMouseMovement(dx,dy);
			if (window.isMouseLocked)
			{
				yaw += dx * mouseSensitivity;   // mouse right = turn right
				pitch -= dy * mouseSensitivity;   // mouse up (dy < 0) = look up
				if (pitch > pitchLimit)
				{
					pitch = pitchLimit;
				}
				if (pitch < -pitchLimit)
				{
					pitch = -pitchLimit;
				}
			}
			//yaw / pitch->look direction
			Vec3 lookDirection(sinf(yaw) * cosf(pitch),sinf(pitch),cosf(yaw) * cosf(pitch));

			// movement directions on the ground (pitch ignored, so looking down doesn't slow you)
			Vec3 forward(sinf(yaw), 0.0f, cosf(yaw));
			Vec3 right(cosf(yaw), 0.0f, -sinf(yaw));   // = up x forward



			//keys -> direction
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

			float speed;
			if (window.keys[VK_SHIFT])
			{
				speed = 12.0f;
			}
			else
			{
				speed = 6.0f;
			}


			// move 
			physics.move(player, moveDirection, speed, window.keys[VK_SPACE], dt);
			trex.collidePlayer(physics, player);
			Vec3 playerPos = player.position;

			// camera
			Vec3 cameraPos = playerPos + Vec3(0.0f, eyeHeight, 0.0f);
			Matrix v = Matrix::lookAt(cameraPos, cameraPos + lookDirection, Vec3(0, 1, 0));
			Matrix vp = proj * v;

			trex.update(dt,playerPos);
			//draw
			Matrix skyW = Matrix::Translate(cameraPos) * Matrix::Scale(500.0f);
			ground.draw(&core, vp,cameraPos);
			for (Matrix& w : grassW)
			{
				grass.draw(&core, w, vp);
			}
			for (Matrix& w : flowerW)
			{
				flower.draw(&core, w, vp);
			}
			trex.draw(&core, vp);
			staticMesh.draw(&core, apcW, vp);
			tree.draw(&core, treeW, vp);
			sky.draw(&core, skyW, vp);

			core.finishFrame();

		
		}

		core.flushGraphicsQueue();
		textures.release();
		shaders.release();
		sky.release();
		return 0;

	}



