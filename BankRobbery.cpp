#include <windows.h>
#include <vector>
#include <string>
#include <fstream>
#include <cstring>
#include <cstdio>
#pragma comment(lib, "user32.lib")

typedef unsigned long DWORD;
typedef int Ped; typedef int Player; typedef unsigned int Hash; typedef int Blip;
extern "C" {
__declspec(dllimport) void scriptRegister(HMODULE m, void(*f)());
__declspec(dllimport) void scriptUnregister(HMODULE m);
__declspec(dllimport) void scriptWait(DWORD t);
__declspec(dllimport) void nativeInit(unsigned long long h);
__declspec(dllimport) void nativePush64(unsigned long long v);
__declspec(dllimport) unsigned long long* nativeCall();
}
template <typename T> unsigned long long toU64(T v) {
    unsigned long long r = 0; std::memcpy(&r, &v, sizeof(T) < 8 ? sizeof(T) : 8); return r;
}
struct V3 { float x, _px, y, _py, z, _pz; };
template <typename T, typename... A> T callNat(unsigned long long h, A... a) {
    nativeInit(h); int d[] = { 0, (nativePush64(toU64(a)), 0)... };
    return *reinterpret_cast<T*>(nativeCall());
}

const float BM_X = 714.2f, BM_Y = -969.4f, BM_Z = 30.4f;
const float TEAM_X = 251.5f, TEAM_Y = 221.0f, TEAM_Z = 106.2f;
const float HACK_X = 253.2f, HACK_Y = 228.4f, HACK_Z = 101.6f;
const float VAULT_X = 253.9f, VAULT_Y = 225.2f, VAULT_Z = 101.8f;
const float WASH_X = 1536.5f, WASH_Y = 1703.2f, WASH_Z = 109.7f;
const float JAIL_IN_X = 1680.0f, JAIL_IN_Y = 2513.0f, JAIL_IN_Z = 45.5f;
const float JAIL_OUT_X = 1846.0f, JAIL_OUT_Y = 2585.0f, JAIL_OUT_Z = 45.6f;

bool hasLaptop = false, isWashing = false, isJailed = false, vaultOpen = false;
bool isEliminated = false, policeMenuOpen = false, hackMenuOpen = false;
int dirtyMoney = 0, robState = 0, timerSec = 0, washTimer = 0;
int pMenuStep = 0, pMenuIdx = 0, hMenuIdx = 0;
float doorHeading = 160.0f;
Hash savedModel = 0;
ULONGLONG jailEndTime = 0, rob15MinEnd = 0, lastTick = 0, alertCD = 0;

int GetRole() {
    std::ifstream f("shadaxu_role.txt"); int r = -1; if (f.is_open()) f >> r; return r;
}

bool IsPolice(int r) { return r >= 0 && r <= 2; }
bool IsGang(int r) { return r >= 3 && r <= 5; }
bool IsLaw(int r) { return IsPolice(r) || (r >= 6 && r <= 8); }

void ShowMsg(const char* txt) {
    callNat<int>(0x202709F4C58A0424, "STRING"); callNat<int>(0x6C188BE134E074AA, txt); callNat<int>(0x2ED7843F8F801023, 0, 1);
}
void ShowSub(const char* txt) {
    callNat<int>(0xB87A37EEB7FAA67D, "STRING"); callNat<int>(0x6C188BE134E074AA, txt); callNat<int>(0x9D77056A530643F6, 100, 1);
}
void DrawBox(float x, float y, float w, float h, int r, int g, int b, int a) {
    callNat<int>(0x3A618A217E5154F0, x, y, w, h, r, g, b, a);
}
float GetDist(V3 a, float bx, float by, float bz) {
    return callNat<float>(0xF1B760881820C952, a.x, a.y, a.z, bx, by, bz, 1);
}
void DrawTxt(const char* t, float x, float y, float s, int r, int g, int b) {
    callNat<int>(0x66E0276CC5F6B9DA, 4); callNat<int>(0x07C837F9A01C34C9, s, s);
    callNat<int>(0xBE6B23FFA53FB442, r, g, b, 255); callNat<int>(0xC02F4DBFB51D988B, 1);
    callNat<int>(0x25FBB336DF1804CB, "STRING"); callNat<int>(0x6C188BE134E074AA, t);
    callNat<int>(0xCD015E5BB0D96A57, x, y);
}
void AddCash(int amt) {
    for (int i = 0; i < 3; i++) {
        char b[32]; std::snprintf(b, 32, "SP%d_TOTAL_CASH", i);
        Hash h = callNat<Hash>(0xD24D37CC275948CC, b); int c = 0;
        callNat<int>(0x767FBC2AC802EF3D, h, &c, -1); callNat<int>(0xB3271D7AB655B54B, h, (c + amt < 0 ? 0 : c + amt), 1);
    }
    if (amt > 0) callNat<int>(0x5A3D4337B674B374, amt);
}
int CountTeam() {
    int n = 0;
    for (int i = 0; i < 32; i++) if (callNat<int>(0xB8DFD30D6973E135, i)) {
        Ped p = callNat<Ped>(0x43A66C31C68491C0, i);
        if (!callNat<int>(0x5F9532F3B5CC2551, p, 0) && GetDist(callNat<V3>(0x3FEF770D40960D5A, p, 1), TEAM_X, TEAM_Y, TEAM_Z) <= 5.0f) n++;
    }
    return n;
}
void SetPedModel(Hash m) {
    callNat<int>(0x963D27A58DF860AC, m);
    while (!callNat<int>(0x98A4EB5D89A0C952, m)) scriptWait(10);
    callNat<int>(0x00A1CADD00108836, callNat<Player>(0x4F8644AF03D0E0D6), m);
    callNat<int>(0xE532F5D78798DAAB, m);
}

bool UpBtn() { return callNat<int>(0x580417101DDB492F, 0, 172) || callNat<int>(0x91AEF906BCA88877, 0, 172) || (GetAsyncKeyState(VK_UP) & 1); }
bool DnBtn() { return callNat<int>(0x580417101DDB492F, 0, 173) || callNat<int>(0x91AEF906BCA88877, 0, 173) || (GetAsyncKeyState(VK_DOWN) & 1); }

void DrawMenuBox(const char* title, const std::vector<std::string>& list, int idx, int r, int g, int b) {
    float cx = 0.82f, cy = 0.45f, w = 0.28f, h = 0.06f + (list.size() * 0.045f);
    DrawBox(cx, cy, w + 0.006f, h + 0.008f, r, g, b, 240);
    DrawBox(cx, cy, w, h, 10, 10, 14, 240);
    float topY = cy - (h / 2.0f) + 0.025f;
    DrawTxt(title, cx, topY - 0.015f, 0.40f, 255, 255, 255);
    for (int i = 0; i < (int)list.size(); i++) {
        float iy = topY + 0.04f + (i * 0.042f);
        if (i == idx) DrawBox(cx, iy, w - 0.02f, 0.036f, r, g, b, 220);
        DrawTxt(list[i].c_str(), cx, iy - 0.014f, 0.35f, 255, 255, 255);
    }
}
float lootX[6] = { 263.8f, 265.2f, 262.4f, 264.8f, 261.8f, 263.5f };
float lootY[6] = { 214.2f, 215.5f, 215.8f, 212.8f, 213.1f, 216.8f };
bool lootTaken[6] = { false, false, false, false, false, false };

void UpdateVaultDoor() {
    int door = callNat<int>(0xE143FA2249364369, VAULT_X, VAULT_Y, VAULT_Z, 5.0f, 961976194, 0, 0, 0);
    if (callNat<int>(0x7239B21A38F536BA, door)) {
        callNat<int>(0x428CA6DBD1094446, door, 1);
        if (vaultOpen && doorHeading > 50.0f) doorHeading -= 0.4f;
        else if (!vaultOpen) doorHeading = 160.0f;
        callNat<int>(0x8E2530AA8ADA980E, door, doorHeading);
    }
}
void HideOnlineMissionsOnly() {
    for (int id = 1; id < 600; id++) {
        Blip b = callNat<Blip>(0x1BEDE233E6CD2A1F, id);
        while (callNat<int>(0xA6DB27D19ECBB7DA, b)) {
            int sp = callNat<int>(0x1FC877464A04FC4F, b);
            if (sp == 432 || sp == 433 || sp == 434 || sp == 435 || sp == 436 || sp == 437 || sp == 438 || sp == 439 || sp == 304 || sp == 305 || sp == 306 || sp == 307 || sp == 310 || sp == 38 || sp == 162 || sp == 84 || sp == 427) {
                callNat<int>(0x45FF974EEE1C8734, b, 0);
            }
            b = callNat<Blip>(0x14F96AA50D6FBEA7, id);
        }
    }
}
Blip MakeBlip(float x, float y, float z, int sprite, int color) {
    Blip b = callNat<Blip>(0x5A039BB0BCA604B6, x, y, z);
    callNat<int>(0xDF735600A4696DAF, b, sprite); callNat<int>(0x03D7FB09E75D6B7E, b, color);
    callNat<int>(0xBE8BE4FE60E27B72, b, 1); return b;
}

void ScriptMain() {
    MakeBlip(TEAM_X, TEAM_Y, TEAM_Z, 374, 1); // ئایکۆنی جیاوازی بانک (قفل/خەزێنەی سوور)
    MakeBlip(BM_X, BM_Y, BM_Z, 521, 27);      // ئایکۆنی بازاڕی ڕەش (لاپتۆپی مۆر)
    MakeBlip(WASH_X, WASH_Y, WASH_Z, 500, 2); // ئایکۆنی سپی کردنەوەی پارە (سەوز)
    bool wasDead = false;
    while (true) {
        Player plr = callNat<Player>(0x4F8644AF03D0E0D6);
        Ped ped = callNat<Ped>(0xD80958FC74E988A6);
        V3 pos = callNat<V3>(0x3FEF770D40960D5A, ped, 1);
        int role = GetRole(); ULONGLONG now = GetTickCount64();
        bool dead = callNat<int>(0x5F9532F3B5CC2551, ped, 0) != 0;
        if (dead) wasDead = true;
        else if (wasDead && !dead) {
            wasDead = false;
            if (robState > 0 || rob15MinEnd > now) {
                isEliminated = true; dirtyMoney = 0; hasLaptop = false;
                if (IsLaw(role)) ShowMsg("~b~[POLICE] ~r~SHAHID BUIT LA OPERASYONAKA! ~w~Natwanit bgaritawa bank.");
                else ShowMsg("~r~[GANG] LA DZIAKA DARKRAIT! ~w~Natwanit bgaritawa u hicht bo hisab nabet!");
            }
        }
        if (isEliminated && (robState > 0 || rob15MinEnd > now) && GetDist(pos, TEAM_X, TEAM_Y, TEAM_Z) < 60.0f) {
            callNat<int>(0x06843DA7060A026B, ped, 298.6f, -584.5f, 43.3f, 1, 0, 0, 1);
            ShowMsg("~r~QADAGHAYA! ~w~Mrdit, natwanit bgaritawa naw bankaka!");
        }
        callNat<int>(0xAA5F02DB48D704B9, 0); callNat<int>(0x04F8FC8FCF58F88D, pos.x, pos.y, pos.z, 1000.0f, 0);
        HideOnlineMissionsOnly(); UpdateVaultDoor();
        if (GetDist(pos, TEAM_X, TEAM_Y, TEAM_Z) < 35.0f) callNat<int>(0x28477EC23D892089, 1, TEAM_X, TEAM_Y, TEAM_Z - 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 4.5f, 4.5f, 1.0f, 255, 0, 0, 180, 0, 1, 2, 0, 0, 0, 0);
        if (GetDist(pos, BM_X, BM_Y, BM_Z) < 25.0f) callNat<int>(0x28477EC23D892089, 1, BM_X, BM_Y, BM_Z - 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.8f, 1.8f, 1.0f, 160, 32, 240, 180, 0, 1, 2, 0, 0, 0, 0);
        if (GetDist(pos, WASH_X, WASH_Y, WASH_Z) < 25.0f) callNat<int>(0x28477EC23D892089, 1, WASH_X, WASH_Y, WASH_Z - 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.2f, 2.2f, 1.0f, 0, 255, 100, 180, 0, 1, 2, 0, 0, 0, 0);

        if (!IsLaw(role) && !isJailed && callNat<int>(0xAB0F816885B0E483, 19, pos.x, pos.y, pos.z, 2.5f)) {
            isJailed = true; jailEndTime = now + 600000ULL; dirtyMoney = 0; hasLaptop = false;
            savedModel = callNat<Hash>(0x9F47B058362C84B5, ped);
            SetPedModel(callNat<Hash>(0xD24D37CC275948CC, "u_m_y_prisoner_01"));
            ped = callNat<Ped>(0xD80958FC74E988A6);
            callNat<int>(0xF25DF915FA38C5F3, ped, 1);
            callNat<int>(0x06843DA7060A026B, ped, JAIL_IN_X, JAIL_IN_Y, JAIL_IN_Z, 1, 0, 0, 1);
            ShowMsg("~r~DASTGIR KRAIT! ~w~Jli zindant labarkra u bo ~y~10 xulak ~w~zindani krait!");
        }
        if (isJailed) {
            if (now < jailEndTime) {
                int s = (int)((jailEndTime - now) / 1000ULL) + 1;
                callNat<int>(0xADF692B254977C0C, ped, 0xA2719263, 1);
                callNat<int>(0xFE99B66D079CF6BC, 0, 24, 1); callNat<int>(0xFE99B66D079CF6BC, 0, 25, 1); callNat<int>(0xFE99B66D079CF6BC, 0, 37, 1);
                char jb[64]; std::snprintf(jb, 64, "~r~ZINDANI KRAIT (Chak Qfla): ~y~%02d:%02d", s / 60, s % 60); ShowSub(jb);
                if (GetDist(pos, JAIL_IN_X, JAIL_IN_Y, JAIL_IN_Z) > 65.0f) callNat<int>(0x06843DA7060A026B, ped, JAIL_IN_X, JAIL_IN_Y, JAIL_IN_Z, 1, 0, 0, 1);
            } else {
                isJailed = false;
                if (savedModel != 0) SetPedModel(savedModel);
                ped = callNat<Ped>(0xD80958FC74E988A6);
                callNat<int>(0x06843DA7060A026B, ped, JAIL_OUT_X, JAIL_OUT_Y, JAIL_OUT_Z, 1, 0, 0, 1);
                ShowMsg("~g~AZAD KRAIT! ~w~Kati zindanakat tawaw bu.");
            }
            scriptWait(0); continue;
        }
        if (IsLaw(role) && now > alertCD && callNat<int>(0xAB0F816885B0E483, 22, 255.2f, 225.5f, 115.0f, 5.0f)) {
            alertCD = now + 70000ULL; vaultOpen = true;
            ShowMsg("~b~[AGADARE POLICE] ~r~GANG XAREKE HACKI BANKN! ~w~GPS Danra!");
            callNat<int>(0xFE43368D2AA4F2FC, TEAM_X, TEAM_Y);
        }
        if (IsPolice(role) && ((GetAsyncKeyState(0x50) & 1) || callNat<int>(0x580417101DDB492F, 0, 199))) {
            policeMenuOpen = !policeMenuOpen; pMenuStep = 0; pMenuIdx = 0;
        }
        if (policeMenuOpen && IsPolice(role)) {
            if (pMenuStep == 0) {
                std::vector<std::string> pItems = { "10 XULAK ZINDAN", "LESANDNI CHAK", "LESANDNI PARAY PIS", "GHRAMA ($10,000)" };
                DrawMenuBox("POLICE MENU", pItems, pMenuIdx, 20, 100, 230);
                if (UpBtn()) pMenuIdx = (pMenuIdx + 3) % 4; if (DnBtn()) pMenuIdx = (pMenuIdx + 1) % 4;
                if (callNat<int>(0x580417101DDB492F, 0, 22)) policeMenuOpen = false;
                if (callNat<int>(0x580417101DDB492F, 0, 21)) {
                    if (pMenuIdx == 0) { pMenuStep = 1; pMenuIdx = 0; }
                    else { policeMenuOpen = false; if (pMenuIdx == 1) ShowMsg("~b~Chakakan sranawa!"); else if (pMenuIdx == 2) ShowMsg("~b~Paray pis u laptop dasti basarda gira!"); else { AddCash(10000); ShowMsg("~b~Ghramay $10,000 wargira!"); } }
                }
            } else {
                std::vector<std::string> nearNames; std::vector<V3> nearCoords;
                for (int i = 0; i < 32; i++) if (i != plr && callNat<int>(0xB8DFD30D6973E135, i)) {
                    Ped tp = callNat<Ped>(0x43A66C31C68491C0, i); V3 tpos = callNat<V3>(0x3FEF770D40960D5A, tp, 1);
                    if (GetDist(pos, tpos.x, tpos.y, tpos.z) < 6.0f) {
                        const char* nm = reinterpret_cast<const char*>(callNat<unsigned long long>(0x6D0DE6A7B5DA71F8, i));
                        nearNames.push_back(nm ? nm : "Player"); nearCoords.push_back(tpos);
                    }
                }
                if (nearNames.empty()) { nearNames.push_back("Kas la nzik niya!"); nearCoords.push_back(pos); }
                DrawMenuBox("HALBZHERA BO ZINDAN", nearNames, pMenuIdx % (int)nearNames.size(), 20, 100, 230);
                if (UpBtn()) pMenuIdx = (pMenuIdx - 1 + (int)nearNames.size()) % (int)nearNames.size();
                if (DnBtn()) pMenuIdx = (pMenuIdx + 1) % (int)nearNames.size();
                if (callNat<int>(0x580417101DDB492F, 0, 22)) { pMenuStep = 0; pMenuIdx = 0; }
                if (callNat<int>(0x580417101DDB492F, 0, 21) && nearNames[0] != "Kas la nzik niya!") {
                    V3 tc = nearCoords[pMenuIdx % (int)nearCoords.size()];
                    callNat<int>(0xE3AD2BDBAEE269AC, tc.x, tc.y, tc.z, 19, 0.0f, 0, 1, 0.0f);
                    policeMenuOpen = false; pMenuStep = 0; ShowMsg("~b~Tawanbaraka nardra bo zindan (10 xulak)!");
                }
            }
        }

        if (IsGang(role) && GetDist(pos, BM_X, BM_Y, BM_Z) < 2.2f && !hasLaptop) {
            ShowSub("~w~[A] Krini Hacking Laptop ($20,000) | [X] Laydan");
            if (callNat<int>(0x580417101DDB492F, 0, 21)) { AddCash(-20000); hasLaptop = true; ShowMsg("~g~Hacking Laptop-t kri!"); }
        }
        if (IsGang(role) && !isEliminated && robState == 0 && GetDist(pos, TEAM_X, TEAM_Y, TEAM_Z) < 4.5f) {
            int tc = CountTeam();
            if (tc >= 6) {
                ShowSub("~g~ESTA AMADAYA (6/6)! ~w~[A] Dastpekrdn | [X] Laydan");
                if (callNat<int>(0x580417101DDB492F, 0, 21)) {
                    robState = 1; callNat<int>(0xE3AD2BDBAEE269AC, 255.2f, 225.5f, 115.0f, 22, 0.0f, 0, 1, 0.0f);
                    ShowMsg("~r~QFLAKA BSHKENA! ~w~Bcho xwarawa bardam dargay xazenaka u dugmay ~y~L ~w~dabgra!");
                }
            } else { char wb[64]; std::snprintf(wb, 64, "~y~Chawarwani team (6 kas): ~r~%d / 6", tc); ShowSub(wb); }
        }
        if (IsGang(role) && robState == 1 && GetDist(pos, HACK_X, HACK_Y, HACK_Z) < 2.5f) {
            if ((GetAsyncKeyState(0x4C) & 1) || callNat<int>(0x580417101DDB492F, 0, 51)) { hackMenuOpen = !hackMenuOpen; hMenuIdx = 0; }
            if (hackMenuOpen) {
                std::vector<std::string> hItems = { "QFL SHKANDN (2 Xulak)", "PASHGAZ BWNAWA" };
                DrawMenuBox("HACK VAULT", hItems, hMenuIdx, 220, 20, 30);
                if (UpBtn() || DnBtn()) hMenuIdx = (hMenuIdx + 1) % 2;
                if (callNat<int>(0x580417101DDB492F, 0, 22)) hackMenuOpen = false;
                if (callNat<int>(0x580417101DDB492F, 0, 21)) {
                    hackMenuOpen = false;
                    if (hMenuIdx == 0 && hasLaptop) { robState = 2; timerSec = 120; lastTick = now; hasLaptop = false; callNat<int>(0x142A02425FF02BD9, ped, "WORLD_HUMAN_STAND_MOBILE", 0, 1); }
                    else if (hMenuIdx == 0) ShowMsg("~r~Hacking Laptop-t niya!");
                }
            }
        }
        if (IsGang(role) && robState == 2) {
            if (now - lastTick >= 1000ULL) { timerSec--; lastTick = now; }
            char hb[64]; std::snprintf(hb, 64, "~y~Xareke Hack-a... ~r~%02d:%02d", timerSec / 60, timerSec % 60); ShowSub(hb);
            if (timerSec <= 0) {
                callNat<int>(0xE1EF3C1216AFF2CD, ped);
                if (callNat<int>(0xF2D49816A804D134, 1, 100) <= 25) { robState = 1; hasLaptop = true; ShowMsg("~r~HALAT KRD! ~w~Dubaray bkawa!"); }
                else { robState = 3; vaultOpen = true; for (int k = 0; k < 6; k++) lootTaken[k] = false; ShowMsg("~g~BA SARKAWTWY HACK KRA! ~w~Dargaka krayawa, bcho naw xazenaka!"); }
            }
        }
        if (IsGang(role) && robState == 3) {
            int rem = 0;
            for (int k = 0; k < 6; k++) if (!lootTaken[k]) {
                rem++; callNat<int>(0x28477EC23D892089, 1, lootX[k], lootY[k], 100.6f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.2f, 1.2f, 1.0f, 0, 255, 0, 180, 0, 1, 2, 0, 0, 0, 0);
                if (GetDist(pos, lootX[k], lootY[k], 101.6f) < 1.3f) { ShowSub("~g~[A] Brdni Paray Xazena"); if (callNat<int>(0x580417101DDB492F, 0, 21)) lootTaken[k] = true; }
            }
            if (rem == 0) { robState = 0; vaultOpen = false; rob15MinEnd = now + 900000ULL; ShowMsg("~g~DZIAKA SARKAWTUBW! ~w~Shwenaka je bhela yan policakan bkuzha! (15 Xulak)"); }
        }
        if (rob15MinEnd > 0) {
            if (now < rob15MinEnd) { int rSec = (int)((rob15MinEnd - now) / 1000ULL) + 1; char rb[64]; std::snprintf(rb, 64, "~r~Kati Rakrdn: ~y~%02d:%02d", rSec / 60, rSec % 60); ShowSub(rb); }
            else { rob15MinEnd = 0; if (IsGang(role) && !isEliminated && !isJailed) { dirtyMoney += 200000; ShowMsg("~g~15 Xulak tawaw bu! ~w~Pshki to: ~r~$200,000 Paray Pis ~w~wargirt!"); } isEliminated = false; }
        }
        if (IsGang(role) && GetDist(pos, WASH_X, WASH_Y, WASH_Z) < 2.2f && !isWashing && dirtyMoney > 0) {
            ShowSub("~g~[A] Spi krdnaway para ~w~| ~r~[X] Laydan");
            if (callNat<int>(0x580417101DDB492F, 0, 21)) { isWashing = true; washTimer = 30; lastTick = now; }
        }
        if (isWashing) {
            if (now - lastTick >= 1000ULL) { washTimer--; lastTick = now; }
            char wb[64]; std::snprintf(wb, 64, "~g~Spi krdnaway para: ~y~%ds", washTimer); ShowSub(wb);
            if (washTimer <= 0) { isWashing = false; AddCash(dirtyMoney); dirtyMoney = 0; ShowMsg("~g~Paraka spi krayawa u chwa sar hisabakat!"); }
        }
        scriptWait(0);
    }
}
BOOL APIENTRY DllMain(HMODULE h, DWORD r, LPVOID p) { if (r == 1) scriptRegister(h, ScriptMain); else if (r == 2) scriptUnregister(h); return TRUE; }
