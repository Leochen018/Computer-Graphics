#pragma once
#include <Windows.h>
#include <string>
class Window
{
public:
	HWND hwnd;
	HINSTANCE hinstance;
	int width, height;
	std::string name;
	bool keys[256] = {};
	int mousex = 0;
	int mousey = 0;
	bool mouseButtons[3] = {};

	int mouseDeltaX = 0;
	int mouseDeltaY = 0;
	bool isMouseLocked = false;

	void processMessages();

	void create(int window_width, int window_height, const std::string window_name);
	void updateMouse(int x, int y);
	void getMouseMovement(int& dx, int& dy);
	void lockMouse(bool locked);
};