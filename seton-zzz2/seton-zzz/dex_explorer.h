#pragma once
#include <cstdint>

// ============================================================
// Seton Explorer — Full Dex++ v3.0 Unity/IL2CPP Suite
//   * Top floating bar: "seton-zzz v0.1.0"
//   * Dockable / toggleable windows: Explorer, Properties, Console,
//     Method Inspector, Save Instance, 3D Preview, Settings
//   * Dex++ Studio palette (#343434 / #2D2D2D / #0B5AAF) & colored icons
//   * Zero animations; export-free IL2CPP reflection + Transform::SetParent
// ============================================================
namespace DexExplorer {
    enum class LogLevel { Info = 0, Warn = 1, Hook = 2 };

    void Init(uintptr_t gaBase);
    void OnMainThreadTick(uintptr_t gaBase, void* playerTransform);
    void SetPlayerRootGO(void* go);
    void Render();
    void RenderGizmoOverlay();
    void Log(LogLevel lvl, const char* fmt, ...);
    void* ResolveMethodPtr(const char* ns, const char* klassName, const char* methodName, int argCount);
}
