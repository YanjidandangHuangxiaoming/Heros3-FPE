#include "ArtifactPickerDlg.h"
#include "H3Data.h"
#include <gdiplus.h>

namespace {
HBITMAP LoadJpegResToBitmap48(const wchar_t* resName) {
    HINSTANCE hInst = AfxGetResourceHandle();
    HRSRC hRes = ::FindResourceW(hInst, resName, L"JPEG");
    if (!hRes) return nullptr;
    DWORD sz = ::SizeofResource(hInst, hRes);
    HGLOBAL hResData = ::LoadResource(hInst, hRes);
    if (!hResData || sz == 0) return nullptr;
    void* pData = ::LockResource(hResData);
    if (!pData) return nullptr;

    HGLOBAL hMem = ::GlobalAlloc(GMEM_MOVEABLE, sz);
    if (!hMem) return nullptr;
    void* pDst = ::GlobalLock(hMem);
    if (!pDst) { ::GlobalFree(hMem); return nullptr; }
    memcpy(pDst, pData, sz);
    ::GlobalUnlock(hMem);

    IStream* pStream = nullptr;
    HBITMAP hOut = nullptr;
    if (SUCCEEDED(::CreateStreamOnHGlobal(hMem, TRUE, &pStream))) {
        Gdiplus::Image src(pStream);
        if (src.GetLastStatus() == Gdiplus::Ok) {
            Gdiplus::Bitmap dst(48, 48, PixelFormat32bppARGB);
            Gdiplus::Graphics g(&dst);
            g.Clear(Gdiplus::Color(255, 255, 255, 255));
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            g.DrawImage(&src, 0, 0, 48, 48);
            dst.GetHBITMAP(Gdiplus::Color(255, 255, 255, 255), &hOut);
        }
        pStream->Release();
    } else {
        ::GlobalFree(hMem);
    }
    return hOut;
}
} // namespace

CArtifactPickerDlg::CArtifactPickerDlg(CWnd* pParent)
    : CDialogEx(IDD_ARTIFACT_PICKER, pParent) {}

BEGIN_MESSAGE_MAP(CArtifactPickerDlg, CDialogEx)
    ON_EN_CHANGE(IDC_EDIT_ART_SEARCH, &CArtifactPickerDlg::OnSearchChanged)
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_ARTIFACTS, &CArtifactPickerDlg::OnArtifactItemChanged)
    ON_NOTIFY(NM_DBLCLK, IDC_LIST_ARTIFACTS, &CArtifactPickerDlg::OnArtifactDblClk)
    ON_BN_CLICKED(IDC_BTN_ART_ADD, &CArtifactPickerDlg::OnAddClicked)
END_MESSAGE_MAP()

BOOL CArtifactPickerDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();
    m_picPreview.SubclassDlgItem(IDC_PIC_ART_PREVIEW, this);
    m_list.SubclassDlgItem(IDC_LIST_ARTIFACTS, this);
    BuildImageList();
    m_list.SetImageList(&m_imgList, LVSIL_NORMAL);
    m_list.SetIconSpacing(84, 74);
    PopulateList(L"");
    return TRUE;
}

void CArtifactPickerDlg::BuildImageList() {
    const int count = static_cast<int>(sizeof(H3Data::ARTIFACTS) / sizeof(H3Data::ARTIFACTS[0]));
    m_imgList.Create(48, 48, ILC_COLOR32, count, 8);
    m_artToImgIdx.resize(count, -1);

    for (int i = 0; i < count; ++i) {
        CString resName;
        resName.Format(L"BW%d", H3Data::ARTIFACTS[i].id);
        HBITMAP hBmp = LoadJpegResToBitmap48(resName);
        if (hBmp) {
            CBitmap* pBmp = CBitmap::FromHandle(hBmp);
            m_artToImgIdx[i] = m_imgList.Add(pBmp, static_cast<CBitmap*>(nullptr));
            ::DeleteObject(hBmp);
        }
    }
}

void CArtifactPickerDlg::PopulateList(const CString& filter) {
    m_list.DeleteAllItems();
    m_filteredIndices.clear();

    CString lowFilter = filter;
    lowFilter.MakeLower();

    const int count = static_cast<int>(sizeof(H3Data::ARTIFACTS) / sizeof(H3Data::ARTIFACTS[0]));
    for (int i = 0; i < count; ++i) {
        const auto& a = H3Data::ARTIFACTS[i];
        CString name(a.name);
        CString desc(a.desc);
        CString lowName = name; lowName.MakeLower();
        CString lowDesc = desc; lowDesc.MakeLower();

        if (lowFilter.IsEmpty() || lowName.Find(lowFilter) >= 0 || lowDesc.Find(lowFilter) >= 0) {
            int row = static_cast<int>(m_filteredIndices.size());
            m_list.InsertItem(row, a.name, m_artToImgIdx[i]);
            m_filteredIndices.push_back(i);
        }
    }

    if (!m_filteredIndices.empty()) {
        m_list.SetItemState(0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    }
    UpdatePreview();
}

void CArtifactPickerDlg::UpdatePreview() {
    int sel = m_list.GetNextItem(-1, LVNI_SELECTED);
    if (sel < 0 || sel >= static_cast<int>(m_filteredIndices.size())) {
        m_selectedId = -1;
        m_picPreview.Clear();
        SetDlgItemTextW(IDC_STATIC_ART_TITLE, L"未选择宝物");
        SetDlgItemTextW(IDC_EDIT_ART_DESC, L"");
        return;
    }

    const auto& a = H3Data::ARTIFACTS[m_filteredIndices[sel]];
    m_selectedId = a.id;

    CString resName;
    resName.Format(L"BW%d", a.id);
    m_picPreview.LoadFromResource(resName);

    CString title;
    title.Format(L"%s (编号: %d)", a.name, a.id);
    SetDlgItemTextW(IDC_STATIC_ART_TITLE, title);
    SetDlgItemTextW(IDC_EDIT_ART_DESC, a.desc);
}

void CArtifactPickerDlg::OnSearchChanged() {
    CString filter;
    GetDlgItemTextW(IDC_EDIT_ART_SEARCH, filter);
    PopulateList(filter);
}

void CArtifactPickerDlg::OnArtifactItemChanged(NMHDR* pNMHDR, LRESULT* pResult) {
    auto* pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
    if ((pNMLV->uChanged & LVIF_STATE) && (pNMLV->uNewState & LVIS_SELECTED)) {
        UpdatePreview();
    }
    *pResult = 0;
}

void CArtifactPickerDlg::OnArtifactDblClk(NMHDR*, LRESULT* pResult) {
    OnAddClicked();
    *pResult = 0;
}

void CArtifactPickerDlg::OnAddClicked() {
    if (m_selectedId >= 0) {
        EndDialog(IDOK);
    }
}

// ============================================================================
// CCreaturePickerDlg (grid of creature icons matching H3alter05.gif)
// ============================================================================
CCreaturePickerDlg::CCreaturePickerDlg(int currentId, CWnd* pParent)
    : CDialogEx(IDD_CREATURE_PICKER, pParent), m_selectedId(currentId) {}

BEGIN_MESSAGE_MAP(CCreaturePickerDlg, CDialogEx)
    ON_EN_CHANGE(IDC_EDIT_CRE_SEARCH, &CCreaturePickerDlg::OnSearchChanged)
    ON_NOTIFY(LVN_ITEMCHANGED, IDC_LIST_CREATURES, &CCreaturePickerDlg::OnItemChanged)
    ON_NOTIFY(NM_DBLCLK, IDC_LIST_CREATURES, &CCreaturePickerDlg::OnDblClk)
    ON_BN_CLICKED(IDC_BTN_CRE_OK, &CCreaturePickerDlg::OnOkClicked)
END_MESSAGE_MAP()

BOOL CCreaturePickerDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();
    m_list.SubclassDlgItem(IDC_LIST_CREATURES, this);
    BuildImageList();
    m_list.SetImageList(&m_imgList, LVSIL_NORMAL);
    m_list.SetIconSpacing(84, 74);
    PopulateList(L"");
    return TRUE;
}

void CCreaturePickerDlg::BuildImageList() {
    const int count = static_cast<int>(sizeof(H3Data::CREATURES) / sizeof(H3Data::CREATURES[0]));
    m_imgList.Create(48, 48, ILC_COLOR32, count + 1, 8);
    m_creToImgIdx.resize(count + 1, -1);

    HBITMAP hEmpty = LoadJpegResToBitmap48(L"BZ4294967295");
    if (hEmpty) {
        m_creToImgIdx[0] = m_imgList.Add(CBitmap::FromHandle(hEmpty), static_cast<CBitmap*>(nullptr));
        ::DeleteObject(hEmpty);
    }
    for (int i = 0; i < count; ++i) {
        CString resName;
        resName.Format(L"BZ%d", H3Data::CREATURES[i].id);
        HBITMAP hBmp = LoadJpegResToBitmap48(resName);
        if (hBmp) {
            m_creToImgIdx[i + 1] = m_imgList.Add(CBitmap::FromHandle(hBmp), static_cast<CBitmap*>(nullptr));
            ::DeleteObject(hBmp);
        }
    }
}

void CCreaturePickerDlg::PopulateList(const CString& filter) {
    m_list.DeleteAllItems();
    m_filteredIds.clear();

    CString lowFilter = filter;
    lowFilter.MakeLower();

    int initSel = 0;
    if (lowFilter.IsEmpty()) {
        m_list.InsertItem(0, L"(空槽位)", m_creToImgIdx[0]);
        m_filteredIds.push_back(-1);
    }

    const int count = static_cast<int>(sizeof(H3Data::CREATURES) / sizeof(H3Data::CREATURES[0]));
    for (int i = 0; i < count; ++i) {
        const auto& c = H3Data::CREATURES[i];
        CString name(c.name);
        CString low = name; low.MakeLower();
        if (lowFilter.IsEmpty() || low.Find(lowFilter) >= 0) {
            int row = static_cast<int>(m_filteredIds.size());
            m_list.InsertItem(row, c.name, m_creToImgIdx[i + 1]);
            m_filteredIds.push_back(c.id);
            if (c.id == m_selectedId) initSel = row;
        }
    }

    if (!m_filteredIds.empty()) {
        m_list.SetItemState(initSel, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
        m_list.EnsureVisible(initSel, FALSE);
    }
}

void CCreaturePickerDlg::OnSearchChanged() {
    CString filter;
    GetDlgItemTextW(IDC_EDIT_CRE_SEARCH, filter);
    PopulateList(filter);
}

void CCreaturePickerDlg::OnItemChanged(NMHDR* pNMHDR, LRESULT* pResult) {
    auto* pNMLV = reinterpret_cast<LPNMLISTVIEW>(pNMHDR);
    if ((pNMLV->uChanged & LVIF_STATE) && (pNMLV->uNewState & LVIS_SELECTED)) {
        int sel = pNMLV->iItem;
        if (sel >= 0 && sel < static_cast<int>(m_filteredIds.size())) {
            m_selectedId = m_filteredIds[sel];
        }
    }
    *pResult = 0;
}

void CCreaturePickerDlg::OnDblClk(NMHDR*, LRESULT* pResult) {
    OnOkClicked();
    *pResult = 0;
}

void CCreaturePickerDlg::OnOkClicked() {
    int sel = m_list.GetNextItem(-1, LVNI_SELECTED);
    if (sel >= 0 && sel < static_cast<int>(m_filteredIds.size())) {
        m_selectedId = m_filteredIds[sel];
    }
    EndDialog(IDOK);
}

// ============================================================================
// CSkillPickerDlg (horizontal scrollable 3-level grid matching H3alter06.gif)
// ============================================================================
CSkillPickerDlg::CSkillPickerDlg(const std::vector<int>& unlearnedSkills, CWnd* pParent)
    : CDialogEx(IDD_SKILL_PICKER, pParent), m_unlearned(unlearnedSkills) {}

BEGIN_MESSAGE_MAP(CSkillPickerDlg, CDialogEx)
    ON_WM_HSCROLL()
    ON_CONTROL_RANGE(STN_CLICKED, IDC_PIC_SK_0_0, IDC_PIC_SK_0_0 + 23, &CSkillPickerDlg::OnPicClicked)
END_MESSAGE_MAP()

BOOL CSkillPickerDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();

    CString title;
    title.Format(L"剩余%zu项未学技能", m_unlearned.size());
    SetWindowTextW(title);

    for (int c = 0; c < 8; ++c) {
        for (int l = 0; l < 3; ++l) {
            m_pics[c][l].SubclassDlgItem(IDC_PIC_SK_0_0 + c * 3 + l, this);
        }
    }

    auto* sb = static_cast<CScrollBar*>(GetDlgItem(IDC_SCROLL_SKILLS));
    int maxScroll = (std::max)(0, static_cast<int>(m_unlearned.size()) - 8);
    SCROLLINFO si{ sizeof(si), SIF_RANGE | SIF_PAGE | SIF_POS, 0, maxScroll + 7, 8, 0, 0 };
    sb->SetScrollInfo(&si, TRUE);
    sb->EnableWindow(maxScroll > 0);

    RefreshColumns();
    return TRUE;
}

void CSkillPickerDlg::RefreshColumns() {
    int total = static_cast<int>(m_unlearned.size());
    for (int c = 0; c < 8; ++c) {
        int idx = m_scroll + c;
        if (idx < total) {
            int sk = m_unlearned[idx];
            GetDlgItem(IDC_LBL_SK_COL_0 + c)->ShowWindow(SW_SHOW);
            SetDlgItemTextW(IDC_LBL_SK_COL_0 + c, H3Data::SECONDARY_SKILLS[sk]);
            for (int l = 0; l < 3; ++l) {
                CString pic;
                pic.Format(L"JN%d%d", sk + 1, l + 1);
                m_pics[c][l].LoadFromResource(pic);
                m_pics[c][l].ShowWindow(SW_SHOW);
            }
        } else {
            GetDlgItem(IDC_LBL_SK_COL_0 + c)->ShowWindow(SW_HIDE);
            for (int l = 0; l < 3; ++l) {
                m_pics[c][l].Clear();
                m_pics[c][l].ShowWindow(SW_HIDE);
            }
        }
    }
}

void CSkillPickerDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar) {
    if (pScrollBar && pScrollBar->GetDlgCtrlID() == IDC_SCROLL_SKILLS) {
        int maxScroll = (std::max)(0, static_cast<int>(m_unlearned.size()) - 8);
        int cur = m_scroll;
        switch (nSBCode) {
            case SB_LINELEFT:  cur--; break;
            case SB_LINERIGHT: cur++; break;
            case SB_PAGELEFT:  cur -= 4; break;
            case SB_PAGERIGHT: cur += 4; break;
            case SB_THUMBTRACK:
            case SB_THUMBPOSITION: cur = static_cast<int>(nPos); break;
        }
        cur = (std::max)(0, (std::min)(maxScroll, cur));
        if (cur != m_scroll) {
            m_scroll = cur;
            pScrollBar->SetScrollPos(m_scroll, TRUE);
            RefreshColumns();
        }
    }
    CDialogEx::OnHScroll(nSBCode, nPos, pScrollBar);
}

void CSkillPickerDlg::OnPicClicked(UINT id) {
    int offset = static_cast<int>(id - IDC_PIC_SK_0_0);
    int col = offset / 3;
    int lvl = (offset % 3) + 1;
    int idx = m_scroll + col;
    if (idx >= 0 && idx < static_cast<int>(m_unlearned.size())) {
        m_skillIdx = m_unlearned[idx];
        m_level = lvl;
        EndDialog(IDOK);
    }
}

// ============================================================================
// CColorPickerDlg (matches H3alter07.gif)
// ============================================================================
CColorPickerDlg::CColorPickerDlg(CWnd* pParent)
    : CDialogEx(IDD_COLOR_PICKER, pParent) {}

BEGIN_MESSAGE_MAP(CColorPickerDlg, CDialogEx)
    ON_CONTROL_RANGE(STN_CLICKED, IDC_PIC_CLR_0, IDC_PIC_CLR_0 + 8, &CColorPickerDlg::OnColorClicked)
END_MESSAGE_MAP()

BOOL CColorPickerDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();
    for (int i = 0; i < 9; ++i) {
        m_pics[i].SubclassDlgItem(IDC_PIC_CLR_0 + i, this);
        CString pic;
        pic.Format(L"YANSE%d", i);
        m_pics[i].LoadFromResource(pic);
    }
    return TRUE;
}

void CColorPickerDlg::OnColorClicked(UINT id) {
    int idx = static_cast<int>(id - IDC_PIC_CLR_0);
    if (idx >= 0 && idx < 8) {
        m_selectedOwner = static_cast<uint8_t>(idx);
        EndDialog(IDOK);
    } else if (idx == 8) {
        m_selectedOwner = 0x64; // Neutral
        EndDialog(IDOK);
    }
}
