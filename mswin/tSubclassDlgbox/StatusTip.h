#pragma once

#include <assert.h>
#include <Windows.h>

#include <mswin/Tooltip-helper.h>

#include <snTprintf.h>

#define EXTRA_Y_GAP 10

enum MsgLog_et { MsgStart = 0, MsgEnd = 1 };


class CStatusTip
{
public:
	void Inc_GetMessage(MsgLog_et what)
	{
		m_cGetMessage.Inc(what);
		RefreshTooltip();
	}

	int GetMessage_Starts()
	{
		return m_cGetMessage.Starts;
	}

	void Inc_WndProc(MsgLog_et what)
	{
		m_cWndProc.Inc(what);
		RefreshTooltip();
	}

	void Inc_DlgProc(MsgLog_et what)
	{
		m_cDlgProc.Inc(what);
		RefreshTooltip();
	}

	void RefreshTooltip()
	{
		if(!m_is_show)
			return;

		TCHAR tbuf[60];
		snTprintf(tbuf, _T("GM:%d(%2d) / WndProc:%d(%2d) / DlgProc:%d(%2d)"),
			m_cGetMessage.Starts, m_cGetMessage.Ends-m_cGetMessage.Starts,
			m_cWndProc.Starts, m_cWndProc.Ends-m_cWndProc.Starts,
			m_cDlgProc.Starts, m_cDlgProc.Ends-m_cDlgProc.Starts
			);

		// Show tooltip below m_hwndFollow.

		RECT rc = {};
		GetWindowRect(m_hwndFollow, &rc);

		POINT pt = {rc.left, rc.bottom+EXTRA_Y_GAP};
		m_tt.Show(CTooltipSimple::Show_ScreenPos, &pt, _T("%s"), tbuf);
	}

	void ShowTooltip()
	{
		m_is_show = true;
		RefreshTooltip();
	}

	void HideTooltip()
	{
		m_is_show = false;
		m_tt.Hide();
	}

	CStatusTip(HWND hwndFollow=NULL) 
	{
		m_hwndFollow = hwndFollow;
		
		// initial `true` to display WM_xxx activity before dlgbox is visible.
		m_is_show = true; 

		bool succ = m_tt.Create();
		assert(succ);

		HWND hwndtt = m_tt.GetTooltipHwnd();
		HFONT hfont_mono = GetStockFont(ANSI_FIXED_FONT);
		::SendMessage(hwndtt, WM_SETFONT, (WPARAM)hfont_mono, TRUE);
	}

	void SetHwnd(HWND hwndFollow)
	{
		m_hwndFollow = hwndFollow;
	}


private:
	HWND m_hwndFollow;
	CTooltipSimple m_tt;
	bool m_is_show;

	struct Count_st 
	{ 
		int Starts, Ends;
		Count_st() { Starts = Ends = 0; }

		void Inc(MsgLog_et what)
		{
			if(what==MsgStart)
				this->Starts++;
			else
				this->Ends++;

			assert(Starts>=Ends);
		}
	};

	// Message counts
	Count_st m_cGetMessage;
	Count_st m_cWndProc;
	Count_st m_cDlgProc;
};