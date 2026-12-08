#pragma once
#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>

struct H3Date {
    uint16_t day = 1;
    uint16_t week = 1;
    uint16_t month = 1;
};

struct H3Resources {
    int32_t wood = 0;
    int32_t mercury = 0;
    int32_t ore = 0;
    int32_t sulfur = 0;
    int32_t crystal = 0;
    int32_t gems = 0;
    int32_t gold = 0;
};

struct H3HeroInfo {
    uint32_t id = 0;
    std::wstring name;
    int8_t attack = 0;
    int8_t defense = 0;
    int8_t power = 0;
    int8_t knowledge = 0;
    uint16_t mana = 0;
    uint32_t movement = 0;
    int32_t creatureType[7]{};
    int32_t creatureCount[7]{};
    uint8_t secSkillLevel[28]{};
    uint8_t secSkillSlot[28]{};
    uint8_t secSkillCount = 0;
};

struct H3TownInfo {
    uint8_t id = 0;
    uint8_t owner = 0xFF;
    uint8_t faction = 0;
    uint8_t mageGuildLevel = 0;
    uint8_t builtToday = 0;
    bool infiniteBuildFlag = false;
    int32_t creatureGrowth[7]{};
};

class CH3Memory {
public:
    // Heroes 3 SoD 3.2 static addresses (from H3alter1.4.exe reverse engineering)
    static constexpr uint32_t ADDR_IN_MENU        = 0x00821734;
    static constexpr uint32_t ADDR_MAIN_STRUCT    = 0x00826D40;
    static constexpr uint32_t ADDR_CURRENT_PLAYER = 0x0082B0B4;
    static constexpr uint32_t FN_REVEAL_MAP       = 0x00407536;
    static constexpr uint32_t FN_REFRESH_SCREEN   = 0x00594EA9;

    // Offsets relative to MainStruct (basePtr)
    static constexpr int32_t  OFF_VISION_FLAG     = -0x0FEC3B;
    static constexpr uint32_t OFF_DATE_DAY        = 0x01F63E;
    static constexpr uint32_t OFF_DATE_WEEK       = 0x01F640;
    static constexpr uint32_t OFF_DATE_MONTH      = 0x01F642;

    static constexpr uint32_t OFF_PLAYER_BASE     = 0x020AD1;
    static constexpr uint32_t PLAYER_STRIDE       = 0x168;
    static constexpr uint32_t OFF_PLAYER_HERO_CNT = 0x020AD1;
    static constexpr uint32_t OFF_PLAYER_HERO_IDS = 0x020AD8;
    static constexpr uint32_t OFF_PLAYER_TOWN_CNT = 0x020B0E;
    static constexpr uint32_t OFF_PLAYER_TOWN_IDS = 0x020B10;
    static constexpr uint32_t OFF_PLAYER_RES      = 0x020B6C; // 7 * int32

    static constexpr uint32_t OFF_TOWNS_PTR       = 0x021614;
    static constexpr uint32_t TOWN_STRIDE         = 0x168;

    static constexpr uint32_t OFF_HERO_BASE       = 0x021620;
    static constexpr uint32_t HERO_STRIDE         = 0x492;
    static constexpr uint32_t OFF_HERO_MANA       = 0x021638;
    static constexpr uint32_t OFF_HERO_NAME       = 0x021643; // +0x23 in hero
    static constexpr uint32_t OFF_HERO_MOVE       = 0x02166E;
    static constexpr uint32_t OFF_HERO_ARMY_TYPE  = 0x0216B1;
    static constexpr uint32_t OFF_HERO_ARMY_CNT   = 0x0216CD;
    static constexpr uint32_t OFF_HERO_SKILL_LVL  = 0x0216E9;
    static constexpr uint32_t OFF_HERO_SKILL_SLOT = 0x021705;
    static constexpr uint32_t OFF_HERO_SKILL_CNT  = 0x021721;
    static constexpr uint32_t OFF_HERO_FLIGHT     = 0x021732;
    static constexpr uint32_t OFF_HERO_BACKPACK   = 0x0217F4;
    static constexpr uint32_t OFF_HERO_SPELLS     = 0x021A50;
    static constexpr uint32_t OFF_HERO_PRIMARY    = 0x021A96;

    CH3Memory() = default;
    ~CH3Memory();

    bool Attach();
    void Detach();
    bool IsAttached() const;
    bool RefreshPointers(bool& outInGame);
    DWORD GetLastAttachError() const { return m_lastError; }

    uint32_t GetBasePtr() const { return m_basePtr; }
    uint32_t GetTownBasePtr() const { return m_townBasePtr; }
    uint8_t  GetCurrentPlayer() const { return m_currentPlayer; }

    // Global / Player
    bool ReadVisionFlag(uint8_t& val) const;
    bool WriteVisionFlag(uint8_t val) const;
    bool RevealFullMap() const;

    bool ReadDate(H3Date& date) const;
    bool WriteDate(const H3Date& date) const;

    bool ReadResources(uint8_t playerIdx, H3Resources& res) const;
    bool WriteResources(uint8_t playerIdx, const H3Resources& res) const;

    bool ReadPlayerHeroIds(uint8_t playerIdx, std::vector<uint32_t>& heroIds) const;
    bool ReadPlayerTownIds(uint8_t playerIdx, std::vector<uint8_t>& townIds) const;

    // Hero
    bool ReadHeroInfo(uint32_t heroId, H3HeroInfo& info) const;
    bool WriteHeroPrimaryAndMana(uint32_t heroId, int8_t atk, int8_t def, int8_t pwr, int8_t knw, uint16_t mana) const;
    bool WriteHeroArmy(uint32_t heroId, const int32_t types[7], const int32_t counts[7]) const;
    bool SetHeroSkill(uint32_t heroId, int skillIdx, uint8_t newLevel) const;
    bool LearnAllSpells(uint32_t heroId) const;
    bool AddArtifactToBackpack(uint32_t heroId, int32_t artifactId) const;

    // Timers / Locks
    void TickInfiniteMovement(uint8_t playerIdx) const;
    void TickInfiniteFlight(uint8_t playerIdx) const;
    void TickInfiniteBuild(uint8_t playerIdx) const;

    // Town
    bool ReadTownInfo(uint8_t townId, H3TownInfo& info) const;
    bool ToggleTownInfiniteBuild(uint8_t townId) const;
    bool UnlockAllTownBuildings(uint8_t townId) const;
    bool BuildAllBasicBuildings(uint8_t townId) const;
    bool BuildAllAdvancedBuildings(uint8_t townId) const;
    bool DeleteAllBuildings(uint8_t townId) const;
    bool ChangeTownFaction(uint8_t townId, uint8_t newFaction) const;
    bool BuildMageGuildMax(uint8_t townId) const;
    bool AdjustTownCreatures(uint8_t townId, bool increase) const;
    bool TransferTownOwner(uint8_t townId, uint8_t oldOwner, uint8_t newOwner) const;

    template <typename T>
    bool ReadMem(uint32_t addr, T& out) const {
        if (!m_hProcess) return false;
        SIZE_T rd = 0;
        return ::ReadProcessMemory(m_hProcess, reinterpret_cast<LPCVOID>(addr), &out, sizeof(T), &rd) && rd == sizeof(T);
    }

    template <typename T>
    bool WriteMem(uint32_t addr, const T& val) const {
        if (!m_hProcess) return false;
        SIZE_T wr = 0;
        return ::WriteProcessMemory(m_hProcess, reinterpret_cast<LPVOID>(addr), &val, sizeof(T), &wr) && wr == sizeof(T);
    }

private:
    DWORD    m_pid = 0;
    HANDLE   m_hProcess = nullptr;
    DWORD    m_lastError = 0;
    uint32_t m_basePtr = 0;
    uint32_t m_townBasePtr = 0;
    uint8_t  m_currentPlayer = 0;

    static std::wstring Ansi936ToWide(const char* s, size_t maxLen);
};
