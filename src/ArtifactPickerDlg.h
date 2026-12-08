#pragma once
#include <afxwin.h>
#include <afxdialogex.h>
#include "PictureCtrl.h"
#include "resource.h"
#include <vector>

class CArtifactPickerDlg : public CDialogEx {
public:
    CArtifactPickerDlg(CWnd* pParent = nullptr);
    enum { IDD = IDD_ARTIFACT_PICKER };

    int GetSelectedArtifactId() const { return m_selectedId; }

protected:
    BOOL OnInitDialog() override;
    afx_msg void OnSearchChanged();
    afx_msg void OnArtifactItemChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnArtifactDblClk(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnAddClicked();
    DECLARE_MESSAGE_MAP()

private:
    CListCtrl m_list;
    CImageList m_imgList;
    CPictureCtrl m_picPreview;
    std::vector<int> m_filteredIndices;
    std::vector<int> m_artToImgIdx;
    int m_selectedId = -1;

    void BuildImageList();
    void PopulateList(const CString& filter);
    void UpdatePreview();
};

class CCreaturePickerDlg : public CDialogEx {
public:
    CCreaturePickerDlg(int currentId, CWnd* pParent = nullptr);
    enum { IDD = IDD_CREATURE_PICKER };

    int GetSelectedCreatureId() const { return m_selectedId; }

protected:
    BOOL OnInitDialog() override;
    afx_msg void OnSearchChanged();
    afx_msg void OnItemChanged(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnDblClk(NMHDR* pNMHDR, LRESULT* pResult);
    afx_msg void OnOkClicked();
    DECLARE_MESSAGE_MAP()

private:
    CListCtrl m_list;
    CImageList m_imgList;
    std::vector<int> m_filteredIds;
    std::vector<int> m_creToImgIdx;
    int m_selectedId = -1;

    void BuildImageList();
    void PopulateList(const CString& filter);
};

class CSkillPickerDlg : public CDialogEx {
public:
    CSkillPickerDlg(const std::vector<int>& unlearnedSkills, CWnd* pParent = nullptr);
    enum { IDD = IDD_SKILL_PICKER };

    int GetSkillIdx() const { return m_skillIdx; }
    int GetSkillLevel() const { return m_level; }

protected:
    BOOL OnInitDialog() override;
    afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
    afx_msg void OnPicClicked(UINT id);
    DECLARE_MESSAGE_MAP()

private:
    std::vector<int> m_unlearned;
    int m_scroll = 0;
    CPictureCtrl m_pics[8][3];
    int m_skillIdx = -1;
    int m_level = 3;

    void RefreshColumns();
};

class CColorPickerDlg : public CDialogEx {
public:
    CColorPickerDlg(CWnd* pParent = nullptr);
    enum { IDD = IDD_COLOR_PICKER };

    uint8_t GetSelectedOwner() const { return m_selectedOwner; }

protected:
    BOOL OnInitDialog() override;
    afx_msg void OnColorClicked(UINT id);
    DECLARE_MESSAGE_MAP()

private:
    CPictureCtrl m_pics[9];
    uint8_t m_selectedOwner = 0;
};
