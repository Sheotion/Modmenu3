#pragma once
#include <windows.h>
#include <string>
#include <vector>

// ============================================================
// HotkeyConfig — Bindable hotkey with Hold vs Toggle mode
// ============================================================
struct HotkeyConfig {
    int  vk        = 0;      // Virtual key code, 0 = unbound
    bool hold_mode = false;  // true = active only while held, false = press toggles
    bool state     = false;  // Logical state (for stateless/one-shot triggers)
    bool waiting   = false;  // true while capturing a new keybind
    bool was_down  = false;  // edge detector state

    // Apply key state directly to a feature boolean every frame
    void ApplyState(bool& enabled, bool typing) {
        if (vk == 0 || waiting || typing) {
            was_down = (vk != 0) && ((GetAsyncKeyState(vk) & 0x8000) != 0);
            return;
        }
        bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
        if (hold_mode) {
            enabled = down;
        } else if (down && !was_down) {
            enabled = !enabled;
        }
        was_down = down;
    }

    // Returns true on rising edge (or while held if hold_mode)
    bool IsActive() const {
        if (vk == 0) return state;
        bool held = (GetAsyncKeyState(vk) & 0x8000) != 0;
        if (hold_mode) return held;
        return state;
    }

    bool PollEdge(bool typing = false) {
        if (vk == 0 || waiting || typing) {
            was_down = (vk != 0) && ((GetAsyncKeyState(vk) & 0x8000) != 0);
            return false;
        }
        bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
        bool edge = down && !was_down;
        was_down = down;
        return edge;
    }
};

// ============================================================
// EntityEntry — enemy/card catalog entry
// ============================================================
struct EntityEntry {
    int         monster_id = 0;
    std::string name;
    uintptr_t   address = 0;
    std::string type;                       // "Enemy" / "Card" / "Enemy(live)"
    std::vector<std::string> attack_names;  // Detected skills/triggers or default slots
    std::vector<int>         attack_ids;    // Optional BCBBEDMOKIF skill IDs
    bool        attacks_scanned = false;
};

// ============================================================
// MenuConfig — Full mod-menu state + inline hotkeys
// ============================================================
struct MenuConfig {
    bool show_menu = true;

    // ======== PLAYER ========
    bool god_mode        = false; HotkeyConfig hk_god_mode;
    bool invisible       = false; HotkeyConfig hk_invisible;
    bool auto_parry      = false; HotkeyConfig hk_auto_parry;
    bool auto_dodge      = false; HotkeyConfig hk_auto_dodge;
    bool unhittable      = false; HotkeyConfig hk_unhittable;
    bool multi_hit       = false; HotkeyConfig hk_multi_hit;
    int  multi_hit_count = 3;
    bool no_sprint_cd    = false; HotkeyConfig hk_no_sprint_cd;
    bool no_skill_cd     = false; HotkeyConfig hk_no_skill_cd;
    bool infinite_assist = false; HotkeyConfig hk_infinite_assist;

    bool  player_speed_en = false; HotkeyConfig hk_player_speed;
    float player_speed    = 1.5f;

    bool element_changer  = false; HotkeyConfig hk_element_changer;
    int  selected_element = 0;    // 0..11

    // Noclip / Fly
    bool  noclip           = false; HotkeyConfig noclip_hotkey;
    float noclip_speed     = 12.0f;
    bool  noclip_use_alt   = false; HotkeyConfig noclip_alt_hk;
    float noclip_alt_speed = 30.0f;

    // Character Modifier
    bool force_lv60_passive6 = false; HotkeyConfig hk_force_lv60;
    bool force_talent6       = false; HotkeyConfig hk_force_talent6;
    bool force_skill_lv12    = false; HotkeyConfig hk_force_skill12;
    bool unlock_all_agents   = false; HotkeyConfig hk_unlock_agents;
    bool unlock_all_skins    = false; HotkeyConfig hk_unlock_skins;
    int  forced_skin_id      = 0;

    // Attack Modifier Pack
    bool  dmg_mult_enabled   = false; HotkeyConfig hk_dmg_mult;
    float dmg_multiplier     = 5.0f;
    bool  one_shot_kill      = false; HotkeyConfig hk_one_shot;
    bool  always_crit        = false; HotkeyConfig hk_always_crit;
    bool  fast_anomaly       = false; HotkeyConfig hk_fast_anomaly;
    float anomaly_multiplier = 25.0f;
    bool  instant_sp         = false; HotkeyConfig hk_instant_sp;
    bool  instant_ult        = false; HotkeyConfig hk_instant_ult;
    bool  always_stun        = false; HotkeyConfig hk_always_stun;

    // ======== WORLD ========
    bool  game_speed_en            = false; HotkeyConfig hk_game_speed;
    float game_speed               = 1.5f;
    bool  fps_unlock               = true;  HotkeyConfig hk_fps_unlock;
    int   target_fps               = 144;
    bool  dumb_enemies             = false; HotkeyConfig hk_dumb_enemies;
    bool  freeze_enemies           = false; HotkeyConfig hk_freeze_enemies;
    bool  enemies_fight_each_other = false; HotkeyConfig hk_enemies_fight;

    bool  auto_skip      = false; HotkeyConfig hk_auto_skip;
    bool  skip_cutscenes = true;
    bool  skip_cosmic    = true;
    bool  auto_dialogues = false; HotkeyConfig hk_auto_dialogues;

    bool  mob_vacuum      = false; HotkeyConfig hk_mob_vacuum;
    float mob_vacuum_iv   = 0.25f;
    float mob_vacuum_dist = 5.0f;
    bool  kill_aura       = false; HotkeyConfig hk_kill_aura;
    float kill_aura_range = 25.0f;
    HotkeyConfig instant_win_hk;
    bool  instant_win_trig = false;

    // ======== VISUALS ========
    bool  fov_changer    = false; HotkeyConfig hk_fov_changer;
    float target_fov     = 75.0f;
    bool  uid_changer    = false; HotkeyConfig hk_uid_changer;
    char  custom_uid[32] = "1000000001";
    bool  enemy_esp      = false; HotkeyConfig hk_enemy_esp;
    bool  esp_boxes      = true;
    bool  esp_hp_bar     = true;
    bool  esp_stun_bar   = true;
    bool  esp_distance   = true;

    // ======== FUN ========
    bool  fun_scan_trigger         = false;
    bool  fun_scan_in_progress     = false;
    char  fun_search_filter[64]    = "";
    int   fun_selected_entity      = 0;
    bool  fun_spawn_only_trigger   = false;
    bool  fun_transform_trigger    = false;
    bool  fun_return_player_trig   = false;
    bool  fun_rescan_attacks_trig  = false;
    int   fun_selected_attack      = 0;
    bool  fun_trigger_attack       = false;
    int   fun_trigger_attack_idx   = -1;
    bool  fun_transform_active     = false;
    char  fun_db_source[64]        = "Not loaded";
    HotkeyConfig fun_attack_hks[12];
    HotkeyConfig hk_fun_return_player;

    bool  tpq_enabled = false;
    HotkeyConfig tpq_hotkey;

    // ======== SETON EXPLORER ========
    bool  show_dex_explorer   = false; HotkeyConfig hk_dex_explorer;
    bool  explorer_dock_right = true;
    float explorer_width      = 680.0f;
    float dex_auto_refresh    = 0.0f;

    // ======== SETTINGS ========
    bool  save_on_exit    = true;
    char  config_note[64] = "";
    HotkeyConfig menu_hk;            // Default INSERT

    bool Save(const char* path) const;
    bool Load(const char* path);
};

extern MenuConfig g_cfg;
extern std::vector<EntityEntry> g_entities;

namespace Menu {
    void Render();
    bool IsCapturingHotkey();
}
