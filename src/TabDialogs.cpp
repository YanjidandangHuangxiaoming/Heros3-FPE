#include "TabDialogs.h"
#include "MainDlg.h"
#include "ArtifactPickerDlg.h"
#include "H3Data.h"
#include <algorithm>

namespace {
int GetEditInt(CDialogEx* dlg, int id) {
    CString s;
    dlg->GetDlgItemTextW(id, s);
    return _wtoi(s);
}
void SetEditInt(CDialogEx* dlg, int id, int val) {
    CString s;
    s.Format(L"%d", val);
    dlg->SetDlgItemTextW(id, s);
}
} // namespace

// ============================================================================
// CTabPlayerDlg (matches H3alter01.gif)
// ============================================================================
CTabPlayerDlg::CTabPlayerDlg(CMainDlg* parent)
    : CDialogEx(IDD_TAB_PLAYER, parent), m_parent(parent) {}

BEGIN_MESSAGE_MAP(CTabPlayerDlg, CDialogEx)
    ON_CBN_SELCHANGE(IDC_COMBO_PLAYER, &CTabPlayerDlg::OnPlayerChanged)
    ON_BN_CLICKED(IDC_BTN_APPLY_RES, &CTabPlayerDlg::OnApplyResources)
    ON_BN_CLICKED(IDC_BTN_APPLY_DATE, &CTabPlayerDlg::OnApplyDate)
    ON_BN_CLICKED(IDC_BTN_VISION, &CTabPlayerDlg::OnToggleVision)
    ON_BN_CLICKED(IDC_BTN_REVEAL_MAP, &CTabPlayerDlg::OnRevealMap)
    ON_BN_CLICKED(IDC_BTN_INF_MOVE, &CTabPlayerDlg::OnToggleInfMove)
    ON_BN_CLICKED(IDC_BTN_INF_FLIGHT, &CTabPlayerDlg::OnToggleInfFlight)
    ON_BN_CLICKED(IDC_BTN_INF_BUILD, &CTabPlayerDlg::OnToggleInfBuild)
END_MESSAGE_MAP()

BOOL CTabPlayerDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();

    m_picPlayerSel.SubclassDlgItem(IDC_PIC_PLAYER_SEL, this);
    m_picPlayerColor.SubclassDlgItem(IDC_PIC_PLAYER_COLOR, this);
    m_picStartFaction.SubclassDlgItem(IDC_PIC_START_FACTION, this);

    for (int i = 0; i < 7; ++i) {
        m_picRes[i].SubclassDlgItem(IDC_PIC_RES_1 + i, this);
        CString bmpName;
        bmpName.Format(L"BMP_%02d", i + 1);
        m_picRes[i].LoadBitmapResource(bmpName);
    }

    auto* cb = static_cast<CComboBox*>(GetDlgItem(IDC_COMBO_PLAYER));
    static const wchar_t* const SHORT_COLORS[8] = {
        L"红色", L"蓝色", L"褐色", L"绿色", L"橙色", L"紫色", L"青色", L"粉色"
    };
    for (int i = 0; i < 8; ++i) cb->AddString(SHORT_COLORS[i]);
    cb->SetCurSel(0);

    m_picPlayerSel.LoadFromResource(L"YANSE0");
    m_picPlayerColor.LoadFromResource(L"YANSE0");
    m_picStartFaction.LoadFromResource(L"CHENG0");
    return TRUE;
}

void CTabPlayerDlg::OnPlayerChanged() {
    auto* cb = static_cast<CComboBox*>(GetDlgItem(IDC_COMBO_PLAYER));
    int sel = cb->GetCurSel();
    if (sel >= 0 && sel < 8) {
        m_parent->SetSelectedPlayer(static_cast<uint8_t>(sel));
    }
}

void CTabPlayerDlg::RefreshData() {
    auto& mem = m_parent->Memory();
    uint8_t player = m_parent->GetSelectedPlayer();

    auto* cb = static_cast<CComboBox*>(GetDlgItem(IDC_COMBO_PLAYER));
    if (cb->GetCurSel() != player) cb->SetCurSel(player);

    CString flagRes;
    flagRes.Format(L"YANSE%u", player);
    m_picPlayerSel.LoadFromResource(flagRes);
    m_picPlayerColor.LoadFromResource(flagRes);

    std::vector<uint8_t> tids;
    std::vector<uint32_t> hids;
    mem.ReadPlayerTownIds(player, tids);
    mem.ReadPlayerHeroIds(player, hids);

    if (!tids.empty()) {
        H3TownInfo ti;
        if (mem.ReadTownInfo(tids[0], ti) && ti.faction < 9) {
            CString facRes;
            facRes.Format(L"CHENG%u", ti.faction);
            m_picStartFaction.LoadFromResource(facRes);
        }
    }

    CString sTown, sHero;
    sTown.Format(L"城镇数量：%zu", tids.size());
    sHero.Format(L"野外英雄数量：%zu", hids.size());
    SetDlgItemTextW(IDC_STATIC_TOWN_CNT, sTown);
    SetDlgItemTextW(IDC_STATIC_HERO_CNT, sHero);

    H3Resources res{};
    if (mem.ReadResources(player, res)) {
        SetEditInt(this, IDC_EDIT_WOOD, res.wood);
        SetEditInt(this, IDC_EDIT_MERCURY, res.mercury);
        SetEditInt(this, IDC_EDIT_ORE, res.ore);
        SetEditInt(this, IDC_EDIT_SULFUR, res.sulfur);
        SetEditInt(this, IDC_EDIT_CRYSTAL, res.crystal);
        SetEditInt(this, IDC_EDIT_GEMS, res.gems);
        SetEditInt(this, IDC_EDIT_GOLD, res.gold);
    }

    H3Date date{};
    if (mem.ReadDate(date)) {
        SetEditInt(this, IDC_EDIT_MONTH, date.month);
        SetEditInt(this, IDC_EDIT_WEEK, date.week);
        SetEditInt(this, IDC_EDIT_DAY, date.day);
    }

    uint8_t vision = 0;
    if (mem.ReadVisionFlag(vision)) {
        SetDlgItemTextW(IDC_BTN_VISION, vision ? L"关闭透视之眼" : L"开启透视之眼");
    }

    SetDlgItemTextW(IDC_BTN_INF_MOVE, m_parent->IsTimerLockOn(1) ? L"关闭英雄无限移动" : L"开启英雄无限移动");
    SetDlgItemTextW(IDC_BTN_INF_FLIGHT, m_parent->IsTimerLockOn(2) ? L"关闭英雄无限飞行" : L"开启英雄无限飞行");
    SetDlgItemTextW(IDC_BTN_INF_BUILD, m_parent->IsTimerLockOn(3) ? L"关闭建筑无限可建" : L"开启建筑无限可建");
}

void CTabPlayerDlg::OnApplyResources() {
    if (!m_parent->EnsureInGame()) return;
    H3Resources res{};
    res.wood    = GetEditInt(this, IDC_EDIT_WOOD);
    res.mercury = GetEditInt(this, IDC_EDIT_MERCURY);
    res.ore     = GetEditInt(this, IDC_EDIT_ORE);
    res.sulfur  = GetEditInt(this, IDC_EDIT_SULFUR);
    res.crystal = GetEditInt(this, IDC_EDIT_CRYSTAL);
    res.gems    = GetEditInt(this, IDC_EDIT_GEMS);
    res.gold    = GetEditInt(this, IDC_EDIT_GOLD);

    if (m_parent->Memory().WriteResources(m_parent->GetSelectedPlayer(), res)) {
        m_parent->SetStatus(L"提示：修改资源成功");
    } else {
        m_parent->SetStatus(L"错误：修改资源失败");
    }
}

void CTabPlayerDlg::OnApplyDate() {
    if (!m_parent->EnsureInGame()) return;
    int m = GetEditInt(this, IDC_EDIT_MONTH);
    int w = GetEditInt(this, IDC_EDIT_WEEK);
    int d = GetEditInt(this, IDC_EDIT_DAY);

    if (d < 1 || d > 7) { m_parent->SetStatus(L"错误：日数不能大于7"); return; }
    if (w < 1 || w > 4) { m_parent->SetStatus(L"错误：周数不能大于4"); return; }
    if (m < 1 || m > 60000) { m_parent->SetStatus(L"错误：月数不能大于60000"); return; }

    H3Date date{ static_cast<uint16_t>(d), static_cast<uint16_t>(w), static_cast<uint16_t>(m) };
    if (m_parent->Memory().WriteDate(date)) {
        m_parent->SetStatus(L"提示：修改日期成功");
    } else {
        m_parent->SetStatus(L"错误：修改日期失败");
    }
}

void CTabPlayerDlg::OnToggleVision() {
    if (!m_parent->EnsureInGame()) return;
    uint8_t cur = 0;
    if (!m_parent->Memory().ReadVisionFlag(cur)) return;
    uint8_t next = (cur == 0) ? 1 : 0;
    if (m_parent->Memory().WriteVisionFlag(next)) {
        SetDlgItemTextW(IDC_BTN_VISION, next ? L"关闭透视之眼" : L"开启透视之眼");
        m_parent->SetStatus(next ? L"提示：开启透视之眼成功" : L"提示：关闭透视之眼成功");
    }
}

void CTabPlayerDlg::OnRevealMap() {
    if (!m_parent->EnsureInGame()) return;
    if (m_parent->Memory().RevealFullMap()) {
        m_parent->SetStatus(L"提示：开地图成功");
    } else {
        m_parent->SetStatus(L"错误：开地图失败（可能需要管理员权限）");
    }
}

void CTabPlayerDlg::OnToggleInfMove() {
    bool next = !m_parent->IsTimerLockOn(1);
    m_parent->SetTimerLock(1, next);
    SetDlgItemTextW(IDC_BTN_INF_MOVE, next ? L"关闭英雄无限移动" : L"开启英雄无限移动");
    m_parent->SetStatus(next ? L"提示：开启无限移动成功" : L"提示：关闭无限移动成功");
}

void CTabPlayerDlg::OnToggleInfFlight() {
    bool next = !m_parent->IsTimerLockOn(2);
    m_parent->SetTimerLock(2, next);
    SetDlgItemTextW(IDC_BTN_INF_FLIGHT, next ? L"关闭英雄无限飞行" : L"开启英雄无限飞行");
    m_parent->SetStatus(next ? L"提示：开启永久飞行成功" : L"提示：关闭永久飞行成功");
}

void CTabPlayerDlg::OnToggleInfBuild() {
    bool next = !m_parent->IsTimerLockOn(3);
    m_parent->SetTimerLock(3, next);
    SetDlgItemTextW(IDC_BTN_INF_BUILD, next ? L"关闭建筑无限可建" : L"开启建筑无限可建");
    m_parent->SetStatus(next ? L"提示：开启无限建筑成功" : L"提示：关闭无限建筑成功");
}

// ============================================================================
// CTabHeroDlg (matches H3alter02.gif)
// ============================================================================
CTabHeroDlg::CTabHeroDlg(CMainDlg* parent)
    : CDialogEx(IDD_TAB_HERO, parent), m_parent(parent) {}

BEGIN_MESSAGE_MAP(CTabHeroDlg, CDialogEx)
    ON_CONTROL_RANGE(STN_CLICKED, IDC_PIC_HERO_1, IDC_PIC_HERO_8, &CTabHeroDlg::OnHeroClicked)
    ON_BN_CLICKED(IDC_BTN_APPLY_HERO_PRI, &CTabHeroDlg::OnApplyHeroPri)
    ON_BN_CLICKED(IDC_BTN_LEARN_SPELLS, &CTabHeroDlg::OnLearnSpells)
    ON_BN_CLICKED(IDC_BTN_ADD_ARTIFACT, &CTabHeroDlg::OnAddArtifact)
    ON_CONTROL_RANGE(STN_CLICKED, IDC_PIC_ARMY_1, IDC_PIC_ARMY_7, &CTabHeroDlg::OnArmyClicked)
    ON_BN_CLICKED(IDC_BTN_APPLY_ARMY, &CTabHeroDlg::OnApplyArmy)
    ON_CONTROL_RANGE(STN_CLICKED, IDC_PIC_SKILL_1, IDC_PIC_SKILL_8, &CTabHeroDlg::OnSkillClicked)
    ON_BN_CLICKED(IDC_BTN_SKILL_ADD, &CTabHeroDlg::OnSkillAdd)
    ON_BN_CLICKED(IDC_BTN_SKILL_PREV, &CTabHeroDlg::OnSkillPrev)
    ON_BN_CLICKED(IDC_BTN_SKILL_NEXT, &CTabHeroDlg::OnSkillNext)
END_MESSAGE_MAP()

BOOL CTabHeroDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();

    for (int i = 0; i < 8; ++i) {
        m_picHeroes[i].SubclassDlgItem(IDC_PIC_HERO_1 + i, this);
        m_picSkills[i].SubclassDlgItem(IDC_PIC_SKILL_1 + i, this);
    }
    for (int i = 0; i < 5; ++i) {
        m_picAttrs[i].SubclassDlgItem(IDC_PIC_ATTR_1 + i, this);
        CString bmpName;
        bmpName.Format(L"BMP_%02d", i + 8);
        m_picAttrs[i].LoadBitmapResource(bmpName);
    }
    for (int i = 0; i < 7; ++i) {
        m_picArmy[i].SubclassDlgItem(IDC_PIC_ARMY_1 + i, this);
        m_picArmy[i].LoadFromResource(L"BZ4294967295");
        m_armyTypes[i] = -1;
    }
    return TRUE;
}

void CTabHeroDlg::RefreshData() {
    m_parent->Memory().ReadPlayerHeroIds(m_parent->GetSelectedPlayer(), m_heroIds);

    for (int i = 0; i < 8; ++i) {
        if (i < static_cast<int>(m_heroIds.size())) {
            H3HeroInfo hi;
            m_parent->Memory().ReadHeroInfo(m_heroIds[i], hi);
            CString pic;
            pic.Format(L"YX%u", m_heroIds[i]);
            m_picHeroes[i].LoadFromResource(pic);
            m_picHeroes[i].ShowWindow(SW_SHOW);
            GetDlgItem(IDC_LBL_HERO_1 + i)->ShowWindow(SW_SHOW);
            SetDlgItemTextW(IDC_LBL_HERO_1 + i, hi.name.empty() ? L"英雄" : hi.name.c_str());
        } else {
            m_picHeroes[i].Clear();
            m_picHeroes[i].ShowWindow(SW_HIDE);
            GetDlgItem(IDC_LBL_HERO_1 + i)->ShowWindow(SW_HIDE);
        }
    }

    if (!m_heroIds.empty()) {
        if (m_selectedHeroIdx < 0 || m_selectedHeroIdx >= static_cast<int>(m_heroIds.size())) {
            m_selectedHeroIdx = 0;
        }
        LoadSelectedHero();
    } else {
        SetDlgItemTextW(IDC_STATIC_HERO_TITLE, L"当前玩家暂无英雄");
    }
}

uint32_t CTabHeroDlg::GetSelectedHeroId() const {
    if (m_selectedHeroIdx < 0 || m_selectedHeroIdx >= static_cast<int>(m_heroIds.size())) return 0xFFFFFFFF;
    return m_heroIds[m_selectedHeroIdx];
}

void CTabHeroDlg::OnHeroClicked(UINT id) {
    int idx = static_cast<int>(id - IDC_PIC_HERO_1);
    if (idx >= 0 && idx < static_cast<int>(m_heroIds.size())) {
        m_selectedHeroIdx = idx;
        m_skillScroll = 0;
        LoadSelectedHero();
    }
}

void CTabHeroDlg::LoadSelectedHero() {
    for (int i = 0; i < 8; ++i) m_picHeroes[i].SetSelected(i == m_selectedHeroIdx);

    uint32_t hid = GetSelectedHeroId();
    if (hid == 0xFFFFFFFF) return;

    H3HeroInfo hi;
    if (!m_parent->Memory().ReadHeroInfo(hid, hi)) return;

    CString title;
    title.Format(L"%s - 参数", hi.name.empty() ? L"英雄" : hi.name.c_str());
    SetDlgItemTextW(IDC_STATIC_HERO_TITLE, title);

    SetEditInt(this, IDC_EDIT_ATK, hi.attack);
    SetEditInt(this, IDC_EDIT_DEF, hi.defense);
    SetEditInt(this, IDC_EDIT_PWR, hi.power);
    SetEditInt(this, IDC_EDIT_KNW, hi.knowledge);
    SetEditInt(this, IDC_EDIT_MANA, hi.mana);

    for (int slot = 0; slot < 7; ++slot) {
        m_armyTypes[slot] = hi.creatureType[slot];
        CString pic;
        if (m_armyTypes[slot] < 0) pic = L"BZ4294967295";
        else pic.Format(L"BZ%d", m_armyTypes[slot]);
        m_picArmy[slot].LoadFromResource(pic);
        SetEditInt(this, IDC_EDIT_CNT_1 + slot, (m_armyTypes[slot] == -1) ? 0 : hi.creatureCount[slot]);
    }

    RefreshSkillStrip(hi);
}

void CTabHeroDlg::RefreshSkillStrip(const H3HeroInfo& hi) {
    m_learnedSkillIndices.clear();
    // Order by slot number
    std::vector<std::pair<uint8_t, int>> ordered;
    for (int i = 0; i < 28; ++i) {
        if (hi.secSkillLevel[i] > 0 && hi.secSkillLevel[i] <= 3) {
            ordered.push_back({ hi.secSkillSlot[i], i });
        }
    }
    std::sort(ordered.begin(), ordered.end());
    for (const auto& p : ordered) m_learnedSkillIndices.push_back(p.second);

    int total = static_cast<int>(m_learnedSkillIndices.size());
    CString cntText;
    cntText.Format(L"%d/28", total);
    SetDlgItemTextW(IDC_STATIC_SKILL_CNT, cntText);

    if (m_skillScroll > (std::max)(0, total - 8)) m_skillScroll = (std::max)(0, total - 8);

    for (int i = 0; i < 8; ++i) {
        int pos = m_skillScroll + i;
        if (pos < total) {
            int sk = m_learnedSkillIndices[pos];
            uint8_t lvl = hi.secSkillLevel[sk];
            CString pic, lbl;
            pic.Format(L"JN%d%u", sk + 1, lvl);
            lbl.Format(L"%s\n%s", H3Data::SKILL_LEVELS[lvl], H3Data::SECONDARY_SKILLS[sk]);
            m_picSkills[i].LoadFromResource(pic);
            m_picSkills[i].ShowWindow(SW_SHOW);
            GetDlgItem(IDC_LBL_SKILL_1 + i)->ShowWindow(SW_SHOW);
            SetDlgItemTextW(IDC_LBL_SKILL_1 + i, lbl);
        } else {
            m_picSkills[i].Clear();
            m_picSkills[i].ShowWindow(SW_HIDE);
            GetDlgItem(IDC_LBL_SKILL_1 + i)->ShowWindow(SW_HIDE);
        }
    }
}

void CTabHeroDlg::OnApplyHeroPri() {
    if (!m_parent->EnsureInGame()) return;
    uint32_t hid = GetSelectedHeroId();
    if (hid == 0xFFFFFFFF) return;

    int atk = GetEditInt(this, IDC_EDIT_ATK);
    int def = GetEditInt(this, IDC_EDIT_DEF);
    int pwr = GetEditInt(this, IDC_EDIT_PWR);
    int knw = GetEditInt(this, IDC_EDIT_KNW);
    int mana = GetEditInt(this, IDC_EDIT_MANA);

    if (atk > 127 || def > 127 || pwr > 127 || knw > 127 || atk < 0 || def < 0 || pwr < 0 || knw < 0) {
        m_parent->SetStatus(L"错误：4项基本属性不能高于127");
        return;
    }
    if (mana < 0 || mana > 32700) {
        m_parent->SetStatus(L"错误：魔法值不能高于32700");
        return;
    }

    if (m_parent->Memory().WriteHeroPrimaryAndMana(hid,
            static_cast<int8_t>(atk), static_cast<int8_t>(def),
            static_cast<int8_t>(pwr), static_cast<int8_t>(knw),
            static_cast<uint16_t>(mana))) {
        m_parent->SetStatus(L"提示：修改属性成功");
    }
}

void CTabHeroDlg::OnLearnSpells() {
    if (!m_parent->EnsureInGame()) return;
    uint32_t hid = GetSelectedHeroId();
    if (hid == 0xFFFFFFFF) return;
    if (m_parent->Memory().LearnAllSpells(hid)) {
        m_parent->SetStatus(L"提示：已学会全部70种魔法");
    }
}

void CTabHeroDlg::OnAddArtifact() {
    if (!m_parent->EnsureInGame()) return;
    uint32_t hid = GetSelectedHeroId();
    if (hid == 0xFFFFFFFF) return;

    CArtifactPickerDlg dlg(this);
    if (dlg.DoModal() != IDOK) return;
    int32_t artId = dlg.GetSelectedArtifactId();
    if (artId < 0) return;

    if (m_parent->Memory().AddArtifactToBackpack(hid, artId)) {
        m_parent->SetStatus(L"提示：宝物已放入英雄背包");
    } else {
        m_parent->SetStatus(L"错误：英雄背包已满或写入失败");
    }
}

void CTabHeroDlg::OnArmyClicked(UINT id) {
    int slot = static_cast<int>(id - IDC_PIC_ARMY_1);
    if (slot < 0 || slot >= 7) return;

    CCreaturePickerDlg dlg(m_armyTypes[slot], this);
    if (dlg.DoModal() != IDOK) return;

    m_armyTypes[slot] = dlg.GetSelectedCreatureId();
    CString pic;
    if (m_armyTypes[slot] < 0) {
        pic = L"BZ4294967295";
        SetEditInt(this, IDC_EDIT_CNT_1 + slot, 0);
    } else {
        pic.Format(L"BZ%d", m_armyTypes[slot]);
        if (GetEditInt(this, IDC_EDIT_CNT_1 + slot) == 0) SetEditInt(this, IDC_EDIT_CNT_1 + slot, 100);
    }
    m_picArmy[slot].LoadFromResource(pic);
}

void CTabHeroDlg::OnApplyArmy() {
    if (!m_parent->EnsureInGame()) return;
    uint32_t hid = GetSelectedHeroId();
    if (hid == 0xFFFFFFFF) return;

    int32_t counts[7]{};
    for (int slot = 0; slot < 7; ++slot) {
        counts[slot] = (m_armyTypes[slot] == -1) ? 0 : GetEditInt(this, IDC_EDIT_CNT_1 + slot);
    }
    if (m_parent->Memory().WriteHeroArmy(hid, m_armyTypes, counts)) {
        m_parent->SetStatus(L"提示：修改兵种成功");
    }
}

void CTabHeroDlg::OnSkillClicked(UINT id) {
    if (!m_parent->EnsureInGame()) return;
    uint32_t hid = GetSelectedHeroId();
    if (hid == 0xFFFFFFFF) return;

    int pos = m_skillScroll + static_cast<int>(id - IDC_PIC_SKILL_1);
    if (pos < 0 || pos >= static_cast<int>(m_learnedSkillIndices.size())) return;

    int sk = m_learnedSkillIndices[pos];
    CString prompt;
    prompt.Format(L"确定删除辅助技能【%s】吗？", H3Data::SECONDARY_SKILLS[sk]);
    if (MessageBoxW(prompt, L"确认删除", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        if (m_parent->Memory().SetHeroSkill(hid, sk, 0)) {
            LoadSelectedHero();
            m_parent->SetStatus(L"提示：已删除辅助技能");
        }
    }
}

void CTabHeroDlg::OnSkillAdd() {
    if (!m_parent->EnsureInGame()) return;
    uint32_t hid = GetSelectedHeroId();
    if (hid == 0xFFFFFFFF) return;

    H3HeroInfo hi;
    if (!m_parent->Memory().ReadHeroInfo(hid, hi)) return;
    std::vector<int> unlearned;
    for (int i = 0; i < 28; ++i) {
        if (hi.secSkillLevel[i] == 0) unlearned.push_back(i);
    }
    if (unlearned.empty()) {
        m_parent->SetStatus(L"提示：该英雄已学满全部28项辅助技能");
        return;
    }

    CSkillPickerDlg dlg(unlearned, this);
    if (dlg.DoModal() != IDOK) return;

    if (m_parent->Memory().SetHeroSkill(hid, dlg.GetSkillIdx(), static_cast<uint8_t>(dlg.GetSkillLevel()))) {
        LoadSelectedHero();
        m_parent->SetStatus(L"提示：添加辅助技能成功");
    }
}

void CTabHeroDlg::OnSkillPrev() {
    if (m_skillScroll > 0) {
        m_skillScroll--;
        LoadSelectedHero();
    }
}

void CTabHeroDlg::OnSkillNext() {
    if (m_skillScroll + 8 < static_cast<int>(m_learnedSkillIndices.size())) {
        m_skillScroll++;
        LoadSelectedHero();
    }
}

// ============================================================================
// CTabTownDlg (matches H3alter03.gif)
// ============================================================================
CTabTownDlg::CTabTownDlg(CMainDlg* parent)
    : CDialogEx(IDD_TAB_TOWN, parent), m_parent(parent) {}

BEGIN_MESSAGE_MAP(CTabTownDlg, CDialogEx)
    ON_CONTROL_RANGE(STN_CLICKED, IDC_PIC_TOWN_1, IDC_PIC_TOWN_8, &CTabTownDlg::OnTownClicked)
    ON_STN_CLICKED(IDC_PIC_GRAIL, &CTabTownDlg::OnGrailClicked)
    ON_BN_CLICKED(IDC_BTN_TOWN_BASIC, &CTabTownDlg::OnBuildBasic)
    ON_BN_CLICKED(IDC_BTN_TOWN_ADV, &CTabTownDlg::OnBuildAdv)
    ON_BN_CLICKED(IDC_BTN_TOWN_DEL, &CTabTownDlg::OnDeleteAll)
    ON_BN_CLICKED(IDC_BTN_TOWN_UNLOCK, &CTabTownDlg::OnUnlockAll)
    ON_BN_CLICKED(IDC_BTN_TOWN_MAGE, &CTabTownDlg::OnBuildMage)
    ON_BN_CLICKED(IDC_BTN_TOWN_OWNER, &CTabTownDlg::OnTransferOwner)
    ON_BN_CLICKED(IDC_BTN_TOWN_CRE_ADD, &CTabTownDlg::OnCreAdd)
    ON_BN_CLICKED(IDC_BTN_TOWN_CRE_SUB, &CTabTownDlg::OnCreSub)
    ON_CONTROL_RANGE(STN_CLICKED, IDC_PIC_FACTION_0, IDC_PIC_FACTION_8, &CTabTownDlg::OnFactionClicked)
END_MESSAGE_MAP()

BOOL CTabTownDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();

    for (int i = 0; i < 8; ++i) m_picTowns[i].SubclassDlgItem(IDC_PIC_TOWN_1 + i, this);
    m_picGrail.SubclassDlgItem(IDC_PIC_GRAIL, this);
    for (int i = 0; i < 7; ++i) {
        m_picGrowth[i].SubclassDlgItem(IDC_PIC_GROWTH_1 + i, this);
        CString g;
        g.Format(L"GUANWU%d", i + 1);
        m_picGrowth[i].LoadFromResource(g);
    }
    for (int i = 0; i < 9; ++i) {
        m_picFactions[i].SubclassDlgItem(IDC_PIC_FACTION_0 + i, this);
        CString f;
        f.Format(L"CHENG%d", i);
        m_picFactions[i].LoadFromResource(f);
    }
    return TRUE;
}

void CTabTownDlg::RefreshData() {
    m_parent->Memory().ReadPlayerTownIds(m_parent->GetSelectedPlayer(), m_townIds);

    for (int i = 0; i < 8; ++i) {
        if (i < static_cast<int>(m_townIds.size())) {
            H3TownInfo ti;
            m_parent->Memory().ReadTownInfo(m_townIds[i], ti);
            CString pic;
            pic.Format(L"CHENG%u", (ti.faction < 9) ? ti.faction : 0);
            m_picTowns[i].LoadFromResource(pic);
            m_picTowns[i].ShowWindow(SW_SHOW);
            GetDlgItem(IDC_LBL_TOWN_1 + i)->ShowWindow(SW_SHOW);
            CString lbl;
            lbl.Format(L"城镇 #%u", m_townIds[i]);
            SetDlgItemTextW(IDC_LBL_TOWN_1 + i, lbl);
        } else {
            m_picTowns[i].Clear();
            m_picTowns[i].ShowWindow(SW_HIDE);
            GetDlgItem(IDC_LBL_TOWN_1 + i)->ShowWindow(SW_HIDE);
        }
    }

    if (!m_townIds.empty()) {
        if (m_selectedTownIdx < 0 || m_selectedTownIdx >= static_cast<int>(m_townIds.size())) {
            m_selectedTownIdx = 0;
        }
        LoadSelectedTown();
    } else {
        SetDlgItemTextW(IDC_STATIC_TOWN_TITLE, L"当前玩家暂无城镇");
        m_picGrail.Clear();
    }
}

int CTabTownDlg::GetSelectedTownId() const {
    if (m_selectedTownIdx < 0 || m_selectedTownIdx >= static_cast<int>(m_townIds.size())) return -1;
    return m_townIds[m_selectedTownIdx];
}

void CTabTownDlg::OnTownClicked(UINT id) {
    int idx = static_cast<int>(id - IDC_PIC_TOWN_1);
    if (idx >= 0 && idx < static_cast<int>(m_townIds.size())) {
        m_selectedTownIdx = idx;
        LoadSelectedTown();
    }
}

void CTabTownDlg::LoadSelectedTown() {
    for (int i = 0; i < 8; ++i) m_picTowns[i].SetSelected(i == m_selectedTownIdx);

    int tid = GetSelectedTownId();
    if (tid < 0) return;

    H3TownInfo ti;
    if (!m_parent->Memory().ReadTownInfo(static_cast<uint8_t>(tid), ti)) return;

    const wchar_t* fac = (ti.faction < 9) ? H3Data::TOWN_FACTIONS[ti.faction] : L"未知";
    CString title;
    title.Format(L"城镇 #%d（%s）", tid, fac);
    SetDlgItemTextW(IDC_STATIC_TOWN_TITLE, title);

    uint8_t fIdx = (ti.faction < 9) ? ti.faction : 0;
    CString grailPic;
    grailPic.Format(ti.infiniteBuildFlag ? L"YSHEN%u" : L"NSHEN%u", fIdx);
    m_picGrail.LoadFromResource(grailPic);

    for (int i = 0; i < 7; ++i) {
        SetEditInt(this, IDC_LBL_GROWTH_1 + i, ti.creatureGrowth[i]);
    }
    for (int i = 0; i < 9; ++i) {
        m_picFactions[i].SetSelected(i == ti.faction);
    }
}

void CTabTownDlg::OnGrailClicked() {
    if (!m_parent->EnsureInGame()) return;
    int tid = GetSelectedTownId();
    if (tid < 0) return;
    if (m_parent->Memory().ToggleTownInfiniteBuild(static_cast<uint8_t>(tid))) {
        LoadSelectedTown();
        m_parent->SetStatus(L"提示：已切换战神像（神器）状态");
    }
}

void CTabTownDlg::OnBuildBasic() {
    if (!m_parent->EnsureInGame()) return;
    int tid = GetSelectedTownId();
    if (tid < 0) return;
    if (m_parent->Memory().BuildAllBasicBuildings(static_cast<uint8_t>(tid))) {
        m_parent->SetStatus(L"提示：已建造所有初级建筑");
    }
}

void CTabTownDlg::OnBuildAdv() {
    if (!m_parent->EnsureInGame()) return;
    int tid = GetSelectedTownId();
    if (tid < 0) return;
    if (m_parent->Memory().BuildAllAdvancedBuildings(static_cast<uint8_t>(tid))) {
        m_parent->SetStatus(L"提示：已建造所有高级建筑");
    }
}

void CTabTownDlg::OnDeleteAll() {
    if (!m_parent->EnsureInGame()) return;
    int tid = GetSelectedTownId();
    if (tid < 0) return;
    if (m_parent->Memory().DeleteAllBuildings(static_cast<uint8_t>(tid))) {
        m_parent->SetStatus(L"提示：已删除所有建筑");
    }
}

void CTabTownDlg::OnUnlockAll() {
    if (!m_parent->EnsureInGame()) return;
    int tid = GetSelectedTownId();
    if (tid < 0) return;
    if (m_parent->Memory().UnlockAllTownBuildings(static_cast<uint8_t>(tid))) {
        m_parent->SetStatus(L"提示：已去除建筑限制");
    }
}

void CTabTownDlg::OnBuildMage() {
    if (!m_parent->EnsureInGame()) return;
    int tid = GetSelectedTownId();
    if (tid < 0) return;
    if (m_parent->Memory().BuildMageGuildMax(static_cast<uint8_t>(tid))) {
        m_parent->SetStatus(L"提示：魔法行会增加魔法成功");
    }
}

void CTabTownDlg::OnTransferOwner() {
    if (!m_parent->EnsureInGame()) return;
    int tid = GetSelectedTownId();
    if (tid < 0) return;

    CColorPickerDlg dlg(this);
    if (dlg.DoModal() != IDOK) return;
    uint8_t newOwner = dlg.GetSelectedOwner();
    uint8_t oldOwner = m_parent->GetSelectedPlayer();
    if (newOwner == oldOwner) return;

    if (m_parent->Memory().TransferTownOwner(static_cast<uint8_t>(tid), oldOwner, newOwner)) {
        RefreshData();
        CString msg;
        if (newOwner < 8) msg.Format(L"提示：城镇已转移给 %s", H3Data::PLAYER_COLORS[newOwner]);
        else msg = L"提示：城镇已设为中立";
        m_parent->SetStatus(msg);
    }
}

void CTabTownDlg::OnCreAdd() {
    if (!m_parent->EnsureInGame()) return;
    int tid = GetSelectedTownId();
    if (tid < 0) return;
    if (m_parent->Memory().AdjustTownCreatures(static_cast<uint8_t>(tid), true)) {
        LoadSelectedTown();
        m_parent->SetStatus(L"提示：增加生长率成功");
    }
}

void CTabTownDlg::OnCreSub() {
    if (!m_parent->EnsureInGame()) return;
    int tid = GetSelectedTownId();
    if (tid < 0) return;
    if (m_parent->Memory().AdjustTownCreatures(static_cast<uint8_t>(tid), false)) {
        LoadSelectedTown();
        m_parent->SetStatus(L"提示：减少生长率成功");
    }
}

void CTabTownDlg::OnFactionClicked(UINT id) {
    if (!m_parent->EnsureInGame()) return;
    int tid = GetSelectedTownId();
    if (tid < 0) return;
    uint8_t newFaction = static_cast<uint8_t>(id - IDC_PIC_FACTION_0);
    if (m_parent->Memory().ChangeTownFaction(static_cast<uint8_t>(tid), newFaction)) {
        RefreshData();
        m_parent->SetStatus(L"提示：修改城镇类型成功");
    }
}

// ============================================================================
// CTabAboutDlg
// ============================================================================
CTabAboutDlg::CTabAboutDlg(CWnd* parent)
    : CDialogEx(IDD_TAB_ABOUT, parent) {}

BEGIN_MESSAGE_MAP(CTabAboutDlg, CDialogEx)
END_MESSAGE_MAP()

BOOL CTabAboutDlg::OnInitDialog() {
    CDialogEx::OnInitDialog();
    SetDlgItemTextW(IDC_EDIT_ABOUT_INFO,
        L"英雄无敌3超级作弊器 V1.4 (VS2022 MFC 原版复刻)\r\n\r\n"
        L"1. 兵种数量最多可设置到 2147483647，但建议适可而止以免游戏溢出。\r\n"
        L"2. 资源与黄金最高可设置到 2147483647，4 项基本属性最高 127，魔法值最高 32700。\r\n"
        L"3. 支持查看并修改其他敌方玩家的数据、英雄、部队、辅助技能、宝物与城镇信息。\r\n"
        L"4. 点击英雄部队图标可弹窗选择兵种；点击“添加宝物”可弹窗预览宝物样式与属性。\r\n"
        L"5. 城镇页面点击战神像可切换神器，点击底部城镇图标可直接切换城镇种族。");
    return TRUE;
}
