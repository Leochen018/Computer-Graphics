#include "Window.h"
#define WINDOW_GET_X_LPARAM( lp ) (( int )( short ) LOWORD( lp ))
#define WINDOW_GET_Y_LPARAM( lp ) (( int )( short ) HIWORD( lp ))


Window* window;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_DESTROY:
	{
		PostQuitMessage(0);
		exit(0);
		return 0;
	}
	case WM_CLOSE:
	{
		PostQuitMessage(0);
		exit(0);
		return 0;
	}

	case WM_KEYDOWN:
	{
		window->keys[(unsigned int)wParam] = true;
		return 0;
	}
	case WM_KEYUP:
	{
		window->keys[(unsigned int)wParam] = false;
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
		window->mouseButtons[0] = true;
		if (!window->isMouseLocked) window->lockMouse(true);
		return 0;
	}
	case WM_LBUTTONUP:
	{
		window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
		window->mouseButtons[0] = false;
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
		return 0;
	}
	case WM_INPUT:
	{
		RAWINPUT raw;
		UINT size = sizeof(RAWINPUT);
		if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) != (UINT)-1)
		{
			if (raw.header.dwType == RIM_TYPEMOUSE &&
				!(raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE))   // ignore tablets / remote desktop
			{
				
				window->mouseDeltaX += raw.data.mouse.lLastX;   // += because several can arrive per frame
				window->mouseDeltaY += raw.data.mouse.lLastY;
				
			}
		}

		return DefWindowProc(hwnd, msg, wParam, lParam); // Windows requries this for WM_INPUT

	}
	case WM_KILLFOCUS:   // alt-tab: release the mouse and clear keys
	{
		window->lockMouse(false);
		memset(window->keys, 0, sizeof(window->keys));
		return 0;
	}
	default:
	{
		return DefWindowProc(hwnd, msg, wParam, lParam);
	}
	}
}

void Window::create(int window_width, int window_height, const std::string window_name)
{
	WNDCLASSEX wc;
	hinstance = GetModuleHandle(NULL);
	name = window_name;
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	wc.lpfnWndProc = WndProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = hinstance;
	wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);
	wc.hIconSm = wc.hIcon;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszMenuName = NULL;
	std::wstring wname = std::wstring(name.begin(), name.end());
	wc.lpszClassName = wname.c_str();
	wc.cbSize = sizeof(WNDCLASSEX);
	RegisterClassEx(&wc);

	width = window_width;
	height = window_height;
	DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;

	hwnd = CreateWindowEx(WS_EX_APPWINDOW, wname.c_str(), wname.c_str(), style, 0,0, width, height, NULL, NULL, hinstance, this);
	window = this;

	RAWINPUTDEVICE rid;
	rid.usUsagePage = 0x01;   // desktop controls
	rid.usUsage = 0x02;       // mouse
	rid.dwFlags = 0;
	rid.hwndTarget = hwnd;
	RegisterRawInputDevices(&rid, 1, sizeof(rid));

	lockMouse(true);
}

void Window::processMessages() {
	MSG msg;
	ZeroMemory(&msg, sizeof(MSG));
	while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}
void Window::updateMouse(int x, int y)
{
	mousex = x;
	mousey = y;
}
void Window::getMouseMovement(int& dx, int& dy)
{
	dx = mouseDeltaX;
	dy = mouseDeltaY;
	mouseDeltaX = 0;
	mouseDeltaY = 0;
}
void Window::lockMouse(bool locked)
{
	isMouseLocked = locked;
	if (isMouseLocked)
	{
		RECT r;
		GetClientRect(hwnd, &r);
		MapWindowPoints(hwnd, nullptr, (POINT*)&r, 2);
		ClipCursor(&r);
		while (ShowCursor(FALSE) >= 0);
	}
	else
	{
		ClipCursor(nullptr);
		while (ShowCursor(TRUE) < 0);
	}
}