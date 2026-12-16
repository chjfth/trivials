#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <ShlObj-winxp-patch.h> // Enable this to avoid VC2015 tagGPFIDL_FLAGS warning
#include <CommCtrl.h>
#include <ShellAPI.h>
#include <tchar.h>
#include <stdio.h>
#include <stdlib.h>
#include "resource.h"

#include "iversion.h"

#include <CHHI_vaDBG_is_vaDbgTs.h>
#include <msvc_extras.h>
#include <mswin/utils_env.h>
#include <mswin/utils_wingui.h>
#include <mswin/JULayout2.h>
#include <mswin/CxxWindowSubclass.h>
#include <StringHelper.h>
#include <fsapi.h>
  using namespace fsapi;
#include <makeTsdring.h>
#include <mswin/WinUser.itc.h>
//#include <mswin/CommCtrl.itc.h> // just test

#include "InterpretWM.h"
#include "StatusTip.h"

#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

HINSTANCE g_hinstExe;

#define DBG_FILENAME    _T("tSubclassDlgbox.dbg.txt")


#define SHOW_STATUS_TOOLTIP 1
#if SHOW_STATUS_TOOLTIP
// A tooltip below our box, tooltip showing message counts.
CStatusTip *gp_statustip;
#endif


//////// WM_xxx tracking code >>>>

int g_wndproc_nestlv = 0; // WM_xxx nested level
int g_wndproc_count = 0;
bool g_inside_getmessage = false;

const TCHAR* get_indents(int nestlv)
{
	static TCHAR s_indents[40];

	int i;
	for (i = 0; i<nestlv - 1 && i<ARRAYSIZE(s_indents) - 1; i++)
		s_indents[i] = ' ';

	s_indents[i] = '\0';
	return s_indents;
}

class WndProcNestCount
{
public:
	WndProcNestCount(int& msgcount, int& nestlv, 
		HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
		: 
		mr_msgcount(msgcount), mr_nestlv(nestlv), 
		m_hwnd(hwnd), m_msg(msg), m_wParam(wParam), m_lParam(lParam)
	{
		mr_msgcount++;
		m_nowcount = mr_msgcount;

		mr_nestlv++;

#if SHOW_STATUS_TOOLTIP
		gp_statustip->Inc_WndProc(MsgStart);
#endif
		DumpOne(true);
	}
	~WndProcNestCount()
	{
		DumpOne(false);
#if SHOW_STATUS_TOOLTIP
		gp_statustip->Inc_WndProc(MsgEnd);
#endif
		mr_nestlv--;
	}

private:
	void DumpOne(bool is_enter)
	{
		Sdring wm_interp;
		bool show_interp = false;
		if(is_enter)
		{
			wm_interp = InterpretWM(m_hwnd, m_msg, m_wParam, m_lParam);
			if(wm_interp.not_empty())
				show_interp = true;
		}

		vaDBG3(_T("<%c>[#%-4d]%s[*%d] %s %s %s%s"),
			g_inside_getmessage ? _T('i') : _T('o'), // <%c> : 'i/o': inside/outsiude GetMessage()
			m_nowcount, get_indents(mr_nestlv), mr_nestlv, // [#%d]%s[*%d]
			is_enter ? _T(">>> Enter") : _T("<<< Leave"), // %s : Enter or Leave
			ITCSnv(m_msg, itc::WM_xxx), // %s WM_xxx name and value
			show_interp?_T("| "):_T(""), show_interp?wm_interp.c_str():_T("") // %s%s
		);
	}
private:
	int& mr_msgcount;
	int& mr_nestlv;
	int m_nowcount;

	HWND m_hwnd;
	UINT m_msg;
	WPARAM m_wParam;
	LPARAM m_lParam;
};

//////// WM_xxx tracking code <<<<


class DlgboxPeeker : public CxxWindowSubclass
{
protected:
	virtual LRESULT SubWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) cxx11_override
	{
		//////// WM_xxx tracking code >>>>
		WndProcNestCount nestcount(g_wndproc_count, g_wndproc_nestlv, hwnd, uMsg, wParam, lParam);
		//////// WM_xxx tracking code <<<<

		LRESULT lret = DefSubclassProc(hwnd, uMsg, wParam, lParam);
		return lret;
	}
};


struct DlgPrivate_st
{
	int focus_param;
};


void Dlg_OnCommand(HWND hdlg, int id, HWND hwndCtl, UINT codeNotify) 
{
	DlgPrivate_st &prdata = *(DlgPrivate_st*)GetWindowLongPtr(hdlg, DWLP_USER);

	switch (id) 
	{{
	case IDC_BTN_TEST:
	{
		HFONT hfont = (HFONT)::SendMessage(hdlg, WM_GETFONT, 0, 0);

		// PostMessage(GetDlgItem(hdlg, IDC_EDIT_MLE), WM_KEYDOWN, VK_ESCAPE, 0); 
		// -- test code, would cause MLE to post WM_CLOSE to hdlg.

		break;
	}
	case IDOK:
	case IDCANCEL:
	{
		vaDbgTs(_T("========Dlg_OnCommand() calls EndDialog() strt."));
		EndDialog(hdlg, id);
		vaDbgTs(_T("========Dlg_OnCommand() calls EndDialog() done."));

		util_PostEndDialogMessage(hdlg);
		break;
	}
	}}
}

static void Dlg_EnableJULayout(HWND hdlg)
{
	JULayout *jul = JULayout::EnableJULayout(hdlg);

	jul->AnchorControl(0,0, 100,0, IDC_EDIT_SLE);
	jul->AnchorControl(0, 0, 100,100, IDC_EDIT_MLE);
	jul->AnchorControl(50,100, 50,100, IDC_BTN_TEST);

	// If you add more controls(IDC_xxx) to the dialog, adjust them here.
}

const TCHAR *helptext = 
	_T("Debug messages are dumped to debug channel, as well as file \"") DBG_FILENAME _T("\".\r\n")
	;
const TCHAR *paramhint = _T("\
Parameter hint:\r\n\
* Pass 1 to set default focus to single-line editbox.\r\n\
* Pass 2 to set default focus to multiline editbox.\r\n\
");

static void dump_hwnds(HWND hdlg)
{
	vaDbgTs(_T("HWNDs: ")
		_T("Dlgbox: 0x%X ")
		_T("Single-line-editbox: 0x%X ")
		_T("Multiline-editbox: 0x%X ")
		_T("Close-button: 0x%X")
		,
		hdlg,
		GetDlgItem(hdlg, IDC_EDIT_SLE),
		GetDlgItem(hdlg, IDC_EDIT_MLE),
		GetDlgItem(hdlg, IDC_BTN_TEST)
	);
}


/*
class DLGCODE_Peeker : public CxxWindowSubclass
{
protected:
	virtual LRESULT SubWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) cxx11_override
	{
		LRESULT lret = DefSubclassProc(hwnd, uMsg, wParam, lParam);
		UINT dlgcode = (UINT)lret;
		vaDbgTs(_T("Query WM_GETDLGCODE for hwnd(0x%X) returns 0x%X: %s"), 
			hwnd, dlgcode, ITCSnv(dlgcode, itc::DLGC_xxx));
		return lret;
	}
};
*/


BOOL Dlg_OnInitDialog(HWND hdlg, HWND hwndFocus, LPARAM lParam) 
{
	util_SetWindowIcon(hdlg, MAKEINTRESOURCE(IDI_WINMAIN));

	DlgPrivate_st &prdata = *(DlgPrivate_st*)lParam;
	SetWindowLongPtr(hdlg, DWLP_USER, (LONG_PTR)&prdata);

#if SHOW_STATUS_TOOLTIP
	gp_statustip->SetHwnd(hdlg);
#endif

	CxxWindowSubclass::ReCode_et err = CxxWindowSubclass::E_Fail;
	DlgboxPeeker *peeker = CxxWindowSubclass::FetchCxxobjFromHwnd<DlgboxPeeker>(
		hdlg, _T("sig_DlgboxPeeker"), TRUE, &err);

	dump_hwnds(hdlg);

	vaSetWindowText(hdlg, _T("tSubclassDlgbox v%d.%d.%d (hwnd=0x%X)"), 
		tSubclassDlgbox_VMAJOR, tSubclassDlgbox_VMINOR, tSubclassDlgbox_VPATCH,
		Ptr2Uint(hdlg));

	HWND hwndSle = GetDlgItem(hdlg, IDC_EDIT_SLE);
	vaSetWindowText(hwndSle, _T("hwnd=0x%X"), PtrToUint(hwndSle));

//	CxxWindowSubclass::FetchCxxobjFromHwnd<DLGCODE_Peeker>(hwndSle, _T("sig_DlgcodePeeker"), TRUE);


	const UINT uicFocusDefault = IDC_LBL_SLE;
	UINT uicFocus = uicFocusDefault;
	// -- Note: I deliberately set focus to a static control, avoiding set focus to a button,
	//    bcz, on visual-style Win7, a button having focus would produce LOTS of WM_TIMER
	//    messages to present glowing/shining effect. I do NOT want those redundant messages.

	if (prdata.focus_param == 1)
		uicFocus = IDC_EDIT_SLE;
	else if (prdata.focus_param == 2)
		uicFocus = IDC_EDIT_MLE;

	HWND hwndMle = GetDlgItem(hdlg, IDC_EDIT_MLE);
	if(uicFocus==uicFocusDefault)
	{
		vaSetWindowText(hwndMle, _T("%s\r\n%s\r\n(Hwnd=0x%X)"), 
			helptext, paramhint, Ptr2Uint(hwndMle));
	}
	else
	{
		vaSetDlgItemText(hdlg, IDC_EDIT_MLE, 
			_T("%s\r\nInitial focus has been set to %s.\r\n\r\n(Hwnd=0x%X)"), 
			helptext, 
			uicFocus==IDC_EDIT_SLE ? _T("single-line editbox") : _T("multiline editbox"),
			PtrToUint(hwndMle)
		);
	}


	Dlg_EnableJULayout(hdlg);

	SetFocus(uicFocus ? GetDlgItem(hdlg, uicFocus) : NULL);
	return FALSE; // FALSE to let Dlg-manager respect our SetFocus().
}

void Dlg_OnActivateApp(HWND hdlg, BOOL fActivate, DWORD dwThreadId)
{
//	DlgPrivate_st &prdata = *(DlgPrivate_st*)GetWindowLongPtr(hdlg, DWLP_USER);

#if SHOW_STATUS_TOOLTIP
	if (fActivate)
		gp_statustip->ShowTooltip();
	else
		gp_statustip->HideTooltip();
#endif
}


class DlgProcNestCount
{
public:
	DlgProcNestCount(int& msgcount, int& nestlv, UINT msg)
		: mr_msgcount(msgcount), mr_nestlv(nestlv), m_msg(msg)
	{
		mr_msgcount++;
		m_nowcount = mr_msgcount;

		m_wndproc_nestlv = g_wndproc_nestlv;

		mr_nestlv++;

#if SHOW_STATUS_TOOLTIP
		gp_statustip->Inc_DlgProc(MsgStart);
#endif

		DumpOne(true);
	}
	~DlgProcNestCount()
	{
		DumpOne(false);

#if SHOW_STATUS_TOOLTIP
		gp_statustip->Inc_DlgProc(MsgEnd);
#endif

		mr_nestlv--;
	}

private:
	void DumpOne(bool is_enter)
	{
		int dlg_nestlv = m_wndproc_nestlv;
		
		int diff_indents = m_wndproc_nestlv - mr_nestlv;
		
		vaDBG3(_T("<%c>%-7.7s%s{*%d} %s %s {#%d}"),
			g_inside_getmessage ? _T('i') : _T('o'), // <%c> : 'i/o': inside/outsiude GetMessage()
			sget_diff_msghint(diff_indents), get_indents(dlg_nestlv), dlg_nestlv, // %.7s%s{*%d}
			is_enter ? _T("--> enter") : _T("<-- leave"), // %s : Enter or Leave
			SdringGetLower(ITCSnv(m_msg, itc::WM_xxx)).c_str(), // %s WM_xxx name and value
			m_nowcount // {#%d}
			);
	}

	const TCHAR *sget_diff_msghint(int diff)
	{
		static TCHAR s_ret[20];
		if(diff==0)
			s_ret[0] = '\0';
		else
			snTprintf(s_ret, _T(" %+d"), diff);
		return s_ret;
	}

private:
	int& mr_msgcount;
	int& mr_nestlv;
	int m_nowcount;
	UINT m_msg;

	int m_wndproc_nestlv;
	int m_wndproc_count;

private:
//	static int s_diff_wndproc;
};
//
//int AutoNestDlg::s_diff_wndproc = 0;


INT_PTR WINAPI UserDlgProc(HWND hdlg, UINT uMsg, WPARAM wParam, LPARAM lParam) 
{
	static int s_dlgproc_count = 0;
	static int s_nestlv = 0;

	//////// WM_xxx tracking code >>>>
	DlgProcNestCount nestcount(s_dlgproc_count, s_nestlv, uMsg);
	//////// WM_xxx tracking code <<<<

	switch (uMsg) 
	{
		HANDLE_dlgMSG(hdlg, WM_INITDIALOG,    Dlg_OnInitDialog);
		HANDLE_dlgMSG(hdlg, WM_COMMAND,       Dlg_OnCommand);

		HANDLE_dlgMSG(hdlg, WM_ACTIVATEAPP,   Dlg_OnActivateApp);
	}
	return FALSE;
}


int WINAPI in_tWinMain(int argc, TCHAR *argv[], int nCmdShow)
{
	vaDbgTs_set_seq_width(5);

	vaDbgTs(_T("tSubclassDlgbox v%d.%d.%d"),
		tSubclassDlgbox_VMAJOR, tSubclassDlgbox_VMINOR, tSubclassDlgbox_VPATCH);

	for(int i=1; i<argc; i++)
	{
		vaDbgTs(_T("argv[%d] = %s"), i, argv[i]);
	}

#if SHOW_STATUS_TOOLTIP
	CStatusTip statustip;
	gp_statustip = &statustip;
#endif

	DlgPrivate_st dlgdata = { };
	if (argc > 1)
	{
		int n = _ttoi(argv[1]);
		if(n==1)
			dlgdata.focus_param = 1;
		if(n==2)
			dlgdata.focus_param = 2;
	}

	vaDbgTs(_T("========CreateDialogParam() strt."));

	HWND hdlgbox = CreateDialogParam(g_hinstExe, MAKEINTRESOURCE(IDD_WINMAIN), NULL, 
		UserDlgProc, (LPARAM)&dlgdata);

	vaDbgTs(_T("========CreateDialogParam() done."));

	if(!hdlgbox) {
		vaMsgBox(NULL, MB_OK| MB_ICONERROR, NULL, _T("Unexpect! Dialogbox creation error!"));
		return 4;
	}
	// Note: UserDlgProc() has been called many times inside CreateDialogParam() above.

	ShowWindow(hdlgbox, nCmdShow); // need this to make it visible

	const UINT WM_EndDlgbox = util_RegisterEndDialogMessage();

	//////// WM_xxx tracking code >>>>

	MSG msg = {};
	TCHAR szClassName[40] = {}; // window class name "Edit", "Button" etc
	HWND hwnd_mytop = hdlgbox;
	int countgm = 0;

	while (1)
	{
		countgm++;
#if SHOW_STATUS_TOOLTIP
		assert(countgm == gp_statustip->GetMessage_Starts()+1);
#endif

		vaDBG3(_T(">=> GetMessage(#%d)"), countgm);

		g_inside_getmessage = true;
		BOOL got_msg = GetMessage(&msg, NULL, 0, 0);
		g_inside_getmessage = false;

		// Check msg.hwnd's traits
		HWND hwnd_root = GetAncestor(msg.hwnd, GA_ROOT);
		const TCHAR *trait = _T("");
		if (msg.hwnd == hwnd_mytop)
			trait = _T("top");
		else if (hwnd_root == hwnd_mytop)
			trait = _T("child");
		else
		{
			// Other top-level window, it could be a class="MSCTFIME UI"
			trait = _T("other");
		}

		szClassName[0] = '\0';
		GetClassName(msg.hwnd, szClassName, ARRAYSIZE(szClassName));

		vaDBG3(_T("<=< GetMessage(#%d) Got %s (hwnd=0x%X, \"%s\") %s"),
			countgm,
			ITCSnv(msg.message, itc::WM_xxx),
			Ptr2Uint(msg.hwnd), szClassName, // (hwnd=0x%X, "%s")
			trait // %s
			);

#if SHOW_STATUS_TOOLTIP
		if (got_msg)
			gp_statustip->Inc_GetMessage(MsgStart);
#endif
		if (!got_msg) // we got a WM_QUIT
			break;

		// Check modeless dialog End-message. Must do it before IsDialogMessage().
		if (msg.message == WM_EndDlgbox)
		{
			bool is_end = util_IsEndDialog(hdlgbox);
			assert(is_end); // We only have one dlgbox, so must be it.
			
			vaDbgTs(_T("========See 'Mark_EndDialog' message for hdlgbox, call DestroyWindow()."));
			DestroyWindow(hdlgbox);

			vaDbgTs(_T("========Call PostQuitMessage() to end the loop."));
			PostQuitMessage(0);
		}

		// Relay window message to hdlgbox

//		vaDbgTs(_T("########IsDialogMessage() strt."));
		BOOL isdlgmsg = IsDialogMessage(hdlgbox, &msg);
//		vaDbgTs(_T("########IsDialogMessage() done. Return=%s"), isdlgmsg?_T("yes"):_T("no"));

		if(isdlgmsg)
		{
			; // nothing here
		}
		else
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

#if SHOW_STATUS_TOOLTIP
		assert(countgm == gp_statustip->GetMessage_Starts());
		gp_statustip->Inc_GetMessage(MsgEnd);
#endif
	}

	//////// WM_xxx tracking code <<<<

	return 0;
}

void my_vaDbg_output(vaDbg_level_et lvl, const TCHAR *dbgstr, void *ctx)
{
	// Dump to debug channel and write to file.

	OutputDebugString(dbgstr);

	filehandle_t fhlog = (filehandle_t)ctx;
	sdring<char> utf8s = makeAsdring_UTF8(dbgstr);
	file_write(fhlog, utf8s.c_str(), utf8s.rawlen());
}



int WINAPI _tWinMain(HINSTANCE hinstExe, HINSTANCE, PTSTR szParams, int nCmdShow)
{
	g_hinstExe = hinstExe;

	InitCommonControls(); // WinXP requires this, to work with Visual-style manifest

	int argc = __argc;
#ifdef UNICODE
	PTSTR* argv = (PTSTR*)CommandLineToArgvW(GetCommandLine(), &argc);
#else
	PTSTR* argv = (PTSTR*)__argv;
#endif

	filehandle_t fhlog = file_open(DBG_FILENAME, open_for_write, open_share_read);
	file_setsize(fhlog, 0);
	vaDbg_set_output(my_vaDbg_output, (void*)fhlog);

	////////  Wrap actual WinMain() in MemDust CRT memleak checking. ////////

	//_CrtSetBreakAlloc(70);

	MSVCRT_MemCheckStart(foo);

	int ret = in_tWinMain(argc, argv, nCmdShow);

	itc::itc_ReleaseAllMem();

	bool isleak = MSVCRT_MemCheckEnd_IsLeak(foo);
	if (isleak) {
		OutputDebugString(_T("Memleak in my C++ code!!!\n"));
		return 4;
	}
	else {
		OutputDebugString(_T("(No memleak.)\n"));
		return 0;
	}

}
