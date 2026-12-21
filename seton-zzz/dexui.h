#pragma once
#include "imgui.h"
#include "imgui_internal.h"
#include "dex_icons.h"
#include "icon_cache.h"
#include <windows.h>
#include <cstdio>

// ============================================================
// DexUI — Zero-Animation Rectangular Section Rail, Pure-White
// Vector/PNG Icons, Instant Toggle Switches, Key Name Formatter
// ============================================================
namespace DexUI {

inline void DrawIcon(ImDrawList* dl, DexIcons::Type type, const ImVec2& topLeft, float size, float alpha = 1.0f) {
    const char* png = nullptr;
    switch (type) {
        case DexIcons::Type::Player:    png = "player";    break;
        case DexIcons::Type::World:     png = "world";     break;
        case DexIcons::Type::Visuals:   png = "visuals";   break;
        case DexIcons::Type::Fun:       png = "fun";       break;
        case DexIcons::Type::Scripts:   png = "scripts";   break;
        case DexIcons::Type::Settings:  png = "settings";  break;
        case DexIcons::Type::Refresh:   png = "dumper";    break;
        case DexIcons::Type::Move:      png = "transform"; break;
        case DexIcons::Type::Scale:     png = "transform"; break;
        case DexIcons::Type::Hierarchy: png = "entities";  break;
        case DexIcons::Type::Inspector: png = "inspector"; break;
    }
    if (png) IconCache::DrawIcon(dl, png, type, topLeft, size, alpha);
    else     DexIcons::Draw(dl, type, topLeft, size, alpha);
}

// ---- Wide Rectangular Section Rail (Zero animations, instant snap) ----
inline int SectionRail(int current, int count,
                       const char* const names[],
                       const DexIcons::Type icons[],
                       const char* str_id,
                       float width = 192.0f,
                       float height = 0.0f) {
    ImGui::BeginChild(str_id, ImVec2(width, height), ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float btnH = 48.0f;
    const float gap  = 6.0f;
    const float padX = 10.0f;
    const float btnW = width - padX * 2.0f;

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 2.0f);
    for (int i = 0; i < count; ++i) {
        if (i > 0) ImGui::SetCursorPosY(ImGui::GetCursorPosY() + gap);
        ImGui::SetCursorPosX(padX);

        ImGui::PushID(i);
        ImVec2 pMin = ImGui::GetCursorScreenPos();
        ImVec2 pMax(pMin.x + btnW, pMin.y + btnH);

        bool pressed = ImGui::InvisibleButton("##sec_rect", ImVec2(btnW, btnH));
        bool hovered = ImGui::IsItemHovered();
        bool active  = (i == current);

        if (active) {
            dl->AddRectFilled(pMin, pMax, IM_COL32(56, 189, 248, 38), 6.0f);
            dl->AddRect(pMin, pMax, IM_COL32(56, 189, 248, 160), 6.0f, 0, 1.25f);
        } else {
            dl->AddRectFilled(pMin, pMax, hovered ? IM_COL32(255, 255, 255, 24) : IM_COL32(255, 255, 255, 10), 6.0f);
            dl->AddRect(pMin, pMax, hovered ? IM_COL32(255, 255, 255, 36) : IM_COL32(255, 255, 255, 14), 6.0f, 0, 1.0f);
        }

        const float iconSize = btnH - 14.0f; // 34px pure-white icon
        ImVec2 iconPos(pMin.x + 12.0f, pMin.y + (btnH - iconSize) * 0.5f);
        DrawIcon(dl, icons[i], iconPos, iconSize, active ? 1.0f : (hovered ? 0.96f : 0.84f));

        ImVec2 txtSize = ImGui::CalcTextSize(names[i]);
        ImVec2 txtPos(iconPos.x + iconSize + 12.0f, pMin.y + (btnH - txtSize.y) * 0.5f);
        ImU32 txtCol = active ? IM_COL32(255, 255, 255, 255)
                              : (hovered ? IM_COL32(236, 242, 250, 245) : IM_COL32(198, 208, 224, 220));
        dl->AddText(txtPos, txtCol, names[i]);

        if (pressed) current = i;
        ImGui::PopID();
    }

    ImGui::EndChild();
    return current;
}

// ---- Section Header with Pure-White Icon ----
inline void SectionHeader(const char* title, const char* subtitle, DexIcons::Type icon = DexIcons::Type::Player) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    const float iconSize = 24.0f;
    DrawIcon(dl, icon, ImVec2(pos.x, pos.y - 2.0f), iconSize, 1.0f);

    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + iconSize + 10.0f);
    ImGui::TextColored(ImVec4(0.96f, 0.97f, 0.99f, 1.0f), "%s", title);
    if (subtitle && *subtitle) {
        ImGui::SameLine();
        ImGui::TextColored(ImVec4(0.56f, 0.62f, 0.70f, 1.0f), "- %s", subtitle);
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
}

// ---- Icon Button (pure-white icon + label) ----
inline bool IconButton(const char* label, DexIcons::Type icon, ImVec2 size = ImVec2(0, 28)) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 txtSize = ImGui::CalcTextSize(label);
    float h = size.y > 0.0f ? size.y : 28.0f;
    float iconSize = h - 8.0f;
    float w = size.x > 0.0f ? size.x : (iconSize + txtSize.x + 26.0f);

    ImVec2 pMin = ImGui::GetCursorScreenPos();
    ImVec2 pMax(pMin.x + w, pMin.y + h);
    bool pressed = ImGui::InvisibleButton(label, ImVec2(w, h));
    bool hovered = ImGui::IsItemHovered();
    bool held    = ImGui::IsItemActive();

    ImU32 bgCol = held
        ? IM_COL32(56, 189, 248, 75)
        : (hovered ? IM_COL32(255, 255, 255, 28) : IM_COL32(255, 255, 255, 14));
    dl->AddRectFilled(pMin, pMax, bgCol, 4.0f);
    dl->AddRect(pMin, pMax, IM_COL32(255, 255, 255, hovered ? 48 : 20), 4.0f, 0, 1.0f);

    ImVec2 iconPos(pMin.x + 8.0f, pMin.y + (h - iconSize) * 0.5f);
    DrawIcon(dl, icon, iconPos, iconSize, 1.0f);
    dl->AddText(ImVec2(iconPos.x + iconSize + 7.0f, pMin.y + (h - txtSize.y) * 0.5f),
                IM_COL32(245, 248, 252, 255), label);

    return pressed;
}

// ---- Instant Toggle Switch (ZERO lerp/animations, rectangular crisp style) ----
inline bool ToggleSwitch(const char* label, bool* v) {
    ImGuiWindow* window = ImGui::GetCurrentWindow();
    if (window->SkipItems) return false;

    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = window->GetID(label);
    const ImVec2 label_size = ImGui::CalcTextSize(label, nullptr, true);

    const float h = ImGui::GetFrameHeight() * 0.76f;
    const float w = h * 1.80f;
    const float r = 4.0f; // subtle clean rectangular radius (no pill)

    ImVec2 p = window->DC.CursorPos;
    float totalW = w + (label_size.x > 0.0f ? style.ItemInnerSpacing.x + label_size.x : 0.0f);
    const ImRect bb(p, ImVec2(p.x + totalW, p.y + ImMax(h, label_size.y)));
    ImGui::ItemSize(bb, style.FramePadding.y);
    if (!ImGui::ItemAdd(bb, id)) return false;

    bool hovered, held;
    bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held);
    if (pressed) {
        *v = !(*v);
        ImGui::MarkItemEdited(id);
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    float trackY = p.y + (bb.GetHeight() - h) * 0.5f;
    ImVec2 trackMin(p.x, trackY);
    ImVec2 trackMax(p.x + w, trackY + h);

    ImU32 bgCol = *v
        ? (hovered ? IM_COL32(72, 200, 252, 255) : IM_COL32(56, 189, 248, 255))
        : (hovered ? IM_COL32(52, 62, 82, 255)  : IM_COL32(34, 41, 56, 255));
    dl->AddRectFilled(trackMin, trackMax, bgCol, r);
    dl->AddRect(trackMin, trackMax, *v ? IM_COL32(125, 211, 252, 160) : IM_COL32(255, 255, 255, 25), r);

    float pad = 2.5f;
    float thumbW = (w - pad * 2.0f) * 0.48f;
    float tx0 = *v ? (trackMax.x - pad - thumbW) : (trackMin.x + pad);
    dl->AddRectFilled(ImVec2(tx0, trackY + pad), ImVec2(tx0 + thumbW, trackMax.y - pad),
                      IM_COL32(255, 255, 255, 255), 2.5f);

    if (label_size.x > 0.0f) {
        ImVec2 textPos(p.x + w + style.ItemInnerSpacing.x, p.y + (bb.GetHeight() - label_size.y) * 0.5f);
        ImGui::RenderText(textPos, label);
    }

    return pressed;
}

inline bool PillToggle(const char* label, bool* v) {
    return ToggleSwitch(label, v);
}

// ---- Key-name helper ----
inline void KeyName(int vk, char* out, size_t cap) {
    if (vk == 0) { snprintf(out, cap, "None"); return; }
    if (vk == VK_SHIFT || vk == VK_LSHIFT)          snprintf(out, cap, "LShift");
    else if (vk == VK_RSHIFT)                        snprintf(out, cap, "RShift");
    else if (vk == VK_CONTROL || vk == VK_LCONTROL)  snprintf(out, cap, "LCtrl");
    else if (vk == VK_RCONTROL)                      snprintf(out, cap, "RCtrl");
    else if (vk == VK_MENU || vk == VK_LMENU)        snprintf(out, cap, "LAlt");
    else if (vk == VK_RMENU)                         snprintf(out, cap, "RAlt");
    else if (vk >= 'A' && vk <= 'Z')                 snprintf(out, cap, "%c", vk);
    else if (vk >= '0' && vk <= '9')                 snprintf(out, cap, "%c", vk);
    else if (vk >= VK_F1 && vk <= VK_F12)            snprintf(out, cap, "F%d", vk - VK_F1 + 1);
    else if (vk == VK_SPACE)                         snprintf(out, cap, "Space");
    else if (vk == VK_TAB)                           snprintf(out, cap, "Tab");
    else if (vk == VK_CAPITAL)                       snprintf(out, cap, "Caps");
    else if (vk == VK_INSERT)                        snprintf(out, cap, "Ins");
    else if (vk == VK_HOME)                          snprintf(out, cap, "Home");
    else if (vk == VK_DELETE)                        snprintf(out, cap, "Del");
    else if (vk == VK_END)                           snprintf(out, cap, "End");
    else if (vk == VK_PRIOR)                         snprintf(out, cap, "PgUp");
    else if (vk == VK_NEXT)                          snprintf(out, cap, "PgDn");
    else if (vk == VK_UP)                            snprintf(out, cap, "Up");
    else if (vk == VK_DOWN)                          snprintf(out, cap, "Down");
    else if (vk == VK_LEFT)                          snprintf(out, cap, "Left");
    else if (vk == VK_RIGHT)                         snprintf(out, cap, "Right");
    else if (vk == VK_XBUTTON1)                      snprintf(out, cap, "Mouse4");
    else if (vk == VK_XBUTTON2)                      snprintf(out, cap, "Mouse5");
    else if (vk == VK_OEM_3)                         snprintf(out, cap, "~");
    else                                             snprintf(out, cap, "0x%02X", vk);
}

} // namespace DexUI
