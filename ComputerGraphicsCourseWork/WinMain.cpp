#define _USE_MATH_DEFINES
#include "Window.h"
#include "Core.h"
#include "Math.h"
#include <fstream >
#include <sstream >
#include "Mesh.h"
#include "Timer.h"

extern "C" {
	_declspec (dllexport) DWORD NvOptimusEnablement = 0x00000001;
}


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
		staticMesh.init(&core, "../Models/Models/machine_gun_003.gem");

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

			
			Matrix modelW = Matrix::Translate(0, 0, 0)* Matrix::Scale(0.1f,0.1f,0.1f);   // position * scale
			staticMesh.draw(&core, modelW, vp);

			core.finishFrame();

		
		}
		core.flushGraphicsQueue();
		return 0;

	}



