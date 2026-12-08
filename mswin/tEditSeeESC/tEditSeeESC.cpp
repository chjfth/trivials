#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <ShlObj-winxp-patch.h> // Enable this to avoid VC2015 tagGPFIDL_FLAGS warning
#include <CommCtrl.h>
#include <tchar.h>
#include <stdio.h>
#include "resource.h"

#include "iversion.h"

// For use in chj git-repo dir-tree
#define CHHI_ALL_IMPL

#include <CHHI_vaDBG_is_vaDbgTs.h>
#include <mswin/utils_env.h>
#include <mswin/utils_wingui.h>
#include <mswin/JULayout2.h>

#include <CxxWindowSubclass.h>
#include <mswin/WinUser.itc.h>


#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")


HINSTANCE g_hinstExe;

struct DlgPrivate_st
{
	const TCHAR *mystr;
	int clicks;
};


class EditBoxPeeker : public CxxWindowSubclass
{
protected:
	virtual LRESULT SubWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) cxx11_override
	{
		// ... do some pre-processing ...

		if (uMsg == WM_KEYDOWN)
		{
			vaDBG(_T("Editbox see WM_KEYDOWN, VK=%s"), ITCSvn(wParam, itc::VK_xxx));
		}

		LRESULT lret = DefSubclassProc(hwnd, uMsg, wParam, lParam);

		// ... do some post-processing ...

		return lret;
	}
};


void Dlg_OnCommand(HWND hdlg, int id, HWND hwndCtl, UINT codeNotify) 
{
	DlgPrivate_st &prdata = *(DlgPrivate_st*)GetWindowLongPtr(hdlg, DWLP_USER);
	TCHAR textbuf[200];

	switch (id) 
	{{
	case IDC_BUTTON1:
	{
		++(prdata.clicks);
		_sntprintf_s(textbuf, _TRUNCATE, _T("Clicks: %d"), prdata.clicks);
		SetDlgItemText(hdlg, IDC_EDIT_LOGMSG, textbuf);

		InvalidateRect(GetDlgItem(hdlg, IDC_LABEL1), NULL, TRUE);
		break;
	}
	case IDOK:
	case IDCANCEL:
	{
		int ans = vaMsgBox(hdlg, MB_ICONQUESTION|MB_YESNO, NULL, _T("Do you want to quit?"));
		if(ans==IDYES)
			EndDialog(hdlg, id);
		
		break;
	}
	}}
}

static void Dlg_EnableJULayout(HWND hdlg)
{
	JULayout *jul = JULayout::EnableJULayout(hdlg);

	jul->AnchorControl(0,0, 100,0, IDC_LABEL1);
	jul->AnchorControl(0,0, 100,100, IDC_EDIT_LOGMSG);
	jul->AnchorControl(50,100, 50,100, IDC_BUTTON1);

	// If you add more controls(IDC_xxx) to the dialog, adjust them here.
}


BOOL Dlg_OnInitDialog(HWND hdlg, HWND hwndFocus, LPARAM lParam) 
{
	SNDMSG(hdlg, WM_SETICON, TRUE, (LPARAM)LoadIcon(GetWindowInstance(hdlg), MAKEINTRESOURCE(IDI_WINMAIN)));

	DlgPrivate_st &prdata = *(DlgPrivate_st*)lParam;
	SetWindowLongPtr(hdlg, DWLP_USER, (LONG_PTR)&prdata);
	
	TCHAR textbuf[200];
	_sntprintf_s(textbuf, _TRUNCATE, _T("version: %d.%d.%d"), 
		tEditSeeESC_VMAJOR, tEditSeeESC_VMINOR, tEditSeeESC_VPATCH);
	SetDlgItemText(hdlg, IDC_LABEL1, textbuf);
	
	SetDlgItemText(hdlg, IDC_EDIT_LOGMSG, prdata.mystr);

	Dlg_EnableJULayout(hdlg);

	HWND heditbox = GetDlgItem(hdlg, IDC_EDIT_LOGMSG);

	CxxWindowSubclass::ReCode_et err = CxxWindowSubclass::E_Fail;
	EditBoxPeeker *peeker = CxxWindowSubclass::FetchCxxobjFromHwnd<EditBoxPeeker>(
		heditbox, _T("sig_EditboxPeeker"), TRUE, &err);
	assert(!err);

	SetFocus(GetDlgItem(hdlg, IDC_BUTTON1));
	return FALSE; // FALSE to let Dlg-manager respect our SetFocus().
}

INT_PTR WINAPI UserDlgProc(HWND hdlg, UINT uMsg, WPARAM wParam, LPARAM lParam) 
{
	switch (uMsg) 
	{
		HANDLE_dlgMSG(hdlg, WM_INITDIALOG,    Dlg_OnInitDialog);
		HANDLE_dlgMSG(hdlg, WM_COMMAND,       Dlg_OnCommand);
	}
	return FALSE;
}


int WINAPI _tWinMain(HINSTANCE hinstExe, HINSTANCE, PTSTR szParams, int) 
{
	g_hinstExe = hinstExe;

	InitCommonControls(); // WinXP requires this, to work with Visual-style manifest

	const TCHAR *szfullcmdline = GetCommandLine();
	vaDbgTs(_T("GetCommandLine() = %s"), szfullcmdline);

	DlgPrivate_st dlgdata = { 
		_T("Press some keys on this editbox, and debug channel will show WM_KEYDOWN activity.\r\n\r\n")
		_T("Notice whether subclass-code can capture ESC key.") 
	};
	
	DialogBoxParam(hinstExe, MAKEINTRESOURCE(IDD_WINMAIN), NULL, UserDlgProc, (LPARAM)&dlgdata);

	return 0;
}
