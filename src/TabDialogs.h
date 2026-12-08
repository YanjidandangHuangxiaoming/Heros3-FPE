#pragma once
#include <afxwin.h>
#include <afxdialogex.h>
#include <afxcmn.h>
#include "H3Memory.h"
#include "PictureCtrl.h"
#include "resource.h"
#include <vector>

class CMainDlg;

class CTabPlayerDlg : public CDialogEx {
public:
    CTabPlayerDlg(CMainDlg* parent);
    enum { IDD = IDD_TAB_PLAYER };
    void RefreshData();

protected:
    BOOL OnInitDialog() override;
    void OnOK() override {}
    void OnCancel() override {}
    afx_msg void OnPlayerChanged();
    afx_msg void OnApplyResources();
    afx_msg void OnApplyDate();
    afx_msg void OnToggleVision();
    afx_msg void OnRevealMap();
    afx_msg void OnToggleInfMove();
    afx_msg void OnToggleInfFlight();
    afx_msg void OnToggleInfBuild();
    DECLARE_MESSAGE_MAP()

private:
    CMainDlg* m_parent = nullptr;
    CPictureCtrl m_picPlayerSel;
    CPictureCtrl m_picPlayerColor;
    CPictureCtrl m_picStartFaction;
    CPictureCtrl m_picRes[7];
};

class CTabHeroDlg : public CDialogEx {
public:
    CTabHeroDlg(CMainDlg* parent);
    enum { IDD = IDD_TAB_HERO };
    void RefreshData();

protected:
    BOOL OnInitDialog() override;
    void OnOK() override {}
    void OnCancel() override {}
    afx_msg void OnHeroClicked(UINT id);
    afx_msg void OnApplyHeroPri();
    afx_msg void OnLearnSpells();
    afx_msg void OnAddArtifact();
    afx_msg void OnArmyClicked(UINT id);
    afx_msg void OnApplyArmy();
    afx_msg void OnSkillClicked(UINT id);
    afx_msg void OnSkillAdd();
    afx_msg void OnSkillPrev();
    afx_msg void OnSkillNext();
    DECLARE_MESSAGE_MAP()

private:
    CMainDlg* m_parent = nullptr;
    std::vector<uint32_t> m_heroIds;
    int m_selectedHeroIdx = 0;
    int32_t m_armyTypes[7]{};
    int m_skillScroll = 0;
    std::vector<int> m_learnedSkillIndices;

    CPictureCtrl m_picHeroes[8];
    CPictureCtrl m_picAttrs[5];
    CPictureCtrl m_picArmy[7];
    CPictureCtrl m_picSkills[8];

    void LoadSelectedHero();
    void RefreshSkillStrip(const H3HeroInfo& hi);
    uint32_t GetSelectedHeroId() const;
};

class CTabTownDlg : public CDialogEx {
public:
    CTabTownDlg(CMainDlg* parent);
    enum { IDD = IDD_TAB_TOWN };
    void RefreshData();

protected:
    BOOL OnInitDialog() override;
    void OnOK() override {}
    void OnCancel() override {}
    afx_msg void OnTownClicked(UINT id);
    afx_msg void OnGrailClicked();
    afx_msg void OnBuildBasic();
    afx_msg void OnBuildAdv();
    afx_msg void OnDeleteAll();
    afx_msg void OnUnlockAll();
    afx_msg void OnBuildMage();
    afx_msg void OnTransferOwner();
    afx_msg void OnCreAdd();
    afx_msg void OnCreSub();
    afx_msg void OnFactionClicked(UINT id);
    DECLARE_MESSAGE_MAP()

private:
    CMainDlg* m_parent = nullptr;
    std::vector<uint8_t> m_townIds;
    int m_selectedTownIdx = 0;

    CPictureCtrl m_picTowns[8];
    CPictureCtrl m_picGrail;
    CPictureCtrl m_picGrowth[7];
    CPictureCtrl m_picFactions[9];

    void LoadSelectedTown();
    int GetSelectedTownId() const;
};

class CTabAboutDlg : public CDialogEx {
public:
    CTabAboutDlg(CWnd* parent = nullptr);
    enum { IDD = IDD_TAB_ABOUT };

protected:
    BOOL OnInitDialog() override;
    void OnOK() override {}
    void OnCancel() override {}
    DECLARE_MESSAGE_MAP()
};
