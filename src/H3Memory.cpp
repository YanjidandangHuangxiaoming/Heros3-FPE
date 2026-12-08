#include "H3Memory.h"
#include <tlhelp32.h>
#include <algorithm>
#include <cstring>

CH3Memory::~CH3Memory() {
    Detach();
}

void CH3Memory::Detach() {
    if (m_hProcess) {
        ::CloseHandle(m_hProcess);
        m_hProcess = nullptr;
    }
    m_pid = 0;
    m_basePtr = 0;
    m_townBasePtr = 0;
}

bool CH3Memory::IsAttached() const {
    if (!m_hProcess) return false;
    return ::WaitForSingleObject(m_hProcess, 0) == WAIT_TIMEOUT;
}

bool CH3Memory::Attach() {
    if (IsAttached()) return true;
    Detach();
    m_lastError = 0;

    DWORD pid = 0;
    HANDLE snap = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe{};
        pe.dwSize = sizeof(pe);
        if (::Process32FirstW(snap, &pe)) {
            do {
                if (_wcsicmp(pe.szExeFile, L"Heroes3.exe") == 0) {
                    pid = pe.th32ProcessID;
                    break;
                }
            } while (::Process32NextW(snap, &pe));
        }
        ::CloseHandle(snap);
    }

    if (!pid) {
        // Fallback: try known window titles
        HWND hwnd = ::FindWindowW(nullptr, L"魔法门之英雄无敌III");
        if (!hwnd) hwnd = ::FindWindowW(nullptr, L"Heroes of Might and Magic III");
        if (hwnd) ::GetWindowThreadProcessId(hwnd, &pid);
    }

    if (!pid) return false;

    HANDLE hProc = ::OpenProcess(
        PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | SYNCHRONIZE,
        FALSE, pid);
    if (!hProc) {
        m_lastError = ::GetLastError();
        return false;
    }

    m_pid = pid;
    m_hProcess = hProc;
    return true;
}

bool CH3Memory::RefreshPointers(bool& outInGame) {
    outInGame = false;
    if (!Attach()) return false;

    uint8_t inMenu = 1;
    if (!ReadMem(ADDR_IN_MENU, inMenu)) {
        Detach();
        return false;
    }
    if (inMenu != 0) return true;

    uint32_t base = 0;
    if (!ReadMem(ADDR_MAIN_STRUCT, base) || base == 0) return true;

    uint32_t townBase = 0;
    ReadMem(base + OFF_TOWNS_PTR, townBase);

    uint8_t curPlayer = 0;
    ReadMem(ADDR_CURRENT_PLAYER, curPlayer);

    m_basePtr = base;
    m_townBasePtr = townBase;
    m_currentPlayer = curPlayer;
    outInGame = true;
    return true;
}

std::wstring CH3Memory::Ansi936ToWide(const char* s, size_t maxLen) {
    size_t len = strnlen(s, maxLen);
    if (len == 0) return L"";
    int wlen = ::MultiByteToWideChar(936, 0, s, static_cast<int>(len), nullptr, 0);
    if (wlen <= 0) return L"";
    std::wstring res(wlen, L'\0');
    ::MultiByteToWideChar(936, 0, s, static_cast<int>(len), &res[0], wlen);
    return res;
}

bool CH3Memory::ReadVisionFlag(uint8_t& val) const {
    if (!m_basePtr) return false;
    return ReadMem(static_cast<uint32_t>(static_cast<int32_t>(m_basePtr) + OFF_VISION_FLAG), val);
}

bool CH3Memory::WriteVisionFlag(uint8_t val) const {
    if (!m_basePtr) return false;
    return WriteMem(static_cast<uint32_t>(static_cast<int32_t>(m_basePtr) + OFF_VISION_FLAG), val);
}

bool CH3Memory::RevealFullMap() const {
    if (!m_hProcess || !m_basePtr) return false;

    // Remote shellcode replicating H3alter1.4.exe @ 0x00485104:
    // pushad
    // push 1
    // push 0xB4
    // mov eax, [0x0082B0B4]
    // push eax
    // push 0
    // push 0x1E
    // push 0x1E
    // mov ecx, [0x00826D40]
    // mov ebx, 0x00407536
    // call ebx
    // popad
    // mov ebx, 0x00594EA9
    // jmp ebx
    uint8_t code[] = {
        0x60,                               // pushad
        0x6A, 0x01,                         // push 1
        0x68, 0xB4, 0x00, 0x00, 0x00,       // push 0xB4
        0xA1, 0xB4, 0xB0, 0x82, 0x00,       // mov eax, [0082B0B4h]
        0x50,                               // push eax
        0x6A, 0x00,                         // push 0
        0x6A, 0x1E,                         // push 0x1E
        0x6A, 0x1E,                         // push 0x1E
        0x8B, 0x0D, 0x40, 0x6D, 0x82, 0x00, // mov ecx, [00826D40h]
        0xBB, 0x36, 0x75, 0x40, 0x00,       // mov ebx, 00407536h
        0xFF, 0xD3,                         // call ebx
        0x61,                               // popad
        0xBB, 0xA9, 0x4E, 0x59, 0x00,       // mov ebx, 00594EA9h
        0xFF, 0xE3                          // jmp ebx
    };

    LPVOID remoteMem = ::VirtualAllocEx(m_hProcess, nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!remoteMem) return false;

    SIZE_T wr = 0;
    BOOL ok = ::WriteProcessMemory(m_hProcess, remoteMem, code, sizeof(code), &wr);
    if (ok) {
        HANDLE hThread = ::CreateRemoteThread(m_hProcess, nullptr, 0,
            reinterpret_cast<LPTHREAD_START_ROUTINE>(remoteMem), nullptr, 0, nullptr);
        if (hThread) {
            ::WaitForSingleObject(hThread, 2000);
            ::CloseHandle(hThread);
        } else {
            ok = FALSE;
        }
    }
    ::VirtualFreeEx(m_hProcess, remoteMem, 0, MEM_RELEASE);
    return ok != FALSE;
}

bool CH3Memory::ReadDate(H3Date& date) const {
    if (!m_basePtr) return false;
    return ReadMem(m_basePtr + OFF_DATE_DAY, date.day) &&
           ReadMem(m_basePtr + OFF_DATE_WEEK, date.week) &&
           ReadMem(m_basePtr + OFF_DATE_MONTH, date.month);
}

bool CH3Memory::WriteDate(const H3Date& date) const {
    if (!m_basePtr) return false;
    return WriteMem(m_basePtr + OFF_DATE_DAY, date.day) &&
           WriteMem(m_basePtr + OFF_DATE_WEEK, date.week) &&
           WriteMem(m_basePtr + OFF_DATE_MONTH, date.month);
}

bool CH3Memory::ReadResources(uint8_t playerIdx, H3Resources& res) const {
    if (!m_basePtr || playerIdx >= 8) return false;
    return ReadMem(m_basePtr + OFF_PLAYER_RES + playerIdx * PLAYER_STRIDE, res);
}

bool CH3Memory::WriteResources(uint8_t playerIdx, const H3Resources& res) const {
    if (!m_basePtr || playerIdx >= 8) return false;
    return WriteMem(m_basePtr + OFF_PLAYER_RES + playerIdx * PLAYER_STRIDE, res);
}

bool CH3Memory::ReadPlayerHeroIds(uint8_t playerIdx, std::vector<uint32_t>& heroIds) const {
    heroIds.clear();
    if (!m_basePtr || playerIdx >= 8) return false;
    uint8_t cnt = 0;
    if (!ReadMem(m_basePtr + OFF_PLAYER_HERO_CNT + playerIdx * PLAYER_STRIDE, cnt)) return false;
    if (cnt > 8) cnt = 8;
    for (uint8_t i = 0; i < cnt; ++i) {
        uint32_t hid = 0xFFFFFFFF;
        if (ReadMem(m_basePtr + OFF_PLAYER_HERO_IDS + playerIdx * PLAYER_STRIDE + i * 4, hid) && hid < 200) {
            heroIds.push_back(hid);
        }
    }
    return true;
}

bool CH3Memory::ReadPlayerTownIds(uint8_t playerIdx, std::vector<uint8_t>& townIds) const {
    townIds.clear();
    if (!m_basePtr || playerIdx >= 8) return false;
    uint8_t cnt = 0;
    if (!ReadMem(m_basePtr + OFF_PLAYER_TOWN_CNT + playerIdx * PLAYER_STRIDE, cnt)) return false;
    if (cnt > 48) cnt = 48;
    for (uint8_t i = 0; i < cnt; ++i) {
        uint8_t tid = 0xFF;
        if (ReadMem(m_basePtr + OFF_PLAYER_TOWN_IDS + playerIdx * PLAYER_STRIDE + i, tid)) {
            townIds.push_back(tid);
        }
    }
    return true;
}

bool CH3Memory::ReadHeroInfo(uint32_t heroId, H3HeroInfo& info) const {
    if (!m_basePtr || heroId >= 200) return false;
    uint32_t off = heroId * HERO_STRIDE;
    info.id = heroId;

    char nameBuf[16]{};
    SIZE_T rd = 0;
    ::ReadProcessMemory(m_hProcess, reinterpret_cast<LPCVOID>(m_basePtr + OFF_HERO_NAME + off), nameBuf, 13, &rd);
    info.name = Ansi936ToWide(nameBuf, 13);

    ReadMem(m_basePtr + OFF_HERO_MANA + off, info.mana);
    info.movement = 0;
    ::ReadProcessMemory(m_hProcess, reinterpret_cast<LPCVOID>(m_basePtr + OFF_HERO_MOVE + off), &info.movement, 3, &rd);

    int8_t pri[4]{};
    ReadMem(m_basePtr + OFF_HERO_PRIMARY + off, pri);
    info.attack = pri[0];
    info.defense = pri[1];
    info.power = pri[2];
    info.knowledge = pri[3];

    ReadMem(m_basePtr + OFF_HERO_ARMY_TYPE + off, info.creatureType);
    ReadMem(m_basePtr + OFF_HERO_ARMY_CNT + off, info.creatureCount);
    ReadMem(m_basePtr + OFF_HERO_SKILL_LVL + off, info.secSkillLevel);
    ReadMem(m_basePtr + OFF_HERO_SKILL_SLOT + off, info.secSkillSlot);
    ReadMem(m_basePtr + OFF_HERO_SKILL_CNT + off, info.secSkillCount);
    return true;
}

bool CH3Memory::WriteHeroPrimaryAndMana(uint32_t heroId, int8_t atk, int8_t def, int8_t pwr, int8_t knw, uint16_t mana) const {
    if (!m_basePtr || heroId >= 200) return false;
    uint32_t off = heroId * HERO_STRIDE;
    int8_t pri[4] = { atk, def, pwr, knw };
    return WriteMem(m_basePtr + OFF_HERO_PRIMARY + off, pri) &&
           WriteMem(m_basePtr + OFF_HERO_MANA + off, mana);
}

bool CH3Memory::WriteHeroArmy(uint32_t heroId, const int32_t types[7], const int32_t counts[7]) const {
    if (!m_basePtr || heroId >= 200) return false;
    uint32_t off = heroId * HERO_STRIDE;
    SIZE_T wr = 0;
    BOOL ok1 = ::WriteProcessMemory(m_hProcess, reinterpret_cast<LPVOID>(m_basePtr + OFF_HERO_ARMY_TYPE + off), types, sizeof(int32_t) * 7, &wr);
    BOOL ok2 = ::WriteProcessMemory(m_hProcess, reinterpret_cast<LPVOID>(m_basePtr + OFF_HERO_ARMY_CNT + off), counts, sizeof(int32_t) * 7, &wr);
    return ok1 && ok2;
}

bool CH3Memory::SetHeroSkill(uint32_t heroId, int skillIdx, uint8_t newLevel) const {
    if (!m_basePtr || heroId >= 200 || skillIdx < 0 || skillIdx >= 28) return false;
    uint32_t off = heroId * HERO_STRIDE;

    uint8_t lvls[28]{}, slots[28]{}, cnt = 0;
    ReadMem(m_basePtr + OFF_HERO_SKILL_LVL + off, lvls);
    ReadMem(m_basePtr + OFF_HERO_SKILL_SLOT + off, slots);
    ReadMem(m_basePtr + OFF_HERO_SKILL_CNT + off, cnt);

    if (newLevel == 0) {
        if (lvls[skillIdx] == 0) return true;
        uint8_t removedSlot = slots[skillIdx];
        lvls[skillIdx] = 0;
        slots[skillIdx] = 0;
        if (cnt > 0) cnt--;
        for (int i = 0; i < 28; ++i) {
            if (slots[i] > removedSlot) slots[i]--;
        }
    } else {
        if (lvls[skillIdx] == 0) {
            cnt++;
            slots[skillIdx] = cnt;
        }
        lvls[skillIdx] = newLevel;
    }

    return WriteMem(m_basePtr + OFF_HERO_SKILL_LVL + off, lvls) &&
           WriteMem(m_basePtr + OFF_HERO_SKILL_SLOT + off, slots) &&
           WriteMem(m_basePtr + OFF_HERO_SKILL_CNT + off, cnt);
}

bool CH3Memory::LearnAllSpells(uint32_t heroId) const {
    if (!m_basePtr || heroId >= 200) return false;
    uint8_t spells[70];
    std::fill(std::begin(spells), std::end(spells), static_cast<uint8_t>(1));
    return WriteMem(m_basePtr + OFF_HERO_SPELLS + heroId * HERO_STRIDE, spells);
}

bool CH3Memory::AddArtifactToBackpack(uint32_t heroId, int32_t artifactId) const {
    if (!m_basePtr || heroId >= 200) return false;
    uint32_t base = m_basePtr + OFF_HERO_BACKPACK + heroId * HERO_STRIDE;
    for (int i = 0; i < 64; ++i) {
        int32_t cur = -1;
        if (ReadMem(base + i * 8, cur) && cur == -1) {
            return WriteMem(base + i * 8, artifactId);
        }
    }
    return false;
}

void CH3Memory::TickInfiniteMovement(uint8_t playerIdx) const {
    std::vector<uint32_t> hids;
    if (!ReadPlayerHeroIds(playerIdx, hids)) return;
    for (uint32_t hid : hids) {
        uint32_t mv = 0;
        SIZE_T rd = 0;
        uint32_t addr = m_basePtr + OFF_HERO_MOVE + hid * HERO_STRIDE;
        if (::ReadProcessMemory(m_hProcess, reinterpret_cast<LPCVOID>(addr), &mv, 3, &rd) && mv < 0xFFFF) {
            uint8_t fullMv[3] = { 0xFF, 0xFF, 0x7E };
            SIZE_T wr = 0;
            ::WriteProcessMemory(m_hProcess, reinterpret_cast<LPVOID>(addr), fullMv, 3, &wr);
        }
    }
}

void CH3Memory::TickInfiniteFlight(uint8_t playerIdx) const {
    std::vector<uint32_t> hids;
    if (!ReadPlayerHeroIds(playerIdx, hids)) return;
    for (uint32_t hid : hids) {
        uint32_t fl = 0;
        uint32_t addr = m_basePtr + OFF_HERO_FLIGHT + hid * HERO_STRIDE;
        if (ReadMem(addr, fl) && fl > 4) {
            uint32_t val = 3;
            WriteMem(addr, val);
        }
    }
}

void CH3Memory::TickInfiniteBuild(uint8_t playerIdx) const {
    std::vector<uint8_t> tids;
    if (!m_townBasePtr || !ReadPlayerTownIds(playerIdx, tids)) return;
    for (uint8_t tid : tids) {
        uint8_t zero = 0;
        WriteMem(m_townBasePtr + tid * TOWN_STRIDE + 0x02, zero);
    }
}

bool CH3Memory::ReadTownInfo(uint8_t townId, H3TownInfo& info) const {
    if (!m_townBasePtr) return false;
    uint32_t tAddr = m_townBasePtr + townId * TOWN_STRIDE;
    info.id = townId;
    ReadMem(tAddr + 0x01, info.owner);
    ReadMem(tAddr + 0x02, info.builtToday);
    ReadMem(tAddr + 0x04, info.faction);
    ReadMem(tAddr + 0x14, info.mageGuildLevel);
    uint8_t b153 = 0;
    ReadMem(tAddr + 0x153, b153);
    info.infiniteBuildFlag = (b153 & 0x04) != 0;
    ReadMem(tAddr + 0x118, info.creatureGrowth);
    return true;
}

bool CH3Memory::ToggleTownInfiniteBuild(uint8_t townId) const {
    if (!m_townBasePtr) return false;
    uint32_t tAddr = m_townBasePtr + townId * TOWN_STRIDE;
    uint8_t b153 = 0, b15B = 0;
    if (!ReadMem(tAddr + 0x153, b153) || !ReadMem(tAddr + 0x15B, b15B)) return false;
    if ((b153 & 0x04) == 0) {
        b153 += 4;
        b15B += 4;
    } else {
        b153 -= 4;
        b15B -= 4;
    }
    return WriteMem(tAddr + 0x153, b153) && WriteMem(tAddr + 0x15B, b15B);
}

bool CH3Memory::UnlockAllTownBuildings(uint8_t townId) const {
    if (!m_townBasePtr) return false;
    uint32_t tAddr = m_townBasePtr + townId * TOWN_STRIDE;
    uint8_t ff[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
    return WriteMem(tAddr + 0x160, ff);
}

bool CH3Memory::BuildAllBasicBuildings(uint8_t townId) const {
    if (!m_townBasePtr) return false;
    uint32_t tAddr = m_townBasePtr + townId * TOWN_STRIDE;
    uint8_t b153 = 0, b15B = 0;
    if (!ReadMem(tAddr + 0x153, b153) || !ReadMem(tAddr + 0x15B, b15B)) return false;
    uint8_t grail1 = b153 & 0x04;
    uint8_t grail2 = b15B & 0x04;
    uint8_t b1[6] = { 0x22, 0x51, 0x83, 0xD8, 0x1F, 0x00 };
    uint8_t b2[6] = { 0xA3, 0x5D, 0x83, 0xD8, 0x1F, 0x00 };
    b1[3] |= grail1;
    b2[3] |= grail2;
    WriteMem(tAddr + 0x150, b1);
    WriteMem(tAddr + 0x158, b2);
    uint8_t mageLvl = 2;
    WriteMem(tAddr + 0x14, mageLvl);
    uint8_t spells[5] = { 5, 4, 0, 0, 0 };
    WriteMem(tAddr + 0xBC, spells);
    return true;
}

bool CH3Memory::BuildAllAdvancedBuildings(uint8_t townId) const {
    if (!m_townBasePtr) return false;
    uint32_t tAddr = m_townBasePtr + townId * TOWN_STRIDE;
    uint8_t faction = 0, b153 = 0, b15B = 0;
    if (!ReadMem(tAddr + 0x04, faction) || !ReadMem(tAddr + 0x153, b153) || !ReadMem(tAddr + 0x15B, b15B)) return false;
    uint8_t grail1 = b153 & 0x04;
    uint8_t grail2 = b15B & 0x04;
    uint32_t v1 = 0x3AEBE270u;
    uint32_t v2 = 0xFBEFFFFFu;
    uint8_t mageLvl = 5;
    uint8_t maxSp = 5;
    if (faction == 0) { v1 = 0x3AEBE268u; v2 = 0xFBEFFFEFu; mageLvl = 4; }
    else if (faction == 6 || faction == 7) { v1 = 0x3AEBE264u; v2 = 0xFBEFFFE7u; mageLvl = 3; }
    else if (faction == 2) { maxSp = 6; }

    uint8_t b1[6]{}, b2[6]{};
    memcpy(b1, &v1, 4); b1[4] = 0xE0; b1[5] = 0x0F;
    memcpy(b2, &v2, 4); b2[4] = 0xFF; b2[5] = 0x0F;
    b1[3] |= grail1;
    b2[3] |= grail2;
    WriteMem(tAddr + 0x150, b1);
    WriteMem(tAddr + 0x158, b2);
    WriteMem(tAddr + 0x14, mageLvl);
    uint8_t spells[5]{};
    for (uint8_t i = 0; i < mageLvl; ++i) spells[i] = maxSp - i;
    WriteMem(tAddr + 0xBC, spells);
    return true;
}

bool CH3Memory::DeleteAllBuildings(uint8_t townId) const {
    if (!m_townBasePtr) return false;
    uint32_t tAddr = m_townBasePtr + townId * TOWN_STRIDE;
    uint8_t b153 = 0, b15B = 0;
    if (!ReadMem(tAddr + 0x153, b153) || !ReadMem(tAddr + 0x15B, b15B)) return false;
    uint8_t b1[6] = { 0x00, 0x04, 0x00, static_cast<uint8_t>(b153 & 0x04), 0x00, 0x00 };
    uint8_t b2[6] = { 0x00, 0x04, 0x00, static_cast<uint8_t>(b15B & 0x04), 0x00, 0x00 };
    WriteMem(tAddr + 0x150, b1);
    WriteMem(tAddr + 0x158, b2);
    uint8_t zero = 0;
    WriteMem(tAddr + 0x14, zero);
    uint8_t spells[5]{};
    WriteMem(tAddr + 0xBC, spells);
    return true;
}

bool CH3Memory::ChangeTownFaction(uint8_t townId, uint8_t newFaction) const {
    if (!m_townBasePtr || newFaction >= 9) return false;
    return WriteMem(m_townBasePtr + townId * TOWN_STRIDE + 0x04, newFaction);
}

bool CH3Memory::BuildMageGuildMax(uint8_t townId) const {
    if (!m_townBasePtr) return false;
    uint32_t tAddr = m_townBasePtr + townId * TOWN_STRIDE;
    uint8_t faction = 0;
    if (!ReadMem(tAddr + 0x04, faction)) return false;

    uint8_t maxLevel = 5;
    if (faction == 0) maxLevel = 4;            // Castle
    else if (faction == 6 || faction == 7) maxLevel = 3; // Stronghold / Fortress

    uint8_t spellCounts[5] = { 6, 5, 4, 3, 2 };
    for (uint8_t i = 0; i < maxLevel; ++i) {
        WriteMem(tAddr + 0xBC + i, spellCounts[i]);
    }
    return true;
}

bool CH3Memory::AdjustTownCreatures(uint8_t townId, bool increase) const {
    if (!m_townBasePtr) return false;
    uint32_t tAddr = m_townBasePtr + townId * TOWN_STRIDE;
    static constexpr int32_t deltas[7] = { 14, 10, 8, 4, 3, 2, 1 };
    int32_t vals[14]{};
    if (!ReadMem(tAddr + 0x118, vals)) return false;
    for (int i = 0; i < 7; ++i) {
        int32_t v = increase ? (vals[i] + deltas[i]) : (std::max)(0, vals[i] - deltas[i]);
        vals[i] = v;
        vals[i + 7] = v;
    }
    return WriteMem(tAddr + 0x118, vals);
}

bool CH3Memory::TransferTownOwner(uint8_t townId, uint8_t oldOwner, uint8_t newOwner) const {
    if (!m_basePtr || !m_townBasePtr || oldOwner >= 8) return false;
    uint8_t tAddrOwner = (newOwner == 0x64) ? 0xFF : newOwner;
    if (!WriteMem(m_townBasePtr + townId * TOWN_STRIDE + 0x01, tAddrOwner)) return false;

    // Remove from oldOwner town list
    uint8_t oldCnt = 0;
    uint32_t oldCntAddr = m_basePtr + OFF_PLAYER_TOWN_CNT + oldOwner * PLAYER_STRIDE;
    uint32_t oldListAddr = m_basePtr + OFF_PLAYER_TOWN_IDS + oldOwner * PLAYER_STRIDE;
    if (ReadMem(oldCntAddr, oldCnt) && oldCnt > 0) {
        uint8_t list[48]{};
        SIZE_T rd = 0;
        ::ReadProcessMemory(m_hProcess, reinterpret_cast<LPCVOID>(oldListAddr), list, oldCnt, &rd);
        int writeIdx = 0;
        bool removed = false;
        for (int i = 0; i < oldCnt; ++i) {
            if (!removed && list[i] == townId) {
                removed = true;
                continue;
            }
            list[writeIdx++] = list[i];
        }
        if (removed) {
            uint8_t newOldCnt = static_cast<uint8_t>(oldCnt - 1);
            WriteMem(oldCntAddr, newOldCnt);
            SIZE_T wr = 0;
            ::WriteProcessMemory(m_hProcess, reinterpret_cast<LPVOID>(oldListAddr), list, newOldCnt, &wr);
        }
    }

    // Add to newOwner town list (if not neutral)
    if (newOwner < 8) {
        uint8_t newCnt = 0;
        uint32_t newCntAddr = m_basePtr + OFF_PLAYER_TOWN_CNT + newOwner * PLAYER_STRIDE;
        uint32_t newListAddr = m_basePtr + OFF_PLAYER_TOWN_IDS + newOwner * PLAYER_STRIDE;
        if (ReadMem(newCntAddr, newCnt) && newCnt < 48) {
            WriteMem(newListAddr + newCnt, townId);
            uint8_t incCnt = static_cast<uint8_t>(newCnt + 1);
            WriteMem(newCntAddr, incCnt);
        }
    }
    return true;
}
