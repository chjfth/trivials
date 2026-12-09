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
#include <CHHI_DEBUG.h>

#include <CHHI_vaDBG_is_vaDbgTs.h>
#include <mswin/utils_env.h>
#include <mswin/utils_wingui.h>
#include <mswin/JULayout2.h>

#include <CxxWindowSubclass.h>
#include <mswin/WinUser.itc.h>


#pragma comment(linker,"/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")


#define  vaDBG_MAX_LEVEL       tEditSeeESC_DEBUG
#include <CHHI_vaDBG_enter.h>  // obscure some vaDBG functions

HINSTANCE g_hinstExe;

UINT g_msg_ESC_INCREASE;
enum { INC_EDITBOX1=1, INC_EDITBOX2=2 }; // as wParam

class EditBoxPeeker : public CxxWindowSubclass
{
public:
	EditBoxPeeker()
	{
		m_isWantEsc = false;
	}

public:
	bool m_isWantEsc;

protected:
	virtual LRESULT SubWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) cxx11_override
	{
		UINT edstyle = GetWindowStyle(hwnd);
		BOOL is_multiline = (edstyle & ES_MULTILINE);
		UINT vkcode = (UINT)wParam;

		// ... do some pre-processing ...

		if (uMsg == WM_GETDLGCODE)
		{
			UINT dueto_wm = lParam ? ((MSG*)lParam)->message : 0;
			// -- If not-zero, lParam->message is the triggering keyboard message ,
			//    for this WM_GETDLGCODE, which can be WM_KEYDOWN or WM_CHAR.

			if(dueto_wm==0)
			{
				vaDBG2(_T("Editbox(0x%X)%c see pure-query WM_GETDLGCODE."), 
					PtrToUint(hwnd), is_multiline?'M':'S');
			}
			else if(dueto_wm==WM_KEYDOWN)
			{
				vaDBG2(_T("Editbox(0x%X)%c see WM_GETDLGCODE due to WM_KEYDOWN, VK=%s"),
					PtrToUint(hwnd), is_multiline?'M':'S',
					ITCSnv(vkcode, itc::VK_xxx));
			}
			else if(dueto_wm==WM_CHAR)
			{
				vaDBG2(_T("Editbox(0x%X)%c see WM_GETDLGCODE due to WM_CHAR, charcode=%d(0x%X)'%c'"),
					PtrToUint(hwnd), is_multiline?'M':'S',
					wParam, wParam, // charcode
					wParam // '%c'
					);
			}
			else
			{
				vaDBG2(_T("PANIC! Editbox(0x%X)%c see WM_GETDLGCODE due to %s"),
					PtrToUint(hwnd), is_multiline?'M':'S',
					ITCSnv(dueto_wm, itc::WM_xxx));
			}
		}
		else if (uMsg == WM_KEYDOWN)
		{
			vaDBG1(_T("Editbox(0x%X)%c see WM_KEYDOWN, VK=%s"), 
				PtrToUint(hwnd), is_multiline?'M':'S',
				ITCSvn(vkcode, itc::VK_xxx));

			if (vkcode == VK_ESCAPE)
			{
				HWND hwndDlg = GetParent(hwnd);
				::PostMessage(hwndDlg, g_msg_ESC_INCREASE, 
					is_multiline ? INC_EDITBOX2 : INC_EDITBOX1,
					0);
			}
		}
		else if (uMsg == WM_CHAR)
		{
			if(vkcode==VK_ESCAPE)
			{ 
				// Do not pass down this to DefSubclassProc(),
				// otherwise, single-line editbox's stock WndProc() will 
				// see this as "bad CHAR", and a ding sound will alert.
				return 0; 
			}
		}

		LRESULT lret = DefSubclassProc(hwnd, uMsg, wParam, lParam);

		// ... do some post-processing ...

		if (uMsg == WM_GETDLGCODE)
		{
			UINT dlgc = (UINT)lret;
			vaDBG2(_T("DefSubclassProc() responds WM_GETDLGCODE with DLGC=0x%X : %s"), 
				dlgc, ITCSvn(dlgc, itc::DLGC_xxx));

			if(m_isWantEsc && vkcode==VK_ESCAPE)
			{ 
				if((dlgc & DLGC_WANTALLKEYS)==0)
				{
					lret |= DLGC_WANTALLKEYS; // enable for single-line editbox

					vaDBG1(_T("tEditSeeESC: Append DLGC_WANTALLKEYS(0x%X) by GUI user request. Final DLGC=0x%X."), 
						DLGC_WANTALLKEYS, lret);
				}
			}
		}

		return lret;
	}
};

struct DlgPrivate_st
{
	EditBoxPeeker *pkedit1;

	int edit1_esc_count;
	int edit2_esc_count;
};


void Dlg_OnCommand(HWND hdlg, int id, HWND hwndCtl, UINT codeNotify) 
{
	DlgPrivate_st &prdata = *(DlgPrivate_st*)GetWindowLongPtr(hdlg, DWLP_USER);

	switch (id) 
	{{
	case IDC_CKB_CaptureESC:
	{
		UINT ck = IsDlgButtonChecked(hdlg, IDC_CKB_CaptureESC);
		prdata.pkedit1->m_isWantEsc = (ck ? true : false);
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

	jul->AnchorControl(0,0, 100,0, IDC_EDT_SingleLine);
	jul->AnchorControl(100,0, 100,0, IDC_CKB_CaptureESC);

	jul->AnchorControl(0,0, 100,100, IDC_EDT_MultiLine);
	jul->AnchorControl(50,100, 50,100, IDOK);
}


BOOL Dlg_OnInitDialog(HWND hdlg, HWND hwndFocus, LPARAM lParam) 
{
	SNDMSG(hdlg, WM_SETICON, TRUE, (LPARAM)LoadIcon(GetWindowInstance(hdlg), MAKEINTRESOURCE(IDI_WINMAIN)));

	DlgPrivate_st &prdata = *(DlgPrivate_st*)lParam;
	SetWindowLongPtr(hdlg, DWLP_USER, (LONG_PTR)&prdata);
	
	vaSetWindowText(hdlg, _T("tEditSeeESC v%d.%d.%d"), tEditSeeESC_VMAJOR, tEditSeeESC_VMINOR, tEditSeeESC_VPATCH);

	HWND heditbox1 = GetDlgItem(hdlg, IDC_EDT_SingleLine);
	vaSetWindowText(heditbox1, _T("HWND=0x%X"), PtrToUint(heditbox1));

	const TCHAR *helptext = 
		_T("Press some keys on either editbox, and debug channel will show WM_KEYDOWN activity.\r\n\r\n")
		_T("Notice whether subclass-code can capture ESC key.");

	HWND heditbox2 = GetDlgItem(hdlg, IDC_EDT_MultiLine);
	vaSetWindowText(heditbox2, _T("%s\r\n\r\nHWND=0x%X"), helptext, PtrToUint(heditbox2));

	CxxWindowSubclass::ReCode_et err = CxxWindowSubclass::E_Fail;

	EditBoxPeeker *peeker1 = CxxWindowSubclass::FetchCxxobjFromHwnd<EditBoxPeeker>(
		heditbox1, _T("sig_EditboxPeeker"), TRUE, &err);
	assert(!err);
	prdata.pkedit1 = peeker1;

	EditBoxPeeker *peeker2 = CxxWindowSubclass::FetchCxxobjFromHwnd<EditBoxPeeker>(
		heditbox2, _T("sig_EditboxPeeker"), TRUE, &err);
	assert(!err);

	g_msg_ESC_INCREASE = RegisterWindowMessage(_T("ESC_Increase"));

	Dlg_EnableJULayout(hdlg);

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

	if (uMsg == g_msg_ESC_INCREASE)
	{
		DlgPrivate_st &prdata = *(DlgPrivate_st*)GetWindowLongPtr(hdlg, DWLP_USER);

		if (wParam == INC_EDITBOX1)
		{
			vaSetDlgItemText(hdlg, IDC_LBL_SingleLine, 
				_T("Single-line editbox: (ESC count %d)"), ++prdata.edit1_esc_count);
		}
		else if (wParam == INC_EDITBOX2)
		{
			vaSetDlgItemText(hdlg, IDC_LBL_MultiLine,
				_T("Multiline editbox: (ESC count %d)"), ++prdata.edit2_esc_count);
		}
	}

	return FALSE;
}


int WINAPI _tWinMain(HINSTANCE hinstExe, HINSTANCE, PTSTR szParams, int) 
{
	g_hinstExe = hinstExe;

	InitCommonControls(); // WinXP requires this, to work with Visual-style manifest

	const TCHAR *szfullcmdline = GetCommandLine();
	vaDbgTs(_T("GetCommandLine() = %s"), szfullcmdline);

	DlgPrivate_st dlgdata = { };
	
	DialogBoxParam(hinstExe, MAKEINTRESOURCE(IDD_WINMAIN), NULL, UserDlgProc, (LPARAM)&dlgdata);

	return 0;
}
