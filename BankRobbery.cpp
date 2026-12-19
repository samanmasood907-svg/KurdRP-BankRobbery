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

const float BM_X = -1338.1f, BM_Y = -1277.9f, BM_Z = 4.9f;
const float TEAM_X = 251.5f, TEAM_Y = 221.0f, TEAM_Z = 106.2f;
const float HACK_X = 253.2f, HACK_Y = 228.4f, HACK_Z = 101.6f;
const float VAULT_X = 253.9f, VAULT_Y = 225.2f, VAULT_Z = 101.8f;
const float WASH_X = 1536.5f, WASH_Y = 1703.2f, WASH_Z = 109.7f;
const float JAIL_IN_X = 1680.0f, JAIL_IN_Y = 2513.0f, JAIL_IN_Z = 45.5f;
const float JAIL_OUT_X = 1846.0f, JAIL_OUT_Y = 2585.0f, JAIL_OUT_Z = 45.6f;

bool hasBag = false, bagFull = false, isWashing = false, isJailed = false, vaultOpen = false;
bool isEliminated = false, policeMenuOpen = false, hackMenuOpen = false, shopMenuOpen = false;
int laptopLevel = 0, dirtyMoney = 0, robState = 0, timerSec = 0, washTimer = 0, bagObj = 0;
int pMenuStep = 0, pMenuIdx = 0, hMenuIdx = 0, sMenuIdx = 0;
float doorHeading = 160.0f;
Hash savedModel = 0;
ULONGLONG jailEndTime = 0, rob15MinEnd = 0, lastTick = 0, alertCD = 0;
bool isCuffed = false;
int GetRole() { std::ifstream f("shadaxu_role.txt"); int r = -1; if (f.is_open()) f >> r; return r; }
bool IsPolice(int r) { return r >= 0 && r <= 2; }
bool IsGang(int r) { return r >= 3 && r <= 5; }
bool IsLaw(int r) { return IsPolice(r) || (r >= 6 && r <= 8); }
void ShowMsg(const char* t) { callNat<int>(0x202709F4C58A0424, "STRING"); callNat<int>(0x6C188BE134E074AA, t); callNat<int>(0x2ED7843F8F801023, 0, 1); }
void ShowSub(const char* t) { callNat<int>(0xB87A37EEB7FAA67D, "STRING"); callNat<int>(0x6C188BE134E074AA, t); callNat<int>(0x9D77056A530643F6, 100, 1); }
void DrawBox(float x, float y, float w, float h, int r, int g, int b, int a) { callNat<int>(0x3A618A217E5154F0, x, y, w, h, r, g, b, a); }
float GetDist(V3 a, float bx, float by, float bz) { return callNat<float>(0xF1B760881820C952, a.x, a.y, a.z, bx, by, bz, 1); }
void DrawTxt(const char* t, float x, float y, float s, int r, int g, int b) {
    callNat<int>(0x66E0276CC5F6B9DA, 4); callNat<int>(0x07C837F9A01C34C9, s, s);
    callNat<int>(0xBE6B23FFA53FB442, r, g, b, 255); callNat<int>(0xC02F4DBFB51D988B, 1);
    callNat<int>(0x25FBB336DF1804CB, "STRING"); callNat<int>(0x6C188BE134E074AA, t); callNat<int>(0xCD015E5BB0D96A57, x, y);
}
int GetWalletCash() {
    int slot = 0, w = 0, sp = 0;
    callNat<int>(0x767FBC2AC802EF3D, callNat<Hash>(0xD24D37CC275948CC, "MPPLY_LAST_MP_CHAR"), &slot, -1);
    char b[32]; std::snprintf(b, 32, "MP%d_WALLET_BALANCE", slot);
    callNat<int>(0x767FBC2AC802EF3D, callNat<Hash>(0xD24D37CC275948CC, b), &w, -1);
    callNat<int>(0x767FBC2AC802EF3D, callNat<Hash>(0xD24D37CC275948CC, "SP0_TOTAL_CASH"), &sp, -1);
    return (w > 0) ? w : sp;
}
bool SpendWalletCash(int price) {
    if (GetWalletCash() < price) return false;
    callNat<int>(0xE154B48B68EF72BC, price, 0, 0); callNat<int>(0x6A4404BDFA62CE2C, price, 0, 0);
    callNat<int>(0x688681002B39AEA5, price, 0, 0); callNat<int>(0x05F04155A226FBBF, price, 0, 0);
    const char* stats[5] = { "MP0_WALLET_BALANCE", "MP1_WALLET_BALANCE", "SP0_TOTAL_CASH", "SP1_TOTAL_CASH", "SP2_TOTAL_CASH" };
    for (int i = 0; i < 5; i++) {
        Hash h = callNat<Hash>(0xD24D37CC275948CC, stats[i]); int cur = 0;
        callNat<int>(0x767FBC2AC802EF3D, h, &cur, -1);
        if (cur >= price) callNat<int>(0xB3271D7AB655B54B, h, cur - price, 1);
    }
    return true;
}
void AddWalletCash(int amt) {
    Ped p = callNat<Ped>(0xD80958FC74E988A6);
    V3 c = callNat<V3>(0x3FEF770D40960D5A, p, 1);
    Hash pickupHash = callNat<Hash>(0xD24D37CC275948CC, "PICKUP_MONEY_CASE");
    Hash modelHash = callNat<Hash>(0xD24D37CC275948CC, "prop_money_bag_01");
    callNat<int>(0x963D27A58DF860AC, modelHash);
    int w = 0; while (!callNat<bool>(0x98A4EB5D89A0C952, modelHash) && w++ < 50) scriptWait(0);
    int left = amt;
    while (left > 0) {
        int chunk = (left > 40000) ? 40000 : left;
        callNat<int>(0x673966A0C0FD7171, pickupHash, c.x, c.y, c.z + 0.5f, 0, chunk, modelHash, 0, 1);
        left -= chunk;
    }
    callNat<int>(0x56A69154663042C2, amt, callNat<int>(0x4F8644AF03D0E0D6));
}
void PlayWearBagAnim(Ped ped) {
    callNat<int>(0xD3BD40951412FEF6, "mp_clothing@male@shirt");
    int t = 0; while (!callNat<int>(0xD031A9162D01088C, "mp_clothing@male@shirt") && t < 50) { scriptWait(10); t++; }
    callNat<int>(0xEA47FE3719165B94, ped, "mp_clothing@male@shirt", "try_shirt_positive_a", 8.0f, -8.0f, 1200, 48, 0.0f, 0, 0, 0);
}
void SyncBagOnBack(Ped ped, int role) {
    if (!hasBag || !IsGang(role)) {
        if (bagObj != 0 && callNat<int>(0x7239B21A38F536BA, bagObj)) { callNat<int>(0x539E0AE3E6634B9F, &bagObj); bagObj = 0; }
        return;
    }
    if (bagObj == 0 || !callNat<int>(0x7239B21A38F536BA, bagObj)) {
        Hash bh = callNat<Hash>(0xD24D37CC275948CC, "p_ld_heist_bag_s_pro2_s"); callNat<int>(0x963D27A58DF860AC, bh);
        if (callNat<int>(0x98A4EB5D89A0C952, bh)) {
            V3 p = callNat<V3>(0x3FEF770D40960D5A, ped, 1);
            bagObj = callNat<int>(0x509D5878EB39E842, bh, p.x, p.y, p.z, 1, 1, 0);
            int bone = callNat<int>(0x3F428D08BE5AAE31, ped, 24818);
            callNat<int>(0x6B9BBD38AB0796DF, bagObj, ped, bone, 0.04f, -0.17f, 0.0f, 0.0f, 90.0f, 180.0f, 1, 1, 0, 1, 2, 1);
        }
    }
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
    callNat<int>(0x963D27A58DF860AC, m); while (!callNat<int>(0x98A4EB5D89A0C952, m)) scriptWait(10);
    callNat<int>(0x00A1CADD00108836, callNat<Player>(0x4F8644AF03D0E0D6), m); callNat<int>(0xE532F5D78798DAAB, m);
}
bool UpBtn() { return callNat<int>(0x580417101DDB492F, 0, 172) || callNat<int>(0x91AEF906BCA88877, 0, 172) || (GetAsyncKeyState(VK_UP) & 1); }
bool DnBtn() { return callNat<int>(0x580417101DDB492F, 0, 173) || callNat<int>(0x91AEF906BCA88877, 0, 173) || (GetAsyncKeyState(VK_DOWN) & 1); }

void DrawMenuBox(const char* title, const std::vector<std::string>& list, int idx, int r, int g, int b, bool bigShop = false) {
    float cx = bigShop ? 0.24f : 0.16f, cy = bigShop ? 0.55f : 0.72f;
    float w = bigShop ? 0.43f : 0.27f, rowH = bigShop ? 0.068f : 0.045f;
    float h = 0.07f + (list.size() * rowH);
    DrawBox(cx, cy, w + 0.008f, h + 0.010f, r, g, b, 245); DrawBox(cx, cy, w, h, 10, 10, 14, 245);
    float topY = cy - (h / 2.0f) + 0.028f; DrawTxt(title, cx, topY - 0.018f, bigShop ? 0.46f : 0.38f, 255, 255, 255);
    for (int i = 0; i < (int)list.size(); i++) {
        float iy = topY + (bigShop ? 0.055f : 0.04f) + (i * (bigShop ? 0.064f : 0.042f));
        if (i == idx) DrawBox(cx, iy, w - 0.02f, bigShop ? 0.056f : 0.036f, r, g, b, 225);
        if (bigShop) {
            callNat<int>(0xDFE2D44DB9245318, "commonmenu");
            const char* tex = (i == 0) ? "shop_box_blank" : "shop_tick_icon";
            int ir = (i == 1) ? 100 : (i == 2 ? 0 : (i == 3 ? 255 : 220)), ig = (i == 2) ? 220 : (i == 3 ? 200 : 220), ib = (i == 1) ? 255 : (i == 3 ? 0 : 220);
            if (callNat<int>(0x0145F696AAAAD2E4, "commonmenu"))
                callNat<int>(0xE7FFAE5EBF23D890, "commonmenu", tex, cx - (w / 2.0f) + 0.035f, iy, 0.028f, 0.048f, 0.0f, ir, ig, ib, 255);
        }
        DrawTxt(list[i].c_str(), bigShop ? cx + 0.02f : cx, iy - 0.014f, bigShop ? 0.38f : 0.34f, 255, 255, 255);
    }
}
float lootX[6] = { 263.8f, 265.2f, 262.4f, 264.8f, 261.8f, 263.5f };
float lootY[6] = { 214.2f, 215.5f, 215.8f, 212.8f, 213.1f, 216.8f };
bool lootTaken[6] = { false, false, false, false, false, false };
void UpdateVaultDoor() {
        V3 vp = callNat<V3>(0x3FEF770D40960D5A, callNat<Ped>(0xD80958FC74E988A6), 1); if (callNat<int>(0xAB0F816885B0E483, 36, vp.x, vp.y, vp.z, 15.0f)) {
        vaultOpen = true;
            if (IsGang(GetRole()) && robState < 3) robState = 3;
    }    
    int door = callNat<int>(0xE143FA2249364369, VAULT_X, VAULT_Y, 101.6f, 5.0f, 961976194, false, false, false);
    if (callNat<int>(0x7239B21A38F536BA, door)) {
        callNat<int>(0x428CA6DBD1094446, door, 1);
        bool keepOpen = vaultOpen || (rob15MinEnd > GetTickCount64());
        if (keepOpen && doorHeading > 50.0f) doorHeading -= 1.0f;
        else if (!keepOpen && doorHeading < 160.0f) doorHeading += 1.0f;
        callNat<int>(0x8E2530AA8ADA980E, door, doorHeading);
    }
}
void CleanMissionsOnly() {
    for (int id = 1; id <= 900; id++) {
     if (id == 52 || id == 60 || id == 71 || id == 72 || id == 73 || id == 110 || id == 361 || id == 362 || id == 374 || id == 500 || id == 521) continue;
        Blip b = callNat<Blip>(0x1BEDE233E6CD2A1F, id);
        while (callNat<int>(0xA6DB27D19ECBB7DA, b)) {
            callNat<int>(0x45FF974EEE1C8734, b, 0);
            callNat<int>(0x9029B2F3DA924928, b, 0);
            callNat<int>(0x86A652570E5F25DD, &b);
            b = callNat<Blip>(0x14F96AA50D6FBEA7, id);
        }
    }
}
void UnlockPoliceStation() {
    const char* doors[] = {
        "v_ilev_ph_door01", "v_ilev_ph_door002", "v_ilev_ph_gendoor004",
        "v_ilev_ph_gendoor002", "v_ilev_ph_gendoor005", "v_ilev_rc_door2",
        "v_ilev_ph_cellgate", "v_ilev_ph_gendoor006", "v_ilev_gtdoor"
    };
    for (const char* name : doors) {
        Hash h = callNat<Hash>(0xD24D37CC275948CC, name);
        int obj = callNat<int>(0xE143FA2249364369, 441.0f, -982.0f, 30.6f, 45.0f, h, false, false, false);
        if (callNat<int>(0x7239B21A38F536BA, obj)) {
            callNat<int>(0x428CA6DBD1094446, obj, 0);
        }
    }
    callNat<int>(0x04F8FC8FCF58F88D, 441.0f, -982.0f, 30.6f, 45.0f, 0);
    callNat<int>(0xBEF34B1D9624D5DD, 441.0f, -982.0f, 30.6f, 45.0f, false, false, false, false);
}
Blip MakeBlip(float x, float y, float z, int sp, int col) {
    Blip b = callNat<Blip>(0x5A039BB0BCA604B6, x, y, z);
    callNat<int>(0xDF735600A4696DAF, b, sp); callNat<int>(0x03D7FB09E75D6B7E, b, col); callNat<int>(0xBE8BE4FE60E27B72, b, 1); return b;
}
void ScriptMain() {
    MakeBlip(TEAM_X, TEAM_Y, TEAM_Z, 374, 1); MakeBlip(BM_X, BM_Y, BM_Z, 521, 27); MakeBlip(WASH_X, WASH_Y, WASH_Z, 500, 2);
    bool wasDead = false;
    while (true) {
        Player plr = callNat<Player>(0x4F8644AF03D0E0D6); Ped ped = callNat<Ped>(0xD80958FC74E988A6);
        V3 pos = callNat<V3>(0x3FEF770D40960D5A, ped, 1); int role = GetRole(); ULONGLONG now = GetTickCount64();
        bool dead = callNat<int>(0x5F9532F3B5CC2551, ped, 0) != 0;
        if (dead) { wasDead = true; hasBag = false; bagFull = false; laptopLevel = 0; dirtyMoney = 0; }
        else if (wasDead && !dead) {
            wasDead = false;
            if (robState > 0 || rob15MinEnd > now) {
                isEliminated = true;
                if (IsLaw(role)) ShowMsg("~b~[POLICE] ~r~SHAHID BUIT LA OPERASYONAKA! ~w~Natwanit bgaritawa bank.");
                else ShowMsg("~r~[GANG] LA DZIAKA DARKRAIT! ~w~Mrdit, jamta u shtakant la dast da!");
            }
        }
        if (isEliminated && (robState > 0 || rob15MinEnd > now) && GetDist(pos, TEAM_X, TEAM_Y, TEAM_Z) < 60.0f) {
            callNat<int>(0x06843DA7060A026B, ped, 298.6f, -584.5f, 43.3f, 1, 0, 0, 1); ShowMsg("~r~QADAGHAYA! ~w~Mrdit, natwanit bgaritawa naw bankaka!");
        }
        callNat<int>(0xAA5F02DB48D704B9, 0); callNat<int>(0x04F8FC8FCF58F88D, pos.x, pos.y, pos.z, 1000.0f, 0);
        UnlockPoliceStation(); CleanMissionsOnly(); UpdateVaultDoor(); SyncBagOnBack(ped, role); if (GetDist(pos, TEAM_X, TEAM_Y, TEAM_Z) < 35.0f) callNat<int>(0x28477EC23D892089, 1, TEAM_X, TEAM_Y, TEAM_Z - 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 4.5f, 4.5f, 1.0f, 255, 0, 0, 180, 0, 1, 2, 0, 0, 0, 0);
        if (GetDist(pos, BM_X, BM_Y, BM_Z) < 25.0f) callNat<int>(0x28477EC23D892089, 1, BM_X, BM_Y, BM_Z - 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.8f, 1.8f, 1.0f, 160, 32, 240, 180, 0, 1, 2, 0, 0, 0, 0);
        if (GetDist(pos, WASH_X, WASH_Y, WASH_Z) < 25.0f) callNat<int>(0x28477EC23D892089, 1, WASH_X, WASH_Y, WASH_Z - 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.2f, 2.2f, 1.0f, 0, 255, 100, 180, 0, 1, 2, 0, 0, 0, 0);
        if (!IsPolice(role) && callNat<int>(0xAB0F816885B0E483, 25, pos.x, pos.y, pos.z, 0.8f)) { callNat<int>(0xF25DF915FA38C5F3, ped, 1); ShowMsg("~r~[POLICE] ~w~Hamw chakakant la layan police-awa lesandranawa!"); }
        if (!IsPolice(role) && callNat<int>(0xAB0F816885B0E483, 26, pos.x, pos.y, pos.z, 0.8f)) { dirtyMoney = 0; laptopLevel = 0; hasBag = false; bagFull = false; ShowMsg("~r~[POLICE] ~w~Paray pis, jamta u laptop-akant dasti basarda gira!"); }
        if (!IsPolice(role) && callNat<int>(0xAB0F816885B0E483, 27, pos.x, pos.y, pos.z, 0.8f)) { SpendWalletCash(10000); ShowMsg("~r~[POLICE] ~w~$10,000 gharama krait!"); }
        if (!IsPolice(role) && callNat<int>(0xAB0F816885B0E483, 24, pos.x, pos.y, pos.z, 2.0f)) {
            if (isCuffed) {
                callNat<int>(0xE3AD2BDBAEE269AC, pos.x, pos.y, pos.z, 31, 0.0f, 0, 1, 0.0f);
            } else {
                isCuffed = true;
                ShowMsg("~r~[POLICE] ~w~To dastgir krait u kalabcha krait!");
            }
        }
        if (callNat<int>(0xAB0F816885B0E483, 38, pos.x, pos.y, pos.z, 2.5f)) {
            if (!isCuffed) {
                callNat<int>(0xE3AD2BDBAEE269AC, pos.x, pos.y, pos.z, 32, 0.0f, 0, 1, 0.0f);
            } else {
                isCuffed = false;
                callNat<int>(0xDF1AF8B5D56542FA, ped, false);
                callNat<int>(0xE1EF3C1216AFF2CD, ped);
                callNat<int>(0xAAA34F8A7CB32098, ped);
                ShowMsg("~g~[POLICE] ~w~Azad krait u kalabchakant krayawa!");
            }
        }
        if (IsPolice(role) && callNat<int>(0xAB0F816885B0E483, 31, pos.x, pos.y, pos.z, 6.0f)) {
            ShowMsg("~y~[POLICE] ~w~Am yarizana peshwaxta kalabcha krawa!");
        }
        if (IsPolice(role) && callNat<int>(0xAB0F816885B0E483, 32, pos.x, pos.y, pos.z, 6.0f)) {
            ShowMsg("~y~[POLICE] ~w~Am yarizana kalabchay ladastda niya!");
        }
        if (isCuffed) {
            if (isJailed) {
                isCuffed = false;
                callNat<int>(0xDF1AF8B5D56542FA, ped, false);
                callNat<int>(0xE1EF3C1216AFF2CD, ped);
                callNat<int>(0xAAA34F8A7CB32098, ped);
            } else {
                callNat<int>(0xDF1AF8B5D56542FA, ped, true);
                callNat<int>(0xADF692B254977C0C, ped, 0xA2719263, true);
                callNat<int>(0xD3BD40951412FEF6, "mp_arresting");
                if (callNat<bool>(0xD031A9162D01088C, "mp_arresting") && !callNat<bool>(0x1F0B79228E461EC9, ped, "mp_arresting", "idle", 3)) {
                    callNat<int>(0xEA47FE3719165B94, ped, "mp_arresting", "idle", 8.0f, -8.0f, -1, 49, 0.0f, false, false, false);
                }
                callNat<int>(0xFE99B66D079CF6BC, 0, 24, true);
                callNat<int>(0xFE99B66D079CF6BC, 0, 25, true);
                callNat<int>(0xFE99B66D079CF6BC, 0, 37, true);
                callNat<int>(0xFE99B66D079CF6BC, 0, 140, true);
                callNat<int>(0xFE99B66D079CF6BC, 0, 141, true);
                callNat<int>(0xFE99B66D079CF6BC, 0, 142, true);
                callNat<int>(0xFE99B66D079CF6BC, 0, 257, true);
                callNat<int>(0xFE99B66D079CF6BC, 0, 75, true);

                int copVeh = 0;
                for (int i = 0; i < 32; i++) {
                    Ped tp = callNat<Ped>(0x43A66C31C68491C0, i);
                    if (tp != ped && callNat<bool>(0xB8DFD30D6973E135, tp)) {
                        V3 tc = callNat<V3>(0x3FEF770D40960D5A, tp, 1);
                        if (GetDist(pos, tc.x, tc.y, tc.z) < 8.0f && callNat<bool>(0x997ABD671D25CA0B, tp, false)) {
                            copVeh = callNat<int>(0x9A9112A0FE9A4713, tp, false);
                            break;
                        }
                    }
                }
                if (copVeh != 0) {
                    if (!callNat<bool>(0x997ABD671D25CA0B, ped, false)) {
                        int seat = callNat<bool>(0x22AC59A870E6A669, copVeh, 2) ? 2 : (callNat<bool>(0x22AC59A870E6A669, copVeh, 1) ? 1 : 0);
                        callNat<int>(0xF75B0D629E1C063D, ped, copVeh, seat);
                    }
                } else if (callNat<bool>(0x997ABD671D25CA0B, ped, false)) {
                    int curVeh = callNat<int>(0x9A9112A0FE9A4713, ped, false);
                    callNat<int>(0xD3DBCE61A490BE02, ped, curVeh, 16);
                }
            }
        }


        if (!IsLaw(role) && !isJailed && callNat<int>(0xAB0F816885B0E483, 19, pos.x, pos.y, pos.z, 2.5f)) {
            isJailed = true; jailEndTime = now + 600000ULL; dirtyMoney = 0; laptopLevel = 0; hasBag = false; bagFull = false;
            savedModel = callNat<Hash>(0x9F47B058362C84B5, ped); SetPedModel(callNat<Hash>(0xD24D37CC275948CC, "u_m_y_prisoner_01"));
            ped = callNat<Ped>(0xD80958FC74E988A6); callNat<int>(0xF25DF915FA38C5F3, ped, 1);
            callNat<int>(0x06843DA7060A026B, ped, JAIL_IN_X, JAIL_IN_Y, JAIL_IN_Z, 1, 0, 0, 1); ShowMsg("~r~DASTGIR KRAIT! ~w~10 xulak zindani krait!");
        }
        if (isJailed) {
            if (now < jailEndTime) {
                int s = (int)((jailEndTime - now) / 1000ULL) + 1; callNat<int>(0xADF692B254977C0C, ped, 0xA2719263, 1);
                callNat<int>(0xFE99B66D079CF6BC, 0, 24, 1); callNat<int>(0xFE99B66D079CF6BC, 0, 25, 1); callNat<int>(0xFE99B66D079CF6BC, 0, 37, 1);
                char jb[64]; std::snprintf(jb, 64, "~r~ZINDANI KRAIT (Chak Qfla): ~y~%02d:%02d", s / 60, s % 60); ShowSub(jb);
                if (GetDist(pos, JAIL_IN_X, JAIL_IN_Y, JAIL_IN_Z) > 65.0f) callNat<int>(0x06843DA7060A026B, ped, JAIL_IN_X, JAIL_IN_Y, JAIL_IN_Z, 1, 0, 0, 1);
            } else {
                isJailed = false; if (savedModel != 0) SetPedModel(savedModel); ped = callNat<Ped>(0xD80958FC74E988A6);
                callNat<int>(0x06843DA7060A026B, ped, JAIL_OUT_X, JAIL_OUT_Y, JAIL_OUT_Z, 1, 0, 0, 1); ShowMsg("~g~AZAD KRAIT!");
            }
            scriptWait(0); continue;
        }
        if (IsPolice(role) && now > alertCD && callNat<int>(0xAB0F816885B0E483, 35, pos.x, pos.y, pos.z, 5.0f)) {
    alertCD = now + 70000ULL; ShowMsg("~b~[AGADARE POLICE] ~r~GANG XAREKE DZINI BANKN! ~w~GPS Danra!"); callNat<int>(0xFE43368D2AA4F2FC, TEAM_X, TEAM_Y);
        }
        if (IsPolice(role) && ((GetAsyncKeyState(0x50) & 1) || callNat<int>(0x580417101DDB492F, 0, 199))) { policeMenuOpen = !policeMenuOpen; pMenuStep = 0; pMenuIdx = 0; }
        if (policeMenuOpen && IsPolice(role)) {
            if (pMenuStep == 0) {
             std::vector<std::string> pItems = { "DASTGIR KRDN (KALABCHA)", "AZAD KRDN", "ZINDANI KRDN (10 Xulak)", "LESANDNI CHAK", "LESANDNI PARAY PIS & LAPTOP", "GHARAMA ($10,000)" };
                DrawMenuBox("POLICE MENU", pItems, pMenuIdx, 20, 100, 230, false);
            if (UpBtn()) pMenuIdx = (pMenuIdx + 5) % 6; if (DnBtn()) pMenuIdx = (pMenuIdx + 1) % 6;
                if (callNat<int>(0x580417101DDB492F, 0, 22)) policeMenuOpen = false;
                if (callNat<int>(0x580417101DDB492F, 0, 21)) { pMenuStep = pMenuIdx + 1; pMenuIdx = 0; }
            } else {
                std::vector<std::string> nearNames; std::vector<V3> nearCoords;
                for (int i = 0; i < 32; i++) if (i != plr && callNat<int>(0xB8DFD30D6973E135, i)) {
                    Ped tp = callNat<Ped>(0x43A66C31C68491C0, i); V3 tpos = callNat<V3>(0x3FEF770D40960D5A, tp, 1);
                    if (GetDist(pos, tpos.x, tpos.y, tpos.z) < 6.0f) { const char* nm = reinterpret_cast<const char*>(callNat<unsigned long long>(0x6D0DE6A7B5DA71F8, i)); nearNames.push_back(nm ? nm : "Player"); nearCoords.push_back(tpos); }
                }
                if (nearNames.empty()) { nearNames.push_back("Kas la nzik niya!"); nearCoords.push_back(pos); }
                DrawMenuBox("HALBZHERA (YARIZAN)", nearNames, pMenuIdx % (int)nearNames.size(), 20, 100, 230, false);
                if (UpBtn()) pMenuIdx = (pMenuIdx - 1 + (int)nearNames.size()) % (int)nearNames.size(); if (DnBtn()) pMenuIdx = (pMenuIdx + 1) % (int)nearNames.size();
                if (callNat<int>(0x580417101DDB492F, 0, 22)) { pMenuIdx = pMenuStep - 1; pMenuStep = 0; }
                if (callNat<int>(0x580417101DDB492F, 0, 21) && nearNames[0] != "Kas la nzik niya!") {
                    V3 tc = nearCoords[pMenuIdx % (int)nearCoords.size()];
              if (pMenuStep == 1) { callNat<int>(0xE3AD2BDBAEE269AC, tc.x, tc.y, tc.z, 24, 0.0f, 0, 1, 0.0f); ShowMsg("~b~[POLICE] ~w~Dastgir krdn (Kalabcha) nerdira!"); }
                else if (pMenuStep == 2) { callNat<int>(0xE3AD2BDBAEE269AC, tc.x, tc.y, tc.z, 38, 0.0f, 0, 1, 0.0f); ShowMsg("~g~[POLICE] ~w~Azad krdn nerdira!"); }
                else if (pMenuStep == 3) { callNat<int>(0xE3AD2BDBAEE269AC, tc.x, tc.y, tc.z, 19, 0.0f, 0, 1, 0.0f); ShowMsg("~b~[POLICE] ~w~Yarizanaka xraya zindan!"); }
                else if (pMenuStep == 4) { callNat<int>(0xE3AD2BDBAEE269AC, tc.x, tc.y, tc.z, 25, 0.0f, 0, 1, 0.0f); ShowMsg("~b~[POLICE] ~w~Hamw chakakani lesandranawa!"); }
                else if (pMenuStep == 5) { callNat<int>(0xE3AD2BDBAEE269AC, tc.x, tc.y, tc.z, 28, 0.0f, 0, 1, 0.0f); ShowMsg("~b~[POLICE] ~w~Paray pis u laptop-akani lesandranawa!"); }
                else if (pMenuStep == 6) { callNat<int>(0xE3AD2BDBAEE269AC, tc.x, tc.y, tc.z, 27, 0.0f, 0, 1, 0.0f); ShowMsg("~b~[POLICE] ~w~Gharama ($10,000) kra!"); }
 
                    policeMenuOpen = false; pMenuStep = 0; pMenuIdx = 0;
                }
            }
        }
        if (IsGang(role) && GetDist(pos, BM_X, BM_Y, BM_Z) < 2.2f) {
            if (!shopMenuOpen) {
                ShowSub("~p~[A] Krdnaway Bazary Black Market | [X] Laydan");
                if (callNat<int>(0x580417101DDB492F, 0, 21)) { shopMenuOpen = true; sMenuIdx = 0; }
            } else {
                std::vector<std::string> sItems = { "JAMTAY DZI (Duffel Bag) - $5,000", "LAPTOP LVL 1 (2 Xulak) - $20,000", "LAPTOP LVL 2 (1 Xulak) - $50,000", "LAPTOP LVL 3 (30 Chrka) - $100,000" };
                DrawMenuBox("BLACK MARKET (VESPUCCI)", sItems, sMenuIdx, 150, 30, 230, true);
                if (UpBtn()) sMenuIdx = (sMenuIdx + 3) % 4; if (DnBtn()) sMenuIdx = (sMenuIdx + 1) % 4;
                if (callNat<int>(0x580417101DDB492F, 0, 22)) shopMenuOpen = false;
                if (callNat<int>(0x580417101DDB492F, 0, 21)) {
                    int prices[4] = { 5000, 20000, 50000, 100000 };
                    if (SpendWalletCash(prices[sMenuIdx])) {
                        if (sMenuIdx == 0) { hasBag = true; bagFull = false; PlayWearBagAnim(ped); ShowMsg("~g~Jamtay dzit kri u chwa pshtt!"); }
                        else { laptopLevel = sMenuIdx; ShowMsg("~g~Laptop-i hackt kri!"); }
                        shopMenuOpen = false;
                    } else ShowMsg("~r~Paray girfant (CASH) tawaw niya! La bank para darbka.");
                }
            }
        }
        if (IsGang(role) && (robState > 0 || dirtyMoney > 0) && callNat<int>(0x3317DEDB88C95038, ped)) {
        isEliminated = false; robState = 0; dirtyMoney = 0; bagFull = false; rob15MinEnd = now + 1800000ULL; ShowMsg("~r~Mrdt! Ta 30 xulaki tr natwanit dzi bkaitawa!");
}
  if (IsGang(role) && !isEliminated && robState == 0 && GetDist(pos, TEAM_X, TEAM_Y, TEAM_Z) < 4.5f) {
        if (rob15MinEnd > now) {
            int remSec = (int)((rob15MinEnd - now) / 1000ULL) + 1;
            char cdMsg[64]; std::snprintf(cdMsg, 64, "~r~15 Xulak mawa bo diziyaki tr: ~y~%02d:%02d", remSec / 60, remSec % 60);
            ShowSub(cdMsg);
        }
        else if (laptopLevel == 0) ShowSub("~r~Sareta bcho bo Vespucci Mask Shop Laptop bkra!");
        else if (!hasBag) ShowSub("~r~Sareta bcho bo Vespucci Mask Shop Jamta bkra!");
        else {
            int tc = CountTeam();
            if (tc >= 2) {
                ShowSub("~g~ESTA AMADAYA (2/2)! ~w~[A] Dastpekrdn | [X] Laydan");
                if (callNat<int>(0x580417101DDB492F, 0, 21)) {
                    robState = 1;
                for (int idx = 0; idx < 32; idx++) {
    if (callNat<int>(0xB8DFD30D6973E135, idx)) {
        V3 tpPos = callNat<V3>(0x3FEF770D40960D5A, callNat<Ped>(0x43A66C31C68491C0, idx), 1);
        callNat<int>(0xE3AD2BDBAEE269AC, tpPos.x, tpPos.y, tpPos.z, 35, 0.0f, 0, 1, 0.0f);
    }
}
          ShowMsg("~r~QFLAKA BSHKENA! ~w~Bcho bardam dargay xazenaka u dugmay ~y~L ~w~dabgra!");
                }
            } else { char wb[64]; std::snprintf(wb, 64, "~y~Chawarwani team (2 kas): ~r~%d / 2", tc); ShowSub(wb); }
        }
    }
    if (IsGang(role) && robState == 1 && GetDist(pos, HACK_X, HACK_Y, HACK_Z) < 2.5f) {
        if ((GetAsyncKeyState(0x4C) & 1) || callNat<int>(0x580417101DDB492F, 0, 51)) { hackMenuOpen = !hackMenuOpen; hMenuIdx = 0; }
        if (hackMenuOpen) {
            std::vector<std::string> hItems = { "QFL SHKANDN (Hack Vault)", "PASHGAZ BWNAWA" };
            DrawMenuBox("HACK VAULT", hItems, hMenuIdx, 220, 20, 30, false);
            if (UpBtn() || DnBtn()) hMenuIdx = (hMenuIdx + 1) % 2;
            if (callNat<int>(0x580417101DDB492F, 0, 22)) hackMenuOpen = false;
            if (callNat<int>(0x580417101DDB492F, 0, 21)) {
                hackMenuOpen = false;
                if (hMenuIdx == 0 && laptopLevel > 0) {
                    robState = 2; lastTick = now;
                    timerSec = (laptopLevel == 1) ? 120 : (laptopLevel == 2 ? 60 : 30);
                    callNat<int>(0x142A02425FF02BD9, ped, "WORLD_HUMAN_STAND_MOBILE", 0, 1);
                } else if (hMenuIdx == 0) ShowMsg("~r~Laptop-t niya!");
            }
        }
    }
    if (IsGang(role) && robState == 2) {
        if (now - lastTick >= 1000ULL) { timerSec--; lastTick = now; }
        char hb[64]; std::snprintf(hb, 64, "~y~Xareke Hack-a (Lvl %d)... ~r~%02d:%02d", laptopLevel, timerSec / 60, timerSec % 60);
        ShowSub(hb);
        if (timerSec <= 0) {
            callNat<int>(0xE1EF3C1216AFF2CD, ped);
            int failChance = (laptopLevel == 1) ? 25 : (laptopLevel == 2 ? 10 : 0);
            if (failChance > 0 && callNat<int>(0xF2D49816A804D134, 1, 100) <= failChance) { robState = 1; ShowMsg("~r~HALAT KRD! ~w~Dubaray bkawa!"); }
            else {
                laptopLevel = 0; robState = 3; vaultOpen = true;
                for (int k = 0; k < 6; k++) lootTaken[k] = false;
                callNat<int>(0x0355FE116C892AE7, "PRISON_ALARMS", 0);
                callNat<int>(0x67C540AA08E4A6F5, -1, "Timer_10s", "DLC_HEIST_HACKING_SNAKE_SOUNDS", 1);
             ShowMsg("~g~BA SARKAWTWY HACK KRA! ~w~Dargaka krayawa, bcho naw xazenaka!");
                for (int idx = 0; idx < 32; idx++) { if (callNat<int>(0xB8DFD30D6973E135, idx)) { V3 tpPos = callNat<V3>(0x3FEF770D40960D5A, callNat<Ped>(0x43A66C31C68491C0, idx), 1); callNat<int>(0xE3AD2BDBAEE269AC, tpPos.x, tpPos.y, tpPos.z, 36, 0.0f, 0, 1, 0.0f); } }
            }
        }
    }
    if (IsPolice(role) && (vaultOpen || robState == 3)) {
        if (GetDist(pos, VAULT_X, VAULT_Y, 101.6f) < 35.0f) vaultOpen = true;
        ShowSub("~r~AGADARBA! ~w~Gang xareki dizikrdna la ~y~Bank ~w~(Mission Row Alarm)!");
    }
    if (IsGang(role) && robState == 3) {
        int rem = 0;
        for (int k = 0; k < 6; k++) { if (!lootTaken[k] && callNat<int>(0xAB0F816885B0E483, 38, lootX[k], lootY[k], VAULT_Z, 1.5f)) lootTaken[k] = true; if (!lootTaken[k]) {
            rem++; callNat<int>(0x28477EC23D892089, 1, lootX[k], lootY[k], 100.6f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.2f, 1.2f, 1.0f, 0, 255, 0, 180, 0, 1, 2, 0, 0, 0, 0);
            if (GetDist(pos, lootX[k], lootY[k], 101.6f) < 1.3f) {
                if (!hasBag) ShowSub("~r~Jamtay dzit niya! ~w~Sareta bcho jamta bkra!");
                else {
                    ShowSub("~g~[A] Xstna naw Jamta");
                    if (callNat<int>(0x580417101DDB492F, 0, 21)) {
                        lootTaken[k] = true; bagFull = true;
                        callNat<int>(0xE3AD2BDBAEE269AC, lootX[k], lootY[k], VAULT_Z, 38, 0.0f, 0, 1, 0.0f);

                        callNat<int>(0x142A02425FF02BD9, ped, "PROP_HUMAN_BUM_BIN", 0, 1);
                        scriptWait(1500);
                        callNat<int>(0xE1EF3C1216AFF2CD, ped);
                        int addAmt = (k == 5) ? 350000 : 250000;
                        dirtyMoney += addAmt;
                        char mSub[96]; std::snprintf(mSub, 96, "~g~Paray Rash ziad bw: ~y~+$%d ~w~| Koy Paray Rash: ~r~$%d", addAmt, dirtyMoney);
                        ShowSub(mSub); ShowMsg(mSub);
                    }
                }
            }
        }}
        if (rem == 0) { robState = 0; rob15MinEnd = now + 900000ULL; ShowMsg("~g~TEWAW BW! $1,600,000 kokrayawa! ~w~Dargaka krayawa, bcho darawa!"); }
    }
        if (rob15MinEnd > 0 && dirtyMoney > 0) {
        if (now < rob15MinEnd) {
            int rSec = (int)((rob15MinEnd - now) / 1000ULL) + 1;
            char rb[64]; std::snprintf(rb, 64, "~r~Kati Rakrdn: ~y~%02d:%02d", rSec / 60, rSec % 60);
            ShowSub(rb);
        }
            else if (rob15MinEnd > 0 && now >= rob15MinEnd) {
                  rob15MinEnd = 0; vaultOpen = false;
            if (IsGang(role) && !isEliminated && !isJailed) {
                ShowMsg("~g~15 Xulak tawaw bw! ~w~Bcho bo shweni spi krdnaway paraka!");
            }
            isEliminated = false;
        }
    }
          if (IsGang(role) && !isEliminated && !callNat<int>(0x3317DEDB88C95038, ped) && GetDist(pos, WASH_X, WASH_Y, WASH_Z) < 3.5f && !isWashing) {
        int aliveNearWash = 0;
        for (int i = 0; i < 32; i++) {
            int pPed = callNat<int>(0x43A66C31C68491C0, i);
            if (callNat<int>(0x7239B21A38F536BA, pPed) && !callNat<int>(0x3317DEDB88C95038, pPed)) {
                auto pPos = callNat<decltype(pos)>(0x3FEF770D40960D5A, pPed, true);
                if (GetDist(pPos, WASH_X, WASH_Y, WASH_Z) < 5.0f) aliveNearWash++;
            }
        }
        if (dirtyMoney > 0) {
            char wPrompt[110];
            if (aliveNearWash >= 2) std::snprintf(wPrompt, 110, "~g~[A] Spi krdnaway ~$%d (Dabash bo 2 kas: $%d)", dirtyMoney, dirtyMoney / 2);
            else std::snprintf(wPrompt, 110, "~g~[A] Spi krdnaway ~$%d (Tanya bo xot)", dirtyMoney);
            ShowSub(wPrompt);
            if (callNat<int>(0x580417101DDB492F, 0, 21)) {
                isWashing = true; washTimer = 30; lastTick = now;
              callNat<int>(0xE3AD2BDBAEE269AC, WASH_X, WASH_Y, WASH_Z, 37, 0.0f, 0, 1, 0.0f);  
            }
        } else if (aliveNearWash >= 2) {
            ShowSub("~y~Chawarwani hawrekat bka dugmay ~g~[A] ~y~dabgret bo dabashkrdni paraka!");
            if (callNat<int>(0xAB0F816885B0E483, 37, WASH_X, WASH_Y, WASH_Z, 6.0f)) {
                isWashing = true; washTimer = 30; lastTick = now;
             dirtyMoney = 1600000;   
            }
        } else {
            ShowSub("~r~Paray rasht pe nia!");
        }
    }
    if (isWashing) {
        if (callNat<int>(0x3317DEDB88C95038, ped) || isEliminated) {
            isWashing = false; dirtyMoney = 0; bagFull = false;
            ShowMsg("~r~Mrdt! Paray spi krdnawa fawta!");
        } else {
            if (now - lastTick >= 1000ULL) { washTimer--; lastTick = now; }
            char wb[64]; std::snprintf(wb, 64, "~g~Spi krdnaway para: ~y~%ds", washTimer);
            ShowSub(wb);
            if (washTimer <= 0) {
                isWashing = false;
                int aliveCount = 0;
                for (int i = 0; i < 32; i++) {
                    int pPed = callNat<int>(0x43A66C31C68491C0, i);
                    if (callNat<int>(0x7239B21A38F536BA, pPed) && !callNat<int>(0x3317DEDB88C95038, pPed)) {
                        auto pPos = callNat<decltype(pos)>(0x3FEF770D40960D5A, pPed, true);
                        if (GetDist(pPos, WASH_X, WASH_Y, WASH_Z) < 6.0f) aliveCount++;
                    }
                }
                int share = (aliveCount >= 2) ? (dirtyMoney / 2) : dirtyMoney;
                AddWalletCash(share);
               dirtyMoney = 0; bagFull = false; rob15MinEnd = now + 1800000ULL;
                char fMsg[110];
                if (aliveCount >= 2) std::snprintf(fMsg, 110, "~g~Paraka dabash kra! Bashi to (~y~$%d~g~) chwa sar hisabi aslit!", share);
                else std::snprintf(fMsg, 110, "~g~Paraka (~y~$%d~g~) spi krayawa u chwa sar hisabi aslit (CASH)!", share);
                ShowMsg(fMsg);
            }
        }
    }
        scriptWait(0);
    }
}
BOOL APIENTRY DllMain(HMODULE h, DWORD r, LPVOID p) { if (r == 1) scriptRegister(h, ScriptMain); else if (r == 2) scriptUnregister(h); return TRUE; }
