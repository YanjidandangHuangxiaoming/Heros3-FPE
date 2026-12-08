#pragma once
#include <afxwin.h>
#include <afxdialogex.h>
#include <afxcmn.h>
#include "H3Memory.h"
#include "TabDialogs.h"
#include "PictureCtrl.h"
#include "resource.h"

class CMainDlg : public CDialogEx {
public:
    CMainDlg(CWnd* pParent = nullptr);
    enum { IDD = IDD_MAIN_DIALOG };

    CH3Memory& Memory() { return m_mem; }
    uint8_t GetSelectedPlayer() const { return m_selectedPlayer; }
    void SetSelectedPlayer(uint8_t player);
    bool EnsureInGame();
    void SetStatus(const wchar_t* msg);
    void SetTimerLock(int timerId, bool enable);
    bool IsTimerLockOn(int timerId) const;
    void RefreshAll();

protected:
    BOOL OnInitDialog() override;
    afx_msg void OnTabSelChange(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    afx_msg void OnDestroy();
    afx_msg HBRUSH OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor);
    DECLARE_MESSAGE_MAP()

private:
    CH3Memory      m_mem;
    CTabCtrl       m_tab;
    CTabPlayerDlg  m_tabPlayer;
    CTabHeroDlg    m_tabHero;
    CTabTownDlg    m_tabTown;
    CTabAboutDlg   m_tabAbout;
    uint8_t        m_selectedPlayer = 0;
    bool           m_inGame = false;
    bool           m_timerLock[4]{};

    void LayoutTabChildren();
    void SwitchTab(int idx);
};
