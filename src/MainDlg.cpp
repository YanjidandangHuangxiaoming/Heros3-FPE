#include "MainDlg.h"
#include "H3Data.h"

CMainDlg::CMainDlg(CWnd* pParent)
    : CDialogEx(IDD_MAIN_DIALOG, pParent),
      m_tabPlayer(this),
      m_tabHero(this),
      m_tabTown(this),
      m_tabAbout(this) {}

BEGIN_MESSAGE_MAP(CMainDlg, CDialogEx)
    ON_NOTIFY(TCN_SELCHANGE, IDC_TAB_MAIN, &CMainDlg::OnTabSelChange)
    ON_WM_TIMER()
    ON_WM_DESTROY()
    ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

BOOL CMainDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();

    m_tab.SubclassDlgItem(IDC_TAB_MAIN, this);
    m_tab.ModifyStyleEx(0, WS_EX_CONTROLPARENT);
    m_tab.InsertItem(0, L"玩家信息");
    m_tab.InsertItem(1, L"英雄信息");
    m_tab.InsertItem(2, L"城镇信息");
    m_tab.InsertItem(3, L"关于");

    m_tabPlayer.Create(IDD_TAB_PLAYER, this);
    m_tabHero.Create(IDD_TAB_HERO, this);
    m_tabTown.Create(IDD_TAB_TOWN, this);
    m_tabAbout.Create(IDD_TAB_ABOUT, this);

    LayoutTabChildren();
    SwitchTab(0);
    RefreshAll();
    return TRUE;
}

void CMainDlg::LayoutTabChildren() {
    CRect rc;
    m_tab.GetWindowRect(&rc);
    ScreenToClient(&rc);
    m_tab.AdjustRect(FALSE, &rc);

    m_tabPlayer.SetWindowPos(&CWnd::wndTop, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOACTIVATE);
    m_tabHero.SetWindowPos(&CWnd::wndTop, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOACTIVATE);
    m_tabTown.SetWindowPos(&CWnd::wndTop, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOACTIVATE);
    m_tabAbout.SetWindowPos(&CWnd::wndTop, rc.left, rc.top, rc.Width(), rc.Height(), SWP_NOACTIVATE);
}

void CMainDlg::SwitchTab(int idx) {
    m_tabPlayer.ShowWindow(idx == 0 ? SW_SHOW : SW_HIDE);
    m_tabHero.ShowWindow(idx == 1 ? SW_SHOW : SW_HIDE);
    m_tabTown.ShowWindow(idx == 2 ? SW_SHOW : SW_HIDE);
    m_tabAbout.ShowWindow(idx == 3 ? SW_SHOW : SW_HIDE);
}

void CMainDlg::OnTabSelChange(NMHDR*, LRESULT* pResult) {
    int idx = m_tab.GetCurSel();
    SwitchTab(idx);
    if (m_inGame) {
        if (idx == 0) m_tabPlayer.RefreshData();
        else if (idx == 1) m_tabHero.RefreshData();
        else if (idx == 2) m_tabTown.RefreshData();
    }
    *pResult = 0;
}

void CMainDlg::SetSelectedPlayer(uint8_t player) {
    if (player < 8) {
        m_selectedPlayer = player;
        RefreshAll();
    }
}

void CMainDlg::SetStatus(const wchar_t* msg) {
    SetDlgItemTextW(IDC_STATIC_STATUS, msg);
}

bool CMainDlg::EnsureInGame() {
    bool inGame = false;
    if (!m_mem.RefreshPointers(inGame)) {
        m_inGame = false;
        DWORD err = m_mem.GetLastAttachError();
        if (err == ERROR_ACCESS_DENIED) {
            SetDlgItemTextW(IDC_STATIC_CONN_STATE, L"权限不足(需管理员)");
        } else {
            SetDlgItemTextW(IDC_STATIC_CONN_STATE, L"未检测到游戏");
        }
        return false;
    }
    if (!inGame) {
        m_inGame = false;
        SetDlgItemTextW(IDC_STATIC_CONN_STATE, L"未进入游戏地图");
        return false;
    }
    m_inGame = true;
    SetDlgItemTextW(IDC_STATIC_CONN_STATE, L"读取游戏成功！");
    return true;
}

void CMainDlg::RefreshAll() {
    if (!EnsureInGame()) return;
    m_tabPlayer.RefreshData();
    m_tabHero.RefreshData();
    m_tabTown.RefreshData();
}

void CMainDlg::SetTimerLock(int timerId, bool enable) {
    if (timerId >= 1 && timerId <= 3) {
        m_timerLock[timerId] = enable;
    }
    if (enable) {
        SetTimer(static_cast<UINT_PTR>(timerId), 200, nullptr);
    } else {
        KillTimer(static_cast<UINT_PTR>(timerId));
    }
}

bool CMainDlg::IsTimerLockOn(int timerId) const {
    if (timerId >= 1 && timerId <= 3) return m_timerLock[timerId];
    return false;
}

void CMainDlg::OnTimer(UINT_PTR nIDEvent) {
    if (EnsureInGame()) {
        if (nIDEvent == 1) m_mem.TickInfiniteMovement(m_selectedPlayer);
        else if (nIDEvent == 2) m_mem.TickInfiniteFlight(m_selectedPlayer);
        else if (nIDEvent == 3) m_mem.TickInfiniteBuild(m_selectedPlayer);
    }
    CDialogEx::OnTimer(nIDEvent);
}

HBRUSH CMainDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor) {
    HBRUSH hbr = CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);
    if (pWnd && pWnd->GetDlgCtrlID() == IDC_STATIC_CONN_STATE) {
        pDC->SetTextColor(RGB(190, 0, 0));
    }
    return hbr;
}

void CMainDlg::OnDestroy() {
    KillTimer(1);
    KillTimer(2);
    KillTimer(3);
    m_mem.Detach();
    CDialogEx::OnDestroy();
}
