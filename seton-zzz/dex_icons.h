#pragma once
#include "imgui.h"
#include <cmath>
#include <string>

// ============================================================
// DexIcons — Dual Icon Engine
//   1) Draw(...)         : Pure white (#FFFFFF) icons for Obsidian Main Menu
//   2) DrawDexClass(...) : Colored Dex++ v3.0 Unity/Explorer icons
// ============================================================
namespace DexIcons {

enum class Type {
    Player = 0,
    World,
    Visuals,
    Fun,
    Scripts,
    Settings,
    Refresh,
    Move,
    Scale,
    Hierarchy,
    Inspector
};

enum class DexClassIcon {
    Scene = 0,
    GameObject,
    Transform,
    Camera,
    Light,
    Animator,
    Renderer,
    Physics,
    Collider,
    Audio,
    UI,
    Text,
    Script,
    Folder,
    Particle,
    Network,
    Generic,
    // Toolbar / Context Misc Icons (Dex++ MiscIcons equivalent)
    Cut,
    Copy,
    Paste,
    Delete,
    Duplicate,
    Rename,
    Teleport,
    Expand,
    Collapse,
    Console,
    Save,
    Preview3D,
    SelectPart
};

inline ImU32 ColorForDexClass(DexClassIcon icon) {
    switch (icon) {
        case DexClassIcon::Scene:       return IM_COL32(255, 196,  64, 255); // Gold
        case DexClassIcon::GameObject:  return IM_COL32( 78, 178, 255, 255); // Sky Blue
        case DexClassIcon::Transform:   return IM_COL32( 74, 222, 128, 255); // Emerald Green
        case DexClassIcon::Camera:      return IM_COL32( 56, 217, 217, 255); // Cyan
        case DexClassIcon::Light:       return IM_COL32(253, 224,  71, 255); // Bright Yellow
        case DexClassIcon::Animator:    return IM_COL32(192, 132, 252, 255); // Lavender Purple
        case DexClassIcon::Renderer:    return IM_COL32(251, 146,  60, 255); // Orange
        case DexClassIcon::Physics:     return IM_COL32(248, 113, 113, 255); // Coral Red
        case DexClassIcon::Collider:    return IM_COL32(134, 239, 172, 255); // Mint
        case DexClassIcon::Audio:       return IM_COL32(244, 114, 182, 255); // Pink
        case DexClassIcon::UI:          return IM_COL32( 96, 165, 250, 255); // Blue
        case DexClassIcon::Text:        return IM_COL32(226, 232, 240, 255); // Silver White
        case DexClassIcon::Script:      return IM_COL32( 52, 211, 153, 255); // Code Green
        case DexClassIcon::Folder:      return IM_COL32(250, 204,  21, 255); // Folder Yellow
        case DexClassIcon::Particle:    return IM_COL32(232, 121, 249, 255); // Magenta
        case DexClassIcon::Network:     return IM_COL32( 45, 212, 191, 255); // Teal
        case DexClassIcon::Cut:         return IM_COL32(248, 113, 113, 255);
        case DexClassIcon::Copy:        return IM_COL32( 96, 165, 250, 255);
        case DexClassIcon::Paste:       return IM_COL32( 74, 222, 128, 255);
        case DexClassIcon::Delete:      return IM_COL32(239,  68,  68, 255);
        case DexClassIcon::Duplicate:   return IM_COL32(129, 140, 248, 255);
        case DexClassIcon::Rename:      return IM_COL32(251, 191,  36, 255);
        case DexClassIcon::Teleport:    return IM_COL32( 34, 211, 238, 255);
        case DexClassIcon::Console:     return IM_COL32(251, 191,  36, 255);
        case DexClassIcon::Save:        return IM_COL32(167, 139, 250, 255);
        case DexClassIcon::Preview3D:   return IM_COL32( 56, 189, 248, 255);
        case DexClassIcon::SelectPart:  return IM_COL32(250, 204,  21, 255);
        default:                        return IM_COL32(165, 180, 202, 255);
    }
}

inline DexClassIcon ClassifyClassName(const std::string& cls) {
    auto has = [&cls](const char* k) { return cls.find(k) != std::string::npos; };
    if (has("DontDestroy") || has("SceneRoot") || has("Scene")) return DexClassIcon::Scene;
    if (has("Camera"))                                          return DexClassIcon::Camera;
    if (has("Light"))                                           return DexClassIcon::Light;
    if (has("Animator") || has("Animation"))                    return DexClassIcon::Animator;
    if (has("Particle") || has("VFX") || has("Trail"))          return DexClassIcon::Particle;
    if (has("Renderer") || has("Mesh") || has("Sprite"))        return DexClassIcon::Renderer;
    if (has("Collider"))                                        return DexClassIcon::Collider;
    if (has("Rigid") || has("CharacterController") || has("Phys")) return DexClassIcon::Physics;
    if (has("Audio") || has("Cri") || has("Ak"))                return DexClassIcon::Audio;
    if (has("Text") || has("TMP"))                              return DexClassIcon::Text;
    if (has("Canvas") || has("Image") || has("Button") || has("RectTransform")) return DexClassIcon::UI;
    if (has("Transform"))                                       return DexClassIcon::Transform;
    if (has("Net"))                                             return DexClassIcon::Network;
    if (has("Controller") || has("Manager") || has("Subsystem") || has("Mono")) return DexClassIcon::Script;
    if (has("GameObject"))                                      return DexClassIcon::GameObject;
    return DexClassIcon::GameObject;
}

// ---- Pure-white Main Menu vector icons ----
inline void Draw(ImDrawList* dl, Type type, ImVec2 topLeft, float size, float alpha = 1.0f) {
    if (!dl || size <= 1.0f) return;

    const ImU32 white = IM_COL32(255, 255, 255, (int)(alpha * 255.0f));
    const float s = size / 24.0f;
    const float tm = 1.9f * s;
    const float t = (tm > 1.6f) ? tm : 1.6f;
    auto P = [&](float x, float y) -> ImVec2 { return ImVec2(topLeft.x + x * s, topLeft.y + y * s); };

    switch (type) {
    case Type::Player:
        dl->AddCircle(P(12.0f, 7.25f), 3.5f * s, white, 24, t);
        dl->AddBezierCubic(P(4.75f, 20.0f), P(5.5f, 14.2f), P(18.5f, 14.2f), P(19.25f, 20.0f), white, t, 20);
        dl->AddLine(P(19.0f, 4.5f), P(19.0f, 8.5f), white, t);
        dl->AddLine(P(17.0f, 6.5f), P(21.0f, 6.5f), white, t);
        break;
    case Type::World:
        dl->AddCircle(P(12.0f, 12.0f), 8.75f * s, white, 32, t);
        dl->AddBezierCubic(P(12.0f, 3.25f), P(7.0f, 7.5f), P(7.0f, 16.5f), P(12.0f, 20.75f), white, t * 0.9f, 18);
        dl->AddBezierCubic(P(12.0f, 3.25f), P(17.0f, 7.5f), P(17.0f, 16.5f), P(12.0f, 20.75f), white, t * 0.9f, 18);
        dl->AddLine(P(3.8f, 9.25f), P(20.2f, 9.25f), white, t * 0.9f);
        dl->AddLine(P(3.8f, 14.75f), P(20.2f, 14.75f), white, t * 0.9f);
        break;
    case Type::Visuals:
        dl->AddBezierCubic(P(2.75f, 12.0f), P(6.5f, 6.0f), P(17.5f, 6.0f), P(21.25f, 12.0f), white, t, 20);
        dl->AddBezierCubic(P(2.75f, 12.0f), P(6.5f, 18.0f), P(17.5f, 18.0f), P(21.25f, 12.0f), white, t, 20);
        dl->AddCircle(P(12.0f, 12.0f), 2.85f * s, white, 24, t);
        break;
    case Type::Fun: {
        ImVec2 poly[6] = { P(12,3), P(20,7.5f), P(20,16.5f), P(12,21), P(4,16.5f), P(4,7.5f) };
        dl->AddPolyline(poly, 6, white, ImDrawFlags_Closed, t);
        dl->AddLine(P(12,12), P(20,7.5f), white, t * 0.9f);
        dl->AddLine(P(12,12), P(4,7.5f),  white, t * 0.9f);
        dl->AddLine(P(12,12), P(12,21),   white, t * 0.9f);
        break;
    }
    case Type::Scripts:
        dl->AddLine(P(8.5f, 7.5f), P(4.0f, 12.0f), white, t);
        dl->AddLine(P(4.0f, 12.0f), P(8.5f, 16.5f), white, t);
        dl->AddLine(P(15.5f, 7.5f), P(20.0f, 12.0f), white, t);
        dl->AddLine(P(20.0f, 12.0f), P(15.5f, 16.5f), white, t);
        dl->AddLine(P(13.5f, 5.5f), P(10.5f, 18.5f), white, t);
        break;
    case Type::Settings:
        dl->AddLine(P(4.0f, 7.0f),  P(20.0f, 7.0f),  white, t);
        dl->AddLine(P(4.0f, 12.0f), P(20.0f, 12.0f), white, t);
        dl->AddLine(P(4.0f, 17.0f), P(20.0f, 17.0f), white, t);
        dl->AddCircleFilled(P(8.75f, 7.0f),   2.3f * s, white, 16);
        dl->AddCircleFilled(P(15.25f, 12.0f), 2.3f * s, white, 16);
        dl->AddCircleFilled(P(10.25f, 17.0f), 2.3f * s, white, 16);
        break;
    case Type::Refresh:
        dl->PathArcTo(P(12.0f, 12.0f), 7.5f * s, -2.5f, 2.2f, 24);
        dl->PathStroke(white, 0, t);
        dl->AddTriangleFilled(P(18.5f, 6.0f), P(14.0f, 6.0f), P(18.5f, 10.5f), white);
        break;
    case Type::Move:
        dl->AddLine(P(12.0f, 3.5f), P(12.0f, 20.5f), white, t);
        dl->AddLine(P(3.5f, 12.0f), P(20.5f, 12.0f), white, t);
        dl->AddTriangleFilled(P(12.0f, 2.5f), P(9.5f, 6.0f), P(14.5f, 6.0f), white);
        dl->AddTriangleFilled(P(12.0f, 21.5f), P(9.5f, 18.0f), P(14.5f, 18.0f), white);
        dl->AddTriangleFilled(P(2.5f, 12.0f), P(6.0f, 9.5f), P(6.0f, 14.5f), white);
        dl->AddTriangleFilled(P(21.5f, 12.0f), P(18.0f, 9.5f), P(18.0f, 14.5f), white);
        break;
    case Type::Scale:
        dl->AddRect(P(4.5f, 4.5f), P(19.5f, 19.5f), white, 2.0f * s, 0, t * 0.9f);
        dl->AddRectFilled(P(3.2f, 3.2f), P(6.8f, 6.8f), white);
        dl->AddRectFilled(P(17.2f, 3.2f), P(20.8f, 6.8f), white);
        dl->AddRectFilled(P(3.2f, 17.2f), P(6.8f, 20.8f), white);
        dl->AddRectFilled(P(17.2f, 17.2f), P(20.8f, 20.8f), white);
        break;
    case Type::Hierarchy:
        dl->AddRect(P(4.0f, 4.0f), P(10.5f, 10.5f), white, 1.5f * s, 0, t);
        dl->AddRect(P(13.5f, 4.0f), P(20.0f, 10.5f), white, 1.5f * s, 0, t);
        dl->AddRect(P(8.75f, 13.5f), P(15.25f, 20.0f), white, 1.5f * s, 0, t);
        dl->AddLine(P(7.25f, 10.5f), P(7.25f, 12.0f), white, t * 0.85f);
        dl->AddLine(P(16.75f, 10.5f), P(16.75f, 12.0f), white, t * 0.85f);
        dl->AddLine(P(7.25f, 12.0f), P(16.75f, 12.0f), white, t * 0.85f);
        dl->AddLine(P(12.0f, 12.0f), P(12.0f, 13.5f), white, t * 0.85f);
        break;
    case Type::Inspector:
        dl->AddRect(P(3.75f, 4.0f), P(20.25f, 20.0f), white, 2.25f * s, 0, t);
        dl->AddLine(P(7.5f, 9.25f), P(12.5f, 9.25f), white, t);
        dl->AddLine(P(7.5f, 13.0f), P(16.5f, 13.0f), white, t);
        dl->AddLine(P(7.5f, 16.75f), P(14.0f, 16.75f), white, t);
        dl->AddCircleFilled(P(16.25f, 9.25f), 1.5f * s, white, 12);
        break;
    }
}

// ---- Colored Dex++ v3.0 vector icons (Unity Explorer / Toolbar) ----
inline void DrawDexClass(ImDrawList* dl, DexClassIcon icon, ImVec2 topLeft, float size, ImU32 col = 0) {
    if (!dl || size <= 1.0f) return;
    if (col == 0) col = ColorForDexClass(icon);
    const float s = size / 16.0f;
    const float t = (1.5f * s > 1.2f) ? 1.5f * s : 1.2f;
    auto P = [&](float x, float y) -> ImVec2 { return ImVec2(topLeft.x + x * s, topLeft.y + y * s); };

    switch (icon) {
    case DexClassIcon::Scene:
    case DexClassIcon::Folder:
        dl->AddRectFilled(P(1.5f, 3.0f), P(7.0f, 5.5f), col, 1.0f);
        dl->AddRectFilled(P(1.5f, 4.5f), P(14.5f, 13.5f), col, 1.5f);
        break;
    case DexClassIcon::GameObject: {
        ImVec2 hex[6] = { P(8,1.8f), P(13.8f,5), P(13.8f,11), P(8,14.2f), P(2.2f,11), P(2.2f,5) };
        dl->AddPolyline(hex, 6, col, ImDrawFlags_Closed, t);
        dl->AddLine(P(8,8), P(13.8f,5), col, t * 0.85f);
        dl->AddLine(P(8,8), P(2.2f,5),  col, t * 0.85f);
        dl->AddLine(P(8,8), P(8,14.2f), col, t * 0.85f);
        break;
    }
    case DexClassIcon::Transform:
        dl->AddLine(P(8, 2), P(8, 14), col, t);
        dl->AddLine(P(2, 8), P(14, 8), col, t);
        dl->AddTriangleFilled(P(8,1.2f), P(6,4), P(10,4), col);
        dl->AddTriangleFilled(P(14.8f,8), P(12,6), P(12,10), col);
        dl->AddCircleFilled(P(8,8), 1.8f * s, IM_COL32(255,255,255,240), 10);
        break;
    case DexClassIcon::Camera:
        dl->AddRectFilled(P(1.8f, 4.5f), P(10.5f, 11.5f), col, 1.5f);
        dl->AddTriangleFilled(P(10.8f, 8.0f), P(14.5f, 5.0f), P(14.5f, 11.0f), col);
        break;
    case DexClassIcon::Light:
        dl->AddCircleFilled(P(8, 8), 3.2f * s, col, 14);
        for (int i = 0; i < 8; ++i) {
            float a = i * 3.1415926f * 0.25f;
            dl->AddLine(P(8 + cosf(a) * 4.5f, 8 + sinf(a) * 4.5f),
                        P(8 + cosf(a) * 6.5f, 8 + sinf(a) * 6.5f), col, t * 0.85f);
        }
        break;
    case DexClassIcon::Animator:
        dl->AddCircle(P(8, 8), 5.6f * s, col, 16, t);
        dl->AddTriangleFilled(P(6.5f, 5.2f), P(6.5f, 10.8f), P(11.5f, 8.0f), col);
        break;
    case DexClassIcon::Renderer:
        dl->AddRect(P(2.2f, 2.2f), P(13.8f, 13.8f), col, 1.5f, 0, t);
        dl->AddRectFilled(P(4.8f, 4.8f), P(11.2f, 11.2f), col, 1.0f);
        break;
    case DexClassIcon::Physics:
    case DexClassIcon::Collider:
        dl->AddRect(P(2.5f, 2.5f), P(13.5f, 13.5f), col, 2.0f, 0, t);
        dl->AddLine(P(2.5f, 2.5f), P(13.5f, 13.5f), col, t * 0.8f);
        dl->AddLine(P(13.5f, 2.5f), P(2.5f, 13.5f), col, t * 0.8f);
        break;
    case DexClassIcon::Audio:
        dl->AddTriangleFilled(P(3, 6.5f), P(3, 9.5f), P(8, 12.5f), col);
        dl->AddTriangleFilled(P(3, 6.5f), P(8, 3.5f),  P(8, 12.5f), col);
        dl->PathArcTo(P(8, 8), 3.6f * s, -0.9f, 0.9f, 8); dl->PathStroke(col, 0, t);
        dl->PathArcTo(P(8, 8), 5.8f * s, -0.9f, 0.9f, 8); dl->PathStroke(col, 0, t);
        break;
    case DexClassIcon::UI:
        dl->AddRect(P(1.8f, 2.5f), P(14.2f, 13.5f), col, 1.5f, 0, t);
        dl->AddRectFilled(P(3.5f, 4.2f), P(12.5f, 6.2f), col);
        break;
    case DexClassIcon::Text:
        dl->AddLine(P(3, 3.5f), P(13, 3.5f), col, t * 1.15f);
        dl->AddLine(P(8, 3.5f), P(8, 13.5f), col, t * 1.15f);
        break;
    case DexClassIcon::Script:
        dl->AddRectFilled(P(2.5f, 1.8f), P(13.5f, 14.2f), (col & 0x00FFFFFFu) | 0x44000000u, 1.5f);
        dl->AddRect(P(2.5f, 1.8f), P(13.5f, 14.2f), col, 1.5f, 0, t * 0.85f);
        dl->AddLine(P(5.5f, 6.0f), P(10.5f, 6.0f), col, t);
        dl->AddLine(P(5.5f, 8.8f), P(10.5f, 8.8f), col, t);
        dl->AddLine(P(5.5f, 11.4f), P(8.5f, 11.4f), col, t);
        break;
    case DexClassIcon::Particle:
        dl->AddCircleFilled(P(8, 8), 2.2f * s, col, 10);
        dl->AddCircleFilled(P(4, 4.5f), 1.3f * s, col, 8);
        dl->AddCircleFilled(P(12.5f, 5), 1.2f * s, col, 8);
        dl->AddCircleFilled(P(11.5f, 12), 1.4f * s, col, 8);
        break;
    case DexClassIcon::Network:
        dl->AddCircle(P(8, 8), 5.6f * s, col, 16, t);
        dl->AddLine(P(2.5f, 8), P(13.5f, 8), col, t * 0.85f);
        dl->AddLine(P(8, 2.5f), P(8, 13.5f), col, t * 0.85f);
        break;
    case DexClassIcon::Cut:
        dl->AddCircle(P(4.5f, 11.5f), 2.0f * s, col, 10, t);
        dl->AddCircle(P(11.5f, 11.5f), 2.0f * s, col, 10, t);
        dl->AddLine(P(5.5f, 9.8f), P(11.5f, 2.5f), col, t);
        dl->AddLine(P(10.5f, 9.8f), P(4.5f, 2.5f), col, t);
        break;
    case DexClassIcon::Copy:
    case DexClassIcon::Duplicate:
        dl->AddRect(P(2.5f, 4.5f), P(10.5f, 13.5f), col, 1.0f, 0, t);
        dl->AddRect(P(5.5f, 2.0f), P(13.5f, 11.0f), col, 1.0f, 0, t);
        break;
    case DexClassIcon::Paste:
        dl->AddRect(P(3.0f, 3.0f), P(13.0f, 14.0f), col, 1.5f, 0, t);
        dl->AddRectFilled(P(5.5f, 1.5f), P(10.5f, 4.0f), col, 1.0f);
        break;
    case DexClassIcon::Delete:
        dl->AddLine(P(3.5f, 3.5f), P(12.5f, 12.5f), col, t * 1.15f);
        dl->AddLine(P(12.5f, 3.5f), P(3.5f, 12.5f), col, t * 1.15f);
        break;
    case DexClassIcon::Rename:
        dl->AddLine(P(3.0f, 13.0f), P(13.0f, 13.0f), col, t);
        dl->AddLine(P(4.0f, 10.5f), P(11.5f, 3.0f), col, t * 1.2f);
        break;
    case DexClassIcon::Teleport:
        dl->AddCircle(P(8, 8), 5.2f * s, col, 14, t);
        dl->AddCircleFilled(P(8, 8), 2.0f * s, col, 10);
        break;
    case DexClassIcon::Console:
        dl->AddRect(P(2.0f, 2.5f), P(14.0f, 13.5f), col, 1.5f, 0, t);
        dl->AddLine(P(4.2f, 6.0f), P(7.0f, 8.2f), col, t);
        dl->AddLine(P(7.0f, 8.2f), P(4.2f, 10.4f), col, t);
        dl->AddLine(P(8.2f, 10.4f), P(11.5f, 10.4f), col, t);
        break;
    case DexClassIcon::Save:
        dl->AddRect(P(2.5f, 2.5f), P(13.5f, 13.5f), col, 1.5f, 0, t);
        dl->AddRectFilled(P(4.5f, 2.5f), P(10.5f, 6.5f), col);
        dl->AddRectFilled(P(4.5f, 9.0f), P(11.5f, 13.5f), col);
        break;
    case DexClassIcon::Preview3D: {
        ImVec2 hex[6] = { P(8,2), P(13.5f,5), P(13.5f,11), P(8,14), P(2.5f,11), P(2.5f,5) };
        dl->AddPolyline(hex, 6, col, ImDrawFlags_Closed, t);
        dl->AddCircleFilled(P(8, 8), 2.0f * s, col, 10);
        break;
    }
    case DexClassIcon::SelectPart:
        dl->AddRect(P(2.5f, 2.5f), P(13.5f, 13.5f), col, 1.0f, 0, t);
        dl->AddTriangleFilled(P(6.5f, 5.5f), P(6.5f, 11.5f), P(11.5f, 9.0f), col);
        break;
    default:
        dl->AddCircleFilled(P(8, 8), 4.0f * s, col, 12);
        break;
    }
}

} // namespace DexIcons
