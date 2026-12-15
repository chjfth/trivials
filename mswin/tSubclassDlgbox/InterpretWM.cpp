#include "InterpretWM.h"
#include <StringHelper.h>
#include <snTprintf.h>
#include <mswin/WinUser.itc.h>

static Sdring Cls_OnSysCommand(HWND hwnd, UINT cmd, int x, int y)
{
	Sdring sret(200);
	snTprintf(sret.getbuf(), sret.rawlen()+1,
		_T("hwnd=0x%X ")
		_T("%s") // SC_CLOSE etc
		,
		Ptr2Uint(hwnd),
		ITCS(cmd, itc::SC_xxx_syscmd)
	);
	return sret;
}
#define HANDLE_WM_SYSCOMMAND(hwnd, wParam, lParam, fn) \
    (fn)((hwnd), (UINT)(wParam), (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam))


static Sdring Cls_OnCommand(HWND hwnd, int idCtl, HWND hwndCtl, UINT codeNotify)
{
	Sdring sret(200);
	snTprintf(sret.getbuf(), sret.rawlen()+1,
		_T("hwnd=0x%X ")
		_T("fromUic=%d ")
		_T("fromHwnd=0x%X ")
		_T("codeNotify=%d(0x%X)")
		,
		Ptr2Uint(hwnd),
		idCtl,
		Ptr2Uint(hwndCtl),
		codeNotify, codeNotify
	);
	return sret;
}
#define HANDLE_WM_COMMAND(hwnd, wParam, lParam, fn) \
    (fn)((hwnd), (int)(LOWORD(wParam)), (HWND)(lParam), (UINT)HIWORD(wParam))


static Sdring Cls_OnKey(HWND hwnd, UINT vk, BOOL fDown, int cRepeat, UINT flags)
{
	Sdring sret(200);
	snTprintf(sret.getbuf(), sret.rawlen()+1,
		_T("hwnd=0x%X ")
		_T("%s") // vk
		,
		Ptr2Uint(hwnd),
		ITCS(vk, itc::VK_xxx)
	);
	return sret;
}
#define HANDLE_WM_KEYDOWN(hwnd, wParam, lParam, fn) \
    (fn)((hwnd), (UINT)(wParam), TRUE, (int)(short)LOWORD(lParam), (UINT)HIWORD(lParam))
#define HANDLE_WM_KEYUP(hwnd, wParam, lParam, fn) \
    (fn)((hwnd), (UINT)(wParam), FALSE, (int)(short)LOWORD(lParam), (UINT)HIWORD(lParam))


/* UINT Cls_OnNCHitTest(HWND hwnd, int x, int y) */
//#define HANDLE_WM_NCHITTEST(hwnd, wParam, lParam, fn) \
//    (LRESULT)(DWORD)(UINT)(fn)((hwnd), (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam))


static Sdring Cls_OnNCLButtonDown(HWND hwnd, BOOL fDoubleClick, int x, int y, UINT codeHitTest)
{
	Sdring sret(200);
	snTprintf(sret.getbuf(), sret.rawlen()+1,
		_T("hwnd=0x%X ")
		_T("screen[x=%d, y=%d] ")
		_T("%s") // hit-test value, HTCAPTION etc
		,
		Ptr2Uint(hwnd),
		x, y,
		ITCS(codeHitTest, itc::HTxxx_HitTest)
	);
	return sret;
}
#define HANDLE_WM_NCLBUTTONDOWN(hwnd, wParam, lParam, fn) \
    (fn)((hwnd), FALSE, (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam), (UINT)(wParam))


static Sdring Cls_OnNCMouseMove(HWND hwnd, int x, int y, UINT codeHitTest)
{
	Sdring sret(200);
	snTprintf(sret.getbuf(), sret.rawlen()+1,
		_T("hwnd=0x%X ")
		_T("screen[x=%d, y=%d] ")
		_T("%s") // hit-test value, HTCAPTION etc
		,
		Ptr2Uint(hwnd),
		x, y,
		ITCS(codeHitTest, itc::HTxxx_HitTest)
	);
	return sret;
}
#define HANDLE_WM_NCMOUSEMOVE(hwnd, wParam, lParam, fn) \
    (fn)((hwnd), (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam), (UINT)(wParam))


static Sdring Cls_OnMouseMove(HWND hwnd, int x, int y, UINT keyFlags)
{
	Sdring sret(200);
	snTprintf(sret.getbuf(), sret.rawlen()+1,
		_T("hwnd=0x%X ")
		_T("cliarea[x=%d, y=%d] ")
		,
		Ptr2Uint(hwnd),
		x, y
	);
	return sret;
}
#define HANDLE_WM_MOUSEMOVE(hwnd, wParam, lParam, fn) \
    (fn)((hwnd), (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam), (UINT)(wParam))


//////////////////////////////////////////////////////////////////////////

#define INTERP_MSG(message, fn) \
	case(message): return HANDLE_##message((hwnd), (wParam), (lParam), fn);

Sdring InterpretWM(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg)
	{
		INTERP_MSG(WM_SYSCOMMAND, Cls_OnSysCommand);
		INTERP_MSG(WM_COMMAND, Cls_OnCommand);
		INTERP_MSG(WM_KEYDOWN, Cls_OnKey);
		INTERP_MSG(WM_KEYUP, Cls_OnKey);
		INTERP_MSG(WM_NCLBUTTONDOWN, Cls_OnNCLButtonDown);
		INTERP_MSG(WM_NCMOUSEMOVE, Cls_OnNCMouseMove);
		INTERP_MSG(WM_MOUSEMOVE, Cls_OnMouseMove);
	}

	return nullptr;
}