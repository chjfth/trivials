#pragma once

#include <windows.h>
#include <sdring.h>

Sdring InterpretWM(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
