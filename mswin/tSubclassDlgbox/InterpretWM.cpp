#include "InterpretWM.h"
#include <StringHelper.h>
#include <snTprintf.h>
#include <mswin/WinUser.itc.h>

Sdring interp_WM_SYSCOMMAND(HWND hwnd, UINT cmd, int x, int y)
{
	Sdring buf(200);
	snTprintf(buf.getbuf(), buf.rawlen()+1,
		_T("hwnd=0x%X ")
		_T("%s") // SC_CLOSE etc
		,
		Ptr2Uint(hwnd),
		ITCS(cmd, itc::SC_xxx_syscmd)
	);
	return buf;
}
#define HANDLE_WM_SYSCOMMAND(hwnd, wParam, lParam, fn) \
    (fn)((hwnd), (UINT)(wParam), (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam))



#define INTERP_MSG(message) \
	case(message): return HANDLE_##message((hwnd), (wParam), (lParam), interp_##message);

Sdring InterpretWM(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg)
	{
		INTERP_MSG(WM_SYSCOMMAND)
	}

	return nullptr;
}