#include "menu.h"
#include "theme.h"
#include "dexui.h"
#include "offsets.h"
#include "imgui.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>

MenuConfig g_cfg;
std::vector<EntityEntry> g_entities;

static HotkeyConfig* g_activeCapture = nullptr;

bool Menu::IsCapturingHotkey() {
    return g_activeCapture != nullptr && g_activeCapture->waiting;
}

static const char* ELEMENT_NAMES[] = {
    "Physical", "Fire", "Ice", "Electric", "Wind", "Ether",
    "Lumen", "FrostFire (Miyabi)", "Ether Auric Ink (Yixuan)",
    "Honed Edge (Shunguang)", "Sunbringer Fire", "ZhenZhen Assault"
};

// ============================================================
// Inline Right-Aligned 2-Button Hotkey Control ([Key] [Hld|Tgl])
// ============================================================
static void DrawInlineHotkey(const char* idSuffix, HotkeyConfig& hk, bool allowModeToggle = true) {
    ImGui::PushID(idSuffix);

    // Reserve right-aligned slot cleanly
    const float keyW  = 64.0f;
    const float modeW = allowModeToggle ? 46.0f : 0.0f;
    const float gap   = allowModeToggle ? 4.0f : 0.0f;
    const float total = keyW + modeW + gap;
    float rightEdge = ImGui::GetWindowContentRegionMax().x;
    float startX    = rightEdge - total;
    if (startX > ImGui::GetCursorPosX()) {
        ImGui::SameLine(startX);
    } else {
        ImGui::SameLine();
    }

    if (hk.waiting) {
        g_activeCapture = &hk;
        if (GetAsyncKeyState(VK_ESCAPE) & 0x8000) {
            hk.vk = 0;
            hk.waiting = false;
            g_activeCapture = nullptr;
        } else {
            for (int vk = 0x05; vk <= 0xFE; ++vk) {
                if (vk == VK_LBUTTON || vk == VK_RBUTTON || vk == VK_MBUTTON) continue;
                if (GetAsyncKeyState(vk) & 0x8000) {
                    hk.vk = vk;
                    hk.was_down = true;
                    hk.waiting = false;
                    g_activeCapture = nullptr;
                    break;
                }
            }
        }
    }

    char keyLabel[48];
    if (hk.waiting) {
        snprintf(keyLabel, sizeof(keyLabel), "...");
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.95f, 0.70f, 0.14f, 0.90f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.06f, 0.06f, 0.08f, 1.0f));
    } else {
        DexUI::KeyName(hk.vk, keyLabel, sizeof(keyLabel));
        ImGui::PushStyleColor(ImGuiCol_Button, hk.vk ? ImVec4(0.14f, 0.22f, 0.34f, 1.0f) : ImVec4(0.10f, 0.12f, 0.17f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text,   hk.vk ? ImVec4(0.88f, 0.95f, 1.00f, 1.0f) : ImVec4(0.55f, 0.60f, 0.68f, 1.0f));
    }

    if (ImGui::Button(keyLabel, ImVec2(keyW, 0))) {
        if (g_activeCapture && g_activeCapture != &hk) g_activeCapture->waiting = false;
        hk.waiting = !hk.waiting;
        g_activeCapture = hk.waiting ? &hk : nullptr;
    }
    ImGui::PopStyleColor(2);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Click to bind hotkey (ESC clears)");

    if (allowModeToggle) {
        ImGui::SameLine(0, gap);
        ImGui::PushStyleColor(ImGuiCol_Button, hk.hold_mode ? ImVec4(0.18f, 0.34f, 0.52f, 1.0f) : ImVec4(0.12f, 0.16f, 0.23f, 1.0f));
        if (ImGui::Button(hk.hold_mode ? "Hold##m" : "Tgl##m", ImVec2(modeW, 0))) {
            hk.hold_mode = !hk.hold_mode;
        }
        ImGui::PopStyleColor();
        if (ImGui::IsItemHovered())
            ImGui::SetTooltip("Mode: %s (click to switch Hold / Toggle)", hk.hold_mode ? "Hold" : "Toggle");
    }

    ImGui::PopID();
}

// Convenience feature row: toggle + right-aligned hotkey buttons
static bool FeatureToggleRow(const char* label, const char* idKey, bool* val, HotkeyConfig& hk) {
    bool changed = DexUI::ToggleSwitch(label, val);
    DrawInlineHotkey(idKey, hk, true);
    return changed;
}

// Toggle + inline compact slider + right-aligned hotkey buttons on same row
static void FeatureSliderFloatRow(const char* label, const char* idKey, bool* val, HotkeyConfig& hk,
                                  float* fval, float fmin, float fmax, const char* fmt) {
    DexUI::ToggleSwitch(label, val);
    if (*val) {
        ImGui::SameLine(210.0f);
        ImGui::SetNextItemWidth(175.0f);
        char sid[64];
        snprintf(sid, sizeof(sid), "##sl_%s", idKey);
        ImGui::SliderFloat(sid, fval, fmin, fmax, fmt);
    }
    DrawInlineHotkey(idKey, hk, true);
}

static void FeatureSliderIntRow(const char* label, const char* idKey, bool* val, HotkeyConfig& hk,
                                int* ival, int imin, int imax, const char* fmt) {
    DexUI::ToggleSwitch(label, val);
    if (*val) {
        ImGui::SameLine(210.0f);
        ImGui::SetNextItemWidth(175.0f);
        char sid[64];
        snprintf(sid, sizeof(sid), "##sli_%s", idKey);
        ImGui::SliderInt(sid, ival, imin, imax, fmt);
    }
    DrawInlineHotkey(idKey, hk, true);
}

// ============================================================
// Config persistence — JSON writer/parser
// ============================================================
static const char* CONFIG_PATH = "zzz_menu_config.json";

static void EscapeStr(const std::string& s, std::ostringstream& o) {
    o << '"';
    for (char c : s) {
        switch (c) {
            case '"':  o << "\\\""; break;
            case '\\': o << "\\\\"; break;
            case '\n': o << "\\n";  break;
            case '\r': o << "\\r";  break;
            case '\t': o << "\\t";  break;
            default:
                if ((unsigned char)c < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o << b; }
                else o << c;
        }
    }
    o << '"';
}
static void B(const char* k, bool v, bool first, std::ostringstream& o)  { if (!first) o << ','; o << '"' << k << "\":" << (v ? "true" : "false"); }
static void I(const char* k, int v, bool first, std::ostringstream& o)   { if (!first) o << ','; o << '"' << k << "\":" << v; }
static void F(const char* k, float v, bool first, std::ostringstream& o) { if (!first) o << ','; o << '"' << k << "\":" << v; }
static void S(const char* k, const std::string& v, bool first, std::ostringstream& o) { if (!first) o << ','; o << '"' << k << "\":"; EscapeStr(v, o); }
static void H(const char* k, const HotkeyConfig& hk, bool first, std::ostringstream& o) {
    if (!first) o << ',';
    o << '"' << k << "\":{\"vk\":" << hk.vk
      << ",\"hold\":" << (hk.hold_mode ? "true" : "false")
      << ",\"state\":" << (hk.state ? "true" : "false") << "}";
}

bool MenuConfig::Save(const char* path) const {
    if (!path) path = CONFIG_PATH;
    std::ostringstream o;
    o << '{';
    B("show_menu", show_menu, true, o);
    // Player
    B("god_mode", god_mode, false, o);
    B("invisible", invisible, false, o);
    B("auto_parry", auto_parry, false, o);
    B("auto_dodge", auto_dodge, false, o);
    B("unhittable", unhittable, false, o);
    B("multi_hit", multi_hit, false, o); I("multi_hit_count", multi_hit_count, false, o);
    B("no_sprint_cd", no_sprint_cd, false, o);
    B("no_skill_cd", no_skill_cd, false, o);
    B("infinite_assist", infinite_assist, false, o);
    B("player_speed_en", player_speed_en, false, o); F("player_speed", player_speed, false, o);
    B("element_changer", element_changer, false, o); I("selected_element", selected_element, false, o);
    B("noclip", noclip, false, o); F("noclip_speed", noclip_speed, false, o);
    B("noclip_use_alt", noclip_use_alt, false, o); F("noclip_alt_speed", noclip_alt_speed, false, o);
    B("force_lv60_passive6", force_lv60_passive6, false, o);
    B("force_talent6", force_talent6, false, o);
    B("force_skill_lv12", force_skill_lv12, false, o);
    B("unlock_all_agents", unlock_all_agents, false, o);
    B("unlock_all_skins", unlock_all_skins, false, o);
    I("forced_skin_id", forced_skin_id, false, o);
    B("dmg_mult_enabled", dmg_mult_enabled, false, o); F("dmg_multiplier", dmg_multiplier, false, o);
    B("one_shot_kill", one_shot_kill, false, o);
    B("always_crit", always_crit, false, o);
    B("fast_anomaly", fast_anomaly, false, o); F("anomaly_multiplier", anomaly_multiplier, false, o);
    B("instant_sp", instant_sp, false, o);
    B("instant_ult", instant_ult, false, o);
    B("always_stun", always_stun, false, o);
    // World
    B("game_speed_en", game_speed_en, false, o); F("game_speed", game_speed, false, o);
    B("fps_unlock", fps_unlock, false, o); I("target_fps", target_fps, false, o);
    B("dumb_enemies", dumb_enemies, false, o);
    B("freeze_enemies", freeze_enemies, false, o);
    B("enemies_fight_each_other", enemies_fight_each_other, false, o);
    B("auto_skip", auto_skip, false, o); B("skip_cutscenes", skip_cutscenes, false, o);
    B("skip_cosmic", skip_cosmic, false, o); B("auto_dialogues", auto_dialogues, false, o);
    B("mob_vacuum", mob_vacuum, false, o); F("mob_vacuum_iv", mob_vacuum_iv, false, o); F("mob_vacuum_dist", mob_vacuum_dist, false, o);
    B("kill_aura", kill_aura, false, o); F("kill_aura_range", kill_aura_range, false, o);
    // Visuals
    B("uid_changer", uid_changer, false, o); S("custom_uid", custom_uid, false, o);
    B("fov_changer", fov_changer, false, o); F("target_fov", target_fov, false, o);
    B("enemy_esp", enemy_esp, false, o);
    B("esp_boxes", esp_boxes, false, o);
    B("esp_hp_bar", esp_hp_bar, false, o);
    B("esp_stun_bar", esp_stun_bar, false, o);
    B("esp_distance", esp_distance, false, o);
    // Fun + Explorer
    B("tpq_enabled", tpq_enabled, false, o);
    B("show_dex_explorer", show_dex_explorer, false, o);
    B("explorer_dock_right", explorer_dock_right, false, o);
    F("explorer_width", explorer_width, false, o);
    F("dex_auto_refresh", dex_auto_refresh, false, o);
    // Settings
    B("save_on_exit", save_on_exit, false, o); S("config_note", config_note, false, o);

    // Every inline hotkey
    H("hk_god_mode", hk_god_mode, false, o);
    H("hk_invisible", hk_invisible, false, o);
    H("hk_auto_parry", hk_auto_parry, false, o);
    H("hk_auto_dodge", hk_auto_dodge, false, o);
    H("hk_unhittable", hk_unhittable, false, o);
    H("hk_multi_hit", hk_multi_hit, false, o);
    H("hk_no_sprint_cd", hk_no_sprint_cd, false, o);
    H("hk_no_skill_cd", hk_no_skill_cd, false, o);
    H("hk_infinite_assist", hk_infinite_assist, false, o);
    H("hk_player_speed", hk_player_speed, false, o);
    H("hk_element_changer", hk_element_changer, false, o);
    H("hk_noclip", noclip_hotkey, false, o);
    H("hk_noclip_alt", noclip_alt_hk, false, o);
    H("hk_force_lv60", hk_force_lv60, false, o);
    H("hk_force_talent6", hk_force_talent6, false, o);
    H("hk_force_skill12", hk_force_skill12, false, o);
    H("hk_unlock_agents", hk_unlock_agents, false, o);
    H("hk_unlock_skins", hk_unlock_skins, false, o);
    H("hk_dmg_mult", hk_dmg_mult, false, o);
    H("hk_one_shot", hk_one_shot, false, o);
    H("hk_always_crit", hk_always_crit, false, o);
    H("hk_fast_anomaly", hk_fast_anomaly, false, o);
    H("hk_instant_sp", hk_instant_sp, false, o);
    H("hk_instant_ult", hk_instant_ult, false, o);
    H("hk_always_stun", hk_always_stun, false, o);
    H("hk_game_speed", hk_game_speed, false, o);
    H("hk_fps_unlock", hk_fps_unlock, false, o);
    H("hk_dumb_enemies", hk_dumb_enemies, false, o);
    H("hk_freeze_enemies", hk_freeze_enemies, false, o);
    H("hk_enemies_fight", hk_enemies_fight, false, o);
    H("hk_mob_vacuum", hk_mob_vacuum, false, o);
    H("hk_kill_aura", hk_kill_aura, false, o);
    H("hk_auto_skip", hk_auto_skip, false, o);
    H("hk_auto_dialogues", hk_auto_dialogues, false, o);
    H("hk_instant_win", instant_win_hk, false, o);
    H("hk_fov_changer", hk_fov_changer, false, o);
    H("hk_uid_changer", hk_uid_changer, false, o);
    H("hk_enemy_esp", hk_enemy_esp, false, o);
    H("hk_tpq", tpq_hotkey, false, o);
    H("hk_fun_return_player", hk_fun_return_player, false, o);
    for (int i = 0; i < 12; ++i) {
        char ak[32];
        snprintf(ak, sizeof(ak), "hk_fun_atk_%d", i);
        H(ak, fun_attack_hks[i], false, o);
    }
    H("hk_dex_explorer", hk_dex_explorer, false, o);
    H("hk_menu", menu_hk, false, o);

    o << '}';
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f << o.str();
    return true;
}

namespace {
struct Json {
    const char* p = nullptr;
    void skip() { while (*p == ' ' || *p == '\n' || *p == '\t' || *p == '\r') ++p; }
    bool lit(const char* s) { size_t n = strlen(s); if (strncmp(p, s, n) == 0) { p += n; return true; } return false; }
    std::string str() {
        std::string out;
        if (*p != '"') { while (*p && *p != '"') ++p; if (!*p) return out; }
        ++p;
        while (*p && *p != '"') {
            if (*p == '\\' && p[1]) {
                switch (p[1]) {
                    case 'n': out += '\n'; break; case 'r': out += '\r'; break;
                    case 't': out += '\t'; break; case '"': out += '"'; break;
                    case '\\': out += '\\'; break; case '/': out += '/'; break;
                    default: out += p[1];
                }
                p += 2;
            } else { out += *p++; }
        }
        if (*p == '"') ++p;
        return out;
    }
};
} // namespace

static bool ApplyKV(MenuConfig& c, const std::string& k, const char*& vp) {
    Json j{vp};
    auto getB = [&]() { j.skip(); bool v = j.lit("true"); if (!v) j.lit("false"); return v; };
    auto getI = [&]() { j.skip(); return (int)strtol(j.p, (char**)&j.p, 10); };
    auto getF = [&]() { j.skip(); return strtof(j.p, (char**)&j.p); };
    auto getS = [&]() { j.skip(); return j.str(); };
    auto getH = [&](HotkeyConfig& hk) {
        j.skip();
        if (*j.p == '{') ++j.p;
        while (*j.p && *j.p != '}') {
            j.skip();
            if (*j.p != '"') { ++j.p; continue; }
            ++j.p;
            std::string hk_key;
            while (*j.p && *j.p != '"') hk_key += *j.p++;
            if (*j.p == '"') ++j.p;
            j.skip();
            if (*j.p == ':') ++j.p;
            if      (hk_key == "vk")    hk.vk        = getI();
            else if (hk_key == "hold")  hk.hold_mode = getB();
            else if (hk_key == "state") hk.state     = getB();
            j.skip();
            if (*j.p == ',') ++j.p;
        }
        if (*j.p == '}') ++j.p;
    };

    if (k == "show_menu") c.show_menu = getB();
    else if (k == "god_mode") c.god_mode = getB();
    else if (k == "invisible") c.invisible = getB();
    else if (k == "auto_parry") c.auto_parry = getB();
    else if (k == "auto_dodge") c.auto_dodge = getB();
    else if (k == "unhittable") c.unhittable = getB();
    else if (k == "multi_hit") c.multi_hit = getB();
    else if (k == "multi_hit_count") c.multi_hit_count = getI();
    else if (k == "no_sprint_cd") c.no_sprint_cd = getB();
    else if (k == "no_skill_cd") c.no_skill_cd = getB();
    else if (k == "infinite_assist") c.infinite_assist = getB();
    else if (k == "player_speed_en") c.player_speed_en = getB();
    else if (k == "player_speed") c.player_speed = getF();
    else if (k == "element_changer") c.element_changer = getB();
    else if (k == "selected_element") c.selected_element = getI();
    else if (k == "noclip") c.noclip = getB();
    else if (k == "noclip_speed") c.noclip_speed = getF();
    else if (k == "noclip_use_alt") c.noclip_use_alt = getB();
    else if (k == "noclip_alt_speed") c.noclip_alt_speed = getF();
    else if (k == "force_lv60_passive6") c.force_lv60_passive6 = getB();
    else if (k == "force_talent6") c.force_talent6 = getB();
    else if (k == "force_skill_lv12") c.force_skill_lv12 = getB();
    else if (k == "unlock_all_agents") c.unlock_all_agents = getB();
    else if (k == "unlock_all_skins") c.unlock_all_skins = getB();
    else if (k == "forced_skin_id") c.forced_skin_id = getI();
    else if (k == "dmg_mult_enabled") c.dmg_mult_enabled = getB();
    else if (k == "dmg_multiplier") c.dmg_multiplier = getF();
    else if (k == "one_shot_kill") c.one_shot_kill = getB();
    else if (k == "always_crit") c.always_crit = getB();
    else if (k == "fast_anomaly") c.fast_anomaly = getB();
    else if (k == "anomaly_multiplier") c.anomaly_multiplier = getF();
    else if (k == "instant_sp") c.instant_sp = getB();
    else if (k == "instant_ult") c.instant_ult = getB();
    else if (k == "always_stun") c.always_stun = getB();
    else if (k == "game_speed_en") c.game_speed_en = getB();
    else if (k == "game_speed") c.game_speed = getF();
    else if (k == "fps_unlock") c.fps_unlock = getB();
    else if (k == "target_fps") c.target_fps = getI();
    else if (k == "dumb_enemies") c.dumb_enemies = getB();
    else if (k == "freeze_enemies") c.freeze_enemies = getB();
    else if (k == "enemies_fight_each_other") c.enemies_fight_each_other = getB();
    else if (k == "auto_skip") c.auto_skip = getB();
    else if (k == "skip_cutscenes") c.skip_cutscenes = getB();
    else if (k == "skip_cosmic") c.skip_cosmic = getB();
    else if (k == "auto_dialogues") c.auto_dialogues = getB();
    else if (k == "mob_vacuum") c.mob_vacuum = getB();
    else if (k == "mob_vacuum_iv") c.mob_vacuum_iv = getF();
    else if (k == "mob_vacuum_dist") c.mob_vacuum_dist = getF();
    else if (k == "kill_aura") c.kill_aura = getB();
    else if (k == "kill_aura_range") c.kill_aura_range = getF();
    else if (k == "uid_changer") c.uid_changer = getB();
    else if (k == "custom_uid") { auto s = getS(); snprintf(c.custom_uid, sizeof(c.custom_uid), "%s", s.c_str()); }
    else if (k == "fov_changer") c.fov_changer = getB();
    else if (k == "target_fov") c.target_fov = getF();
    else if (k == "enemy_esp") c.enemy_esp = getB();
    else if (k == "esp_boxes") c.esp_boxes = getB();
    else if (k == "esp_hp_bar") c.esp_hp_bar = getB();
    else if (k == "esp_stun_bar") c.esp_stun_bar = getB();
    else if (k == "esp_distance") c.esp_distance = getB();
    else if (k == "tpq_enabled") c.tpq_enabled = getB();
    else if (k == "show_dex_explorer") c.show_dex_explorer = getB();
    else if (k == "explorer_dock_right") c.explorer_dock_right = getB();
    else if (k == "explorer_width") c.explorer_width = getF();
    else if (k == "dex_auto_refresh") c.dex_auto_refresh = getF();
    else if (k == "save_on_exit") c.save_on_exit = getB();
    else if (k == "config_note") { auto s = getS(); snprintf(c.config_note, sizeof(c.config_note), "%s", s.c_str()); }
    else if (k == "hk_god_mode") getH(c.hk_god_mode);
    else if (k == "hk_invisible") getH(c.hk_invisible);
    else if (k == "hk_auto_parry") getH(c.hk_auto_parry);
    else if (k == "hk_auto_dodge") getH(c.hk_auto_dodge);
    else if (k == "hk_unhittable") getH(c.hk_unhittable);
    else if (k == "hk_multi_hit") getH(c.hk_multi_hit);
    else if (k == "hk_no_sprint_cd") getH(c.hk_no_sprint_cd);
    else if (k == "hk_no_skill_cd") getH(c.hk_no_skill_cd);
    else if (k == "hk_infinite_assist") getH(c.hk_infinite_assist);
    else if (k == "hk_player_speed") getH(c.hk_player_speed);
    else if (k == "hk_element_changer") getH(c.hk_element_changer);
    else if (k == "hk_noclip") getH(c.noclip_hotkey);
    else if (k == "hk_noclip_alt") getH(c.noclip_alt_hk);
    else if (k == "hk_force_lv60") getH(c.hk_force_lv60);
    else if (k == "hk_force_talent6") getH(c.hk_force_talent6);
    else if (k == "hk_force_skill12") getH(c.hk_force_skill12);
    else if (k == "hk_unlock_agents") getH(c.hk_unlock_agents);
    else if (k == "hk_unlock_skins") getH(c.hk_unlock_skins);
    else if (k == "hk_dmg_mult") getH(c.hk_dmg_mult);
    else if (k == "hk_one_shot") getH(c.hk_one_shot);
    else if (k == "hk_always_crit") getH(c.hk_always_crit);
    else if (k == "hk_fast_anomaly") getH(c.hk_fast_anomaly);
    else if (k == "hk_instant_sp") getH(c.hk_instant_sp);
    else if (k == "hk_instant_ult") getH(c.hk_instant_ult);
    else if (k == "hk_always_stun") getH(c.hk_always_stun);
    else if (k == "hk_game_speed") getH(c.hk_game_speed);
    else if (k == "hk_fps_unlock") getH(c.hk_fps_unlock);
    else if (k == "hk_dumb_enemies") getH(c.hk_dumb_enemies);
    else if (k == "hk_freeze_enemies") getH(c.hk_freeze_enemies);
    else if (k == "hk_enemies_fight") getH(c.hk_enemies_fight);
    else if (k == "hk_mob_vacuum") getH(c.hk_mob_vacuum);
    else if (k == "hk_kill_aura") getH(c.hk_kill_aura);
    else if (k == "hk_auto_skip") getH(c.hk_auto_skip);
    else if (k == "hk_auto_dialogues") getH(c.hk_auto_dialogues);
    else if (k == "hk_instant_win") getH(c.instant_win_hk);
    else if (k == "hk_fov_changer") getH(c.hk_fov_changer);
    else if (k == "hk_uid_changer") getH(c.hk_uid_changer);
    else if (k == "hk_enemy_esp") getH(c.hk_enemy_esp);
    else if (k == "hk_tpq") getH(c.tpq_hotkey);
    else if (k == "hk_fun_return_player") getH(c.hk_fun_return_player);
    else if (k.rfind("hk_fun_atk_", 0) == 0) {
        int idx = atoi(k.c_str() + 11);
        if (idx >= 0 && idx < 12) getH(c.fun_attack_hks[idx]);
        else return false;
    }
    else if (k == "hk_dex_explorer") getH(c.hk_dex_explorer);
    else if (k == "hk_menu") getH(c.menu_hk);
    else return false;
    vp = j.p;
    return true;
}

bool MenuConfig::Load(const char* path) {
    if (!path) path = CONFIG_PATH;
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::string txt((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    const char* p = txt.c_str();
    Json j{p};
    j.skip();
    if (*j.p != '{') return false;
    ++j.p;
    while (*j.p && *j.p != '}') {
        j.skip();
        if (*j.p != '"') { if (*j.p) ++j.p; continue; }
        ++j.p;
        std::string key;
        while (*j.p && *j.p != '"') key += *j.p++;
        if (*j.p == '"') ++j.p;
        j.skip();
        if (*j.p == ':') ++j.p;
        ApplyKV(*this, key, j.p);
        j.skip();
        if (*j.p == ',') ++j.p;
    }
    return true;
}

// ============================================================
// MAIN MENU WINDOW — "seton-zzz version 0.1.0"
// Obsidian Dark Palette, Pure White Icons, Zero Animations,
// Inline Right-Aligned Hotkey Controls on Every Feature
// ============================================================
static const char* SECTION_NAMES[] = {
    "Player",
    "World",
    "Visuals",
    "Fun",
    "Explorer",
    "Settings",
};
static const DexIcons::Type SECTION_ICONS[] = {
    DexIcons::Type::Player,
    DexIcons::Type::World,
    DexIcons::Type::Visuals,
    DexIcons::Type::Fun,
    DexIcons::Type::Hierarchy,
    DexIcons::Type::Settings,
};

void Menu::Render() {
    if (!g_cfg.show_menu) return;

    static int section = 0;

    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowSize(ImVec2(980, 650), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(
        ImVec2(io.DisplaySize.x * 0.5f - 490.0f, io.DisplaySize.y * 0.5f - 325.0f),
        ImGuiCond_FirstUseEver
    );

    if (!ImGui::Begin("seton-zzz version 0.1.0", &g_cfg.show_menu,
                      ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar)) {
        ImGui::End();
        return;
    }

    float winH = ImGui::GetContentRegionAvail().y;

    // ---------- LEFT RECTANGULAR SECTION RAIL ----------
    section = DexUI::SectionRail(section, 6, SECTION_NAMES, SECTION_ICONS, "##rail", 196.0f, winH);

    ImGui::SameLine(0, 12);

    // ---------- CONTENT PANE (zero fade/slide animations) ----------
    ImGui::BeginChild("##content", ImVec2(0, winH), ImGuiChildFlags_Borders);

    switch (section) {
    // ========================================================
    case 0: DexUI::SectionHeader("Player", "Combat, Movement & Agents", DexIcons::Type::Player);
        ImGui::TextColored(Theme::Muted(), "Combat Protection & Reflexes");
        ImGui::Separator();
        FeatureToggleRow("God Mode (No Hit / No HP Drain)", "god_mode", &g_cfg.god_mode, g_cfg.hk_god_mode);
        FeatureToggleRow("Invisible (Enemies Ignore Player)", "invisible", &g_cfg.invisible, g_cfg.hk_invisible);
        FeatureToggleRow("Unhittable (Block Enemy OnHit)", "unhittable", &g_cfg.unhittable, g_cfg.hk_unhittable);
        FeatureToggleRow("Auto Parry (Yellow Flicker -> Assist)", "auto_parry", &g_cfg.auto_parry, g_cfg.hk_auto_parry);
        FeatureToggleRow("Auto Dodge (Red Flicker -> Evade)", "auto_dodge", &g_cfg.auto_dodge, g_cfg.hk_auto_dodge);
        FeatureSliderIntRow("Multi Hit", "multi_hit", &g_cfg.multi_hit, g_cfg.hk_multi_hit, &g_cfg.multi_hit_count, 2, 20, "%d hits");
        FeatureToggleRow("No Sprint / Dash Cooldown", "no_sprint_cd", &g_cfg.no_sprint_cd, g_cfg.hk_no_sprint_cd);
        FeatureToggleRow("No Skill / EX Cooldowns", "no_skill_cd", &g_cfg.no_skill_cd, g_cfg.hk_no_skill_cd);
        FeatureToggleRow("Infinite Assist Points", "infinite_assist", &g_cfg.infinite_assist, g_cfg.hk_infinite_assist);

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Movement & Element");
        ImGui::Separator();
        FeatureSliderFloatRow("Speed Changer", "player_speed", &g_cfg.player_speed_en, g_cfg.hk_player_speed, &g_cfg.player_speed, 0.5f, 15.0f, "%.2fx");

        DexUI::ToggleSwitch("Element Changer", &g_cfg.element_changer);
        if (g_cfg.element_changer) {
            ImGui::SameLine(210.0f);
            ImGui::SetNextItemWidth(220.0f);
            ImGui::Combo("##el", &g_cfg.selected_element, ELEMENT_NAMES, IM_ARRAYSIZE(ELEMENT_NAMES));
        }
        DrawInlineHotkey("element_changer", g_cfg.hk_element_changer, true);

        FeatureSliderFloatRow("Fly / Noclip (Space Up, Ctrl Down)", "noclip", &g_cfg.noclip, g_cfg.noclip_hotkey, &g_cfg.noclip_speed, 1.0f, 80.0f, "%.1f m/s");
        FeatureSliderFloatRow("Fly Alt Speed Boost", "noclip_alt", &g_cfg.noclip_use_alt, g_cfg.noclip_alt_hk, &g_cfg.noclip_alt_speed, 1.0f, 150.0f, "%.1f m/s");

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Characters & Outfits");
        ImGui::Separator();
        FeatureToggleRow("Unlock All Agents (Lineup & Team Edit)", "unlock_agents", &g_cfg.unlock_all_agents, g_cfg.hk_unlock_agents);
        FeatureToggleRow("Unlock All Outfits (Equip & Preview)", "unlock_skins", &g_cfg.unlock_all_skins, g_cfg.hk_unlock_skins);
        if (g_cfg.unlock_all_skins) {
            ImGui::SetNextItemWidth(160);
            ImGui::InputInt("Force Skin ID in Battle##skin", &g_cfg.forced_skin_id, 0, 0);
            ImGui::SameLine();
            ImGui::TextDisabled("0 = use equipped / clicked");
        }
        FeatureToggleRow("Force Lv.60 + Passive 6", "force_lv60", &g_cfg.force_lv60_passive6, g_cfg.hk_force_lv60);
        FeatureToggleRow("Force Mindscape / Talent 6", "force_talent6", &g_cfg.force_talent6, g_cfg.hk_force_talent6);
        FeatureToggleRow("Force Skill Lv.12", "force_skill12", &g_cfg.force_skill_lv12, g_cfg.hk_force_skill12);

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Attack Modifiers");
        ImGui::Separator();
        FeatureSliderFloatRow("Damage Multiplier", "dmg_mult", &g_cfg.dmg_mult_enabled, g_cfg.hk_dmg_mult, &g_cfg.dmg_multiplier, 1.0f, 100.0f, "%.1fx");
        FeatureToggleRow("One-Shot Kill", "one_shot", &g_cfg.one_shot_kill, g_cfg.hk_one_shot);
        FeatureToggleRow("100% Crit / Zero Enemy Resist", "always_crit", &g_cfg.always_crit, g_cfg.hk_always_crit);
        FeatureSliderFloatRow("Fast Anomaly / Abloom Buildup", "fast_anomaly", &g_cfg.fast_anomaly, g_cfg.hk_fast_anomaly, &g_cfg.anomaly_multiplier, 2.0f, 100.0f, "%.0fx");
        FeatureToggleRow("Instant Special Energy", "instant_sp", &g_cfg.instant_sp, g_cfg.hk_instant_sp);
        FeatureToggleRow("Instant Ultimate Decibels", "instant_ult", &g_cfg.instant_ult, g_cfg.hk_instant_ult);
        FeatureToggleRow("Always Stun / Daze", "always_stun", &g_cfg.always_stun, g_cfg.hk_always_stun);
        break;

    // ========================================================
    case 1: DexUI::SectionHeader("World", "Time, Enemies, Dialogues & Settlement", DexIcons::Type::World);
        ImGui::TextColored(Theme::Muted(), "Simulation");
        ImGui::Separator();
        FeatureSliderFloatRow("Game Speed", "game_speed", &g_cfg.game_speed_en, g_cfg.hk_game_speed, &g_cfg.game_speed, 0.05f, 10.0f, "%.2fx");
        FeatureSliderIntRow("FPS Unlock", "fps_unlock", &g_cfg.fps_unlock, g_cfg.hk_fps_unlock, &g_cfg.target_fps, 30, 360, "%d FPS");

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Enemies");
        ImGui::Separator();
        FeatureToggleRow("Dumb Enemies (AI Disabled)", "dumb_enemies", &g_cfg.dumb_enemies, g_cfg.hk_dumb_enemies);
        FeatureToggleRow("Freeze Enemies (Locked In Place)", "freeze_enemies", &g_cfg.freeze_enemies, g_cfg.hk_freeze_enemies);
        FeatureToggleRow("Enemies Fight Each Other", "enemies_fight", &g_cfg.enemies_fight_each_other, g_cfg.hk_enemies_fight);
        DexUI::ToggleSwitch("Mob Vacuum", &g_cfg.mob_vacuum);
        if (g_cfg.mob_vacuum) {
            ImGui::SameLine(210.0f); ImGui::SetNextItemWidth(115.0f); ImGui::SliderFloat("##vd", &g_cfg.mob_vacuum_dist, 2.0f, 30.0f, "%.1fm");
            ImGui::SameLine();        ImGui::SetNextItemWidth(105.0f); ImGui::SliderFloat("##vi", &g_cfg.mob_vacuum_iv, 0.05f, 3.0f, "%.2fs");
        }
        DrawInlineHotkey("mob_vacuum", g_cfg.hk_mob_vacuum, true);
        FeatureSliderFloatRow("Kill Aura", "kill_aura", &g_cfg.kill_aura, g_cfg.hk_kill_aura, &g_cfg.kill_aura_range, 5.0f, 100.0f, "%.0fm");

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Dialogue & Cutscenes");
        ImGui::Separator();
        FeatureToggleRow("Auto Dialogues (Finish / Fast Advance)", "auto_dialogues", &g_cfg.auto_dialogues, g_cfg.hk_auto_dialogues);
        FeatureToggleRow("Auto Skip Story & Cutscenes", "auto_skip", &g_cfg.auto_skip, g_cfg.hk_auto_skip);
        if (g_cfg.auto_skip) {
            DexUI::ToggleSwitch("Skip Video Cutscenes##sc", &g_cfg.skip_cutscenes);
            ImGui::SameLine();
            DexUI::ToggleSwitch("Skip Cosmic/Hollow##sco", &g_cfg.skip_cosmic);
        }

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Battle Outcome");
        ImGui::Separator();
        if (ImGui::Button("Instant Win", ImVec2(170, 0))) g_cfg.instant_win_trig = true;
        ImGui::SameLine(); ImGui::TextDisabled("Immediate dungeon / battle clear");
        DrawInlineHotkey("instant_win", g_cfg.instant_win_hk, false);
        break;

    // ========================================================
    case 2: DexUI::SectionHeader("Visuals", "Camera, Identity & Live ESP", DexIcons::Type::Visuals);
        ImGui::TextColored(Theme::Muted(), "Camera");
        ImGui::Separator();
        FeatureSliderFloatRow("FOV Changer", "fov_changer", &g_cfg.fov_changer, g_cfg.hk_fov_changer, &g_cfg.target_fov, 20.0f, 150.0f, "%.1f deg");

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Enemy ESP Overlay");
        ImGui::Separator();
        FeatureToggleRow("Enable Enemy ESP (Boxes / HP / Stun)", "enemy_esp", &g_cfg.enemy_esp, g_cfg.hk_enemy_esp);
        if (g_cfg.enemy_esp) {
            DexUI::ToggleSwitch("2D Boxes##espbox", &g_cfg.esp_boxes);
            ImGui::SameLine();
            DexUI::ToggleSwitch("HP Bar##esphp", &g_cfg.esp_hp_bar);
            ImGui::SameLine();
            DexUI::ToggleSwitch("Stun Bar##espstun", &g_cfg.esp_stun_bar);
            ImGui::SameLine();
            DexUI::ToggleSwitch("Distance##espdist", &g_cfg.esp_distance);
        }

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Identity");
        ImGui::Separator();
        DexUI::ToggleSwitch("UID Changer", &g_cfg.uid_changer);
        if (g_cfg.uid_changer) {
            ImGui::SameLine(210.0f);
            ImGui::SetNextItemWidth(200.0f);
            ImGui::InputText("##uid", g_cfg.custom_uid, sizeof(g_cfg.custom_uid));
        }
        DrawInlineHotkey("uid_changer", g_cfg.hk_uid_changer, true);
        break;

    // ========================================================
    case 3: DexUI::SectionHeader("Fun", "Enemy Catalog, Spawn, Transform & Quest Teleport", DexIcons::Type::Fun);
        if (ImGui::CollapsingHeader("Enemy Catalog - Spawn & Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
            if (g_cfg.fun_scan_in_progress) {
                ImGui::TextColored(Theme::Warn(), "Loading Monster Catalog...");
            } else {
                if (ImGui::Button("Load Enemy List", ImVec2(180, 0))) {
                    g_cfg.fun_scan_trigger = true;
                    g_cfg.fun_scan_in_progress = true;
                    g_entities.clear();
                    g_cfg.fun_selected_entity = 0;
                }
                ImGui::SameLine();
                ImGui::TextDisabled("Count: %d (%s)", (int)g_entities.size(), g_cfg.fun_db_source);
            }
            FeatureToggleRow("Freeze Scene Enemies", "fun_freeze", &g_cfg.freeze_enemies, g_cfg.hk_freeze_enemies);

            if (!g_entities.empty()) {
                ImGui::Separator();
                ImGui::SetNextItemWidth(-1);
                ImGui::InputTextWithHint("##entfilter", "Search enemy by name or ID...", g_cfg.fun_search_filter, sizeof(g_cfg.fun_search_filter));
                std::string filterLower;
                for (char ch : std::string(g_cfg.fun_search_filter)) filterLower += (char)tolower((unsigned char)ch);
                std::vector<int> filteredIdx;
                std::vector<const char*> names;
                filteredIdx.reserve(g_entities.size());
                names.reserve(g_entities.size());
                for (int i = 0; i < (int)g_entities.size(); ++i) {
                    if (!filterLower.empty()) {
                        std::string nameLower;
                        for (char ch : g_entities[i].name) nameLower += (char)tolower((unsigned char)ch);
                        if (nameLower.find(filterLower) == std::string::npos) continue;
                    }
                    filteredIdx.push_back(i);
                    names.push_back(g_entities[i].name.c_str());
                }
                int listSel = 0;
                for (int k = 0; k < (int)filteredIdx.size(); ++k)
                    if (filteredIdx[k] == g_cfg.fun_selected_entity) { listSel = k; break; }
                ImGui::SetNextItemWidth(-1);
                if (ImGui::ListBox("##entlist", &listSel, names.data(), (int)names.size(), 7)) {
                    if (listSel >= 0 && listSel < (int)filteredIdx.size())
                        g_cfg.fun_selected_entity = filteredIdx[listSel];
                }
                if (!filteredIdx.empty() && (g_cfg.fun_selected_entity < 0 || g_cfg.fun_selected_entity >= (int)g_entities.size()))
                    g_cfg.fun_selected_entity = filteredIdx[0];

                auto& sel = g_entities[g_cfg.fun_selected_entity];
                ImGui::Text("Selected: %s | %s | ID %d", sel.name.c_str(), sel.type.c_str(), sel.monster_id);
                if (ImGui::Button("Spawn Enemy", ImVec2(125, 0))) g_cfg.fun_spawn_only_trigger = true;
                ImGui::SameLine();
                if (ImGui::Button("Spawn & Control", ImVec2(140, 0))) g_cfg.fun_transform_trigger = true;
                ImGui::SameLine();
                if (ImGui::Button("Detect Attacks", ImVec2(125, 0))) g_cfg.fun_rescan_attacks_trig = true;
                ImGui::SameLine();
                DexUI::ToggleSwitch("Maintain##mtp", &g_cfg.fun_transform_active);

                if (ImGui::Button("Return to Player", ImVec2(150, 0))) g_cfg.fun_return_player_trig = true;
                ImGui::SameLine();
                ImGui::TextDisabled("Exit monster control");
                DrawInlineHotkey("fun_ret_player", g_cfg.hk_fun_return_player, false);

                if (!sel.attack_names.empty()) {
                    ImGui::Spacing();
                    ImGui::TextColored(Theme::Muted(), "Detected / Bindable Attacks (%s):", sel.attacks_scanned ? "Live Skills" : "Default");
                    int maxShow = (int)sel.attack_names.size();
                    if (maxShow > 12) maxShow = 12;
                    ImGui::BeginChild("##atkbinds", ImVec2(0, 175), ImGuiChildFlags_Borders);
                    for (int ai = 0; ai < maxShow; ++ai) {
                        ImGui::PushID(ai);
                        if (ImGui::Button("Cast##atk", ImVec2(52, 0))) {
                            g_cfg.fun_selected_attack = ai;
                            g_cfg.fun_trigger_attack_idx = ai;
                            g_cfg.fun_trigger_attack = true;
                        }
                        ImGui::SameLine();
                        bool isSelAtk = (g_cfg.fun_selected_attack == ai);
                        if (ImGui::Selectable(sel.attack_names[ai].c_str(), isSelAtk, 0, ImVec2(280, 0)))
                            g_cfg.fun_selected_attack = ai;
                        DrawInlineHotkey("atk_hk", g_cfg.fun_attack_hks[ai], false);
                        ImGui::PopID();
                    }
                    ImGui::EndChild();
                }
            }
        }

        if (ImGui::CollapsingHeader("Teleport to Quest", ImGuiTreeNodeFlags_DefaultOpen)) {
            FeatureToggleRow("Enable Quest Teleport", "tpq", &g_cfg.tpq_enabled, g_cfg.tpq_hotkey);
            if (ImGui::Button("Teleport Now", ImVec2(160, 0))) g_cfg.tpq_hotkey.state = true;
            ImGui::SameLine();
            ImGui::TextDisabled("Hold = continuous TP; Toggle = teleport on press");
        }
        break;

    // ========================================================
    case 4: DexUI::SectionHeader("Seton Explorer", "Full Dex++ Unity Suite", DexIcons::Type::Hierarchy);
        FeatureToggleRow("Open Seton Explorer Suite", "dex_explorer", &g_cfg.show_dex_explorer, g_cfg.hk_dex_explorer);
        DexUI::ToggleSwitch("Dock to right edge of screen", &g_cfg.explorer_dock_right);
        ImGui::SetNextItemWidth(220);
        ImGui::SliderFloat("Workspace Width##exw", &g_cfg.explorer_width, 460.0f, 1200.0f, "%.0f px");
        ImGui::SetNextItemWidth(220);
        ImGui::SliderFloat("Auto-refresh interval##exr", &g_cfg.dex_auto_refresh, 0.0f, 30.0f, "%.1f s");
        ImGui::TextDisabled("Includes Explorer, Properties, Console, Method Inspector, Save Instance, 3D Preview & Settings.");
        break;

    // ========================================================
    case 5: DexUI::SectionHeader("Settings", "Config & Master Hotkey", DexIcons::Type::Settings);
        ImGui::TextColored(Theme::Muted(), "Configuration");
        ImGui::Separator();
        ImGui::SetNextItemWidth(300);
        ImGui::InputText("Note (saved with config)", g_cfg.config_note, sizeof(g_cfg.config_note));
        DexUI::ToggleSwitch("Save config on exit", &g_cfg.save_on_exit);
        if (ImGui::Button("Save Config Now", ImVec2(150, 0))) g_cfg.Save(nullptr);
        ImGui::SameLine();
        if (ImGui::Button("Reload Config", ImVec2(140, 0))) g_cfg.Load(nullptr);

        ImGui::Spacing(); ImGui::TextColored(Theme::Muted(), "Master Menu Toggle");
        ImGui::Separator();
        ImGui::TextUnformatted("Menu Open / Close Hotkey");
        DrawInlineHotkey("menu_hk", g_cfg.menu_hk, false);
        ImGui::TextDisabled("Default: INSERT. Press END to unload.");
        break;
    }

    ImGui::EndChild();
    ImGui::End();
}
