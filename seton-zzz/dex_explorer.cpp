#include "dex_explorer.h"
#include "offsets.h"
#include "menu.h"
#include "theme.h"
#include "imgui.h"
#include "dexui.h"
#include "dex_icons.h"
#include "icon_cache.h"
#include <windows.h>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <mutex>
#include <cstring>
#include <cstdio>
#include <cstdarg>
#include <cmath>
#include <algorithm>
#include <unordered_set>

// ============================================================
// Seton Explorer — Full Dex++ v3.0 Unity/IL2CPP Suite
// Export-free IL2CPP class reflection verified on dump_max_v25:
//   object  +0x00 -> Il2CppClass*
//   klass   +0x10 -> TypeDefinition*  (field_count u16 @ +0x34)
//   klass   +0x50 -> name char*
//   klass   +0x58 -> MethodInfo**
//   klass   +0x70 -> typeHierarchy Il2CppClass**
//   klass   +0x78 -> FieldInfo* (stride 0x20)
//   klass   +0xC2 -> method_count (u16)
//   FieldInfo +0x00 name char* (+0x55D4B2DD13E74BB3)
//   FieldInfo +0x08 Il2CppType* (^0x509DE2D74ED5EF79)
//   FieldInfo +0x1C offset (^0x76BD8C98, mask 0xFFFFFF)
//   MethodInfo +0x00 va, +0x10 mdIdx (u32)
// ============================================================

namespace {

constexpr uint64_t K_FIELD_NAME = 0x55D4B2DD13E74BB3ull;
constexpr uint64_t K_FIELD_TYPE = 0x509DE2D74ED5EF79ull;
constexpr uint32_t K_FIELD_OFF  = 0x76BD8C98u;

struct Vec3 { float x, y, z; };
using tGetPtrFn      = void*(__fastcall*)(void*, void*);
using tGetIntFn      = int(__fastcall*)(void*, void*);
using tGetBoolFn     = bool(__fastcall*)(void*, void*);
using tGetVec3Fn     = Vec3(__fastcall*)(void*, void*);
using tSetVec3Fn     = void(__fastcall*)(void*, const Vec3*, void*);
using tSetBoolFn     = void(__fastcall*)(void*, bool, void*);
using tSetIntFn      = void(__fastcall*)(void*, int, void*);
using tSetStrFn      = void(__fastcall*)(void*, void*, void*);
using tGetPtrIdxFn   = void*(__fastcall*)(void*, int, void*);
using tGetTypeFn     = void*(__fastcall*)(void*, void*);
using tFindAllFn     = void*(__fastcall*)(void*, void*);
using tGetCompsFn    = void*(__fastcall*)(void*, void*, void*);
using tSetParentWFn  = void(__fastcall*)(void*, void*, bool, void*);

static uintptr_t g_gaBase = 0;
static void*     s_playerRootGO = nullptr;

// ---------------- C2712-Safe Raw SEH Helpers ----------------
static bool SafeRead(void* addr, void* out, size_t size) {
    if (!addr) return false;
    __try { memcpy(out, addr, size); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
template <typename T>
static bool SafeGet(void* addr, T& out) { return SafeRead(addr, &out, sizeof(T)); }
static void* SafePtr(void* addr) { void* p = nullptr; SafeGet(addr, p); return p; }
static uint16_t SafeWord(void* addr) { uint16_t v = 0; SafeGet(addr, v); return v; }
static uint8_t  SafeByte(void* addr) { uint8_t v = 0; SafeGet(addr, v); return v; }
static bool SafeWrite(void* addr, const void* val, size_t size) {
    if (!addr) return false;
    __try { memcpy(addr, val, size); return true; }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
static bool IsUnityAlive(void* obj) {
    if (!obj) return false;
    void* cached = nullptr;
    if (!SafeGet((void*)((uintptr_t)obj + 0x10), cached)) return false;
    return cached != nullptr;
}
static int ReadCStrRaw(const char* p, char* out, int maxLen) {
    __try {
        int i = 0;
        for (; i < maxLen && p[i]; ++i) out[i] = p[i];
        return i;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
static std::string ReadCStr(void* charPtr, int maxLen = 128) {
    if (!charPtr || maxLen <= 0) return "";
    if (maxLen > 256) maxLen = 256;
    char buf[256] = {};
    int n = ReadCStrRaw((const char*)charPtr, buf, maxLen);
    if (n <= 0) return "";
    return std::string(buf, (size_t)n);
}
static std::string ReadIl2CppStr(void* strObj) {
    if (!strObj) return "";
    int len = 0;
    if (!SafeGet((void*)((uintptr_t)strObj + 0x10), len)) return "";
    if (len <= 0 || len > 512) return "";
    wchar_t wbuf[513] = {};
    if (!SafeRead((void*)((uintptr_t)strObj + 0x14), wbuf, (size_t)len * sizeof(wchar_t))) return "";
    char cbuf[1025] = {};
    WideCharToMultiByte(CP_UTF8, 0, wbuf, len, cbuf, sizeof(cbuf) - 1, nullptr, nullptr);
    return std::string(cbuf);
}

// ---------------- IL2CPP Class Reflection ----------------
static void* ObjKlass(void* obj) { return SafePtr(obj); }
static std::string KlassName(void* klass) {
    if (!klass) return "";
    return ReadCStr(SafePtr((void*)((uintptr_t)klass + 0x50)));
}
static uint16_t KlassFieldCount(void* klass) {
    void* td = SafePtr((void*)((uintptr_t)klass + 0x10));
    if (!td) return 0;
    return SafeWord((void*)((uintptr_t)td + 0x34));
}
static void* KlassFields(void* klass) {
    return SafePtr((void*)((uintptr_t)klass + 0x78));
}
static void* FindAncestorClass(void* klass, const char* ancestorName) {
    if (!klass || !ancestorName) return nullptr;
    void** hier = (void**)SafePtr((void*)((uintptr_t)klass + 0x70));
    if (!hier) return nullptr;
    for (int i = 0; i < 32; ++i) {
        void* k = nullptr;
        if (!SafeGet(&hier[i], k) || !k) break;
        if (k == klass) break;
        if (KlassName(k) == ancestorName) return k;
    }
    return nullptr;
}

struct DexFieldInfo {
    std::string name;
    uint8_t  typeEnum = 0;
    bool     isStatic = false;
    bool     isConst  = false;
    uint32_t offset   = 0;
    bool     bVal = false;
    int32_t  iVal = 0;
    float    fVal = 0.f;
    double   dVal = 0.0;
    Vec3     vVal = {};
    std::string sVal;
    void*    rawField = nullptr;
};

struct DexMethodRow {
    int      index = 0;
    uint32_t mdIdx = 0;
    uintptr_t va   = 0;
    uintptr_t rva  = 0;
};

static const char* TypeEnumLabel(uint8_t t) {
    switch (t) {
        case 0x01: return "void";
        case 0x02: return "bool";
        case 0x03: return "char";
        case 0x04: return "sbyte";
        case 0x05: return "byte";
        case 0x06: return "short";
        case 0x07: return "ushort";
        case 0x08: return "int";
        case 0x09: return "uint";
        case 0x0A: return "long";
        case 0x0B: return "double";
        case 0x0C: return "float";
        case 0x0D: return "double";
        case 0x0E: return "string";
        case 0x11: return "struct/Vec3";
        case 0x12: return "class";
        case 0x15: return "generic";
        case 0x1D: return "array";
        default:   return "object";
    }
}

static bool ParseField(void* fi, DexFieldInfo& out) {
    uintptr_t enc = 0;
    if (!SafeGet(fi, enc)) return false;
    if (enc) out.name = ReadCStr((void*)(enc - K_FIELD_NAME), 96);
    if (out.name.empty()) out.name = "field";
    uintptr_t tpEnc = 0;
    SafeGet((void*)((uintptr_t)fi + 0x08), tpEnc);
    if (tpEnc) {
        void* tp = (void*)(tpEnc ^ K_FIELD_TYPE);
        uint16_t attrs = 0;
        SafeGet((void*)((uintptr_t)tp + 0x08), attrs);
        out.typeEnum = SafeByte((void*)((uintptr_t)tp + 0x0A));
        out.isStatic = (attrs & 0x0010) != 0;
        out.isConst  = (attrs & 0x0040) != 0;
    }
    uint32_t encOff = 0;
    SafeGet((void*)((uintptr_t)fi + 0x1C), encOff);
    out.offset = (encOff ^ K_FIELD_OFF) & 0x00FFFFFF;
    out.rawField = fi;
    return true;
}

static void ReadFieldValue(void* instance, DexFieldInfo& f) {
    if (!instance || f.isStatic || f.isConst || f.offset == 0) return;
    void* addr = (void*)((uintptr_t)instance + f.offset);
    switch (f.typeEnum) {
        case 2:   SafeGet(addr, f.bVal); break;
        case 4:
        case 6:   { int8_t v = 0;  SafeGet(addr, v); f.iVal = v; } break;
        case 5:
        case 7:   { uint8_t v = 0; SafeGet(addr, v); f.iVal = v; } break;
        case 3:   { int16_t v = 0; SafeGet(addr, v); f.iVal = v; } break;
        case 8:
        case 9:   SafeGet(addr, f.iVal); break;
        case 0x0C: SafeGet(addr, f.fVal); break;
        case 0x0B:
        case 0x0D: SafeGet(addr, f.dVal); break;
        case 0x0E: f.sVal = ReadIl2CppStr(SafePtr(addr)); break;
        case 0x11: SafeGet(addr, f.vVal); break;
        default: break;
    }
}

static bool WriteFieldValue(void* instance, DexFieldInfo& f) {
    if (!instance || f.isStatic || f.isConst || f.offset == 0) return false;
    void* addr = (void*)((uintptr_t)instance + f.offset);
    switch (f.typeEnum) {
        case 2:   return SafeWrite(addr, &f.bVal, 1);
        case 4:
        case 6:   { int8_t v = (int8_t)f.iVal;   return SafeWrite(addr, &v, 1); }
        case 5:
        case 7:   { uint8_t v = (uint8_t)f.iVal; return SafeWrite(addr, &v, 1); }
        case 3:   { int16_t v = (int16_t)f.iVal; return SafeWrite(addr, &v, 2); }
        case 8:
        case 9:   return SafeWrite(addr, &f.iVal, 4);
        case 0x0C: return SafeWrite(addr, &f.fVal, 4);
        case 0x0B:
        case 0x0D: return SafeWrite(addr, &f.dVal, 8);
        case 0x11: return SafeWrite(addr, &f.vVal, 12);
        default:  return false;
    }
}

// ---------------- Data Structures ----------------
struct DexComponentInfo {
    void*       ptr        = nullptr;
    void*       klass      = nullptr;
    std::string className;
    bool        isBehaviour = false;
    bool        enabled     = true;
    std::string icon;
    DexIcons::DexClassIcon dexIcon = DexIcons::DexClassIcon::Script;
    std::vector<DexFieldInfo> fields;
};

struct DexNode {
    void*       go          = nullptr;
    void*       tf          = nullptr;
    void*       parentTf    = nullptr;
    std::string name;
    std::string iconName;
    DexIcons::DexClassIcon dexIcon = DexIcons::DexClassIcon::GameObject;
    bool        activeSelf  = true;
    bool        isPlayerSub = false;
    bool        isCtrlSub   = false;
    Vec3        worldPos    = {};
    int         childCount  = 0;
    std::vector<int> children;
    UINT        lastDrawn   = 0;
};

struct DexLogEntry {
    DexExplorer::LogLevel level;
    ULONGLONG   tsMs = 0;
    std::string msg;
};

enum class GizmoMode { None = 0, Move = 1, Scale = 2 };

struct DexCmd {
    enum Type {
        RefreshTree, SelectGO, SetActive, SetName, SetTag, SetLayer,
        SetPos, SetEuler, SetScale, CloneGO, DestroyGO, DestroyChildren,
        TeleportPlayer, SetCompEnabled, SetFieldVal, ReparentGO,
        PasteIntoGO, InspectClass
    } type;
    void*       targetGo   = nullptr;
    void*       parentGo   = nullptr;
    void*       targetComp = nullptr;
    void*       targetKlass= nullptr;
    bool        bVal       = false;
    int         iVal       = 0;
    Vec3        vVal       = {};
    std::string sVal;
    DexFieldInfo fieldInfo;
};

struct DexState {
    std::mutex           mtx;
    bool                 refreshQueued   = true;
    ULONGLONG            lastAutoRefresh = 0;
    int                  objSourceMode    = 0;
    std::vector<DexNode> nodes;
    std::vector<int>     rootIndices;
    void*                selectedGo      = nullptr;
    void*                selectedTf      = nullptr;
    std::string          selName;
    std::string          selTag;
    std::string          selPath;
    int                  selLayer        = 0;
    bool                 selActive       = true;
    bool                 selAlive        = false;
    Vec3                 selPos          = {};
    Vec3                 selEuler        = {};
    Vec3                 selScale        = { 1.f, 1.f, 1.f };
    std::vector<DexComponentInfo> selComponents;
    std::vector<DexCmd>  cmdQueue;
    GizmoMode            gizmoMode       = GizmoMode::None;
    bool                 gizmoVisible    = false;
    ImVec2               gizmoOrigin     = {};
    ImVec2               gizmoEndX       = {};
    ImVec2               gizmoEndY       = {};
    ImVec2               gizmoEndZ       = {};
    int                  activeAxis      = -1;
    bool                 uiEditingTransform = false;
    std::vector<void*>   selectedGos;
    void*                selectAnchor    = nullptr;

    // Dex++ Clipboard (Cut / Copy / Paste Into)
    void*                clipboardGo     = nullptr;
    bool                 clipboardCut    = false;

    // Method / Class Inspector target
    void*                inspKlass       = nullptr;
    std::string          inspKlassName;
    std::vector<std::string> inspHierarchy;
    std::vector<DexFieldInfo> inspFields;
    std::vector<DexMethodRow> inspMethods;

    // Save Instance preview/status
    std::string          savePreviewText;
    std::string          saveLastFile;

    // Console log buffer
    std::mutex           logMtx;
    std::vector<DexLogEntry> logs;

    // Suite Window toggles (Dex++ top bar)
    bool showExplorer   = true;
    bool showProperties = true;
    bool showConsole    = false;
    bool showInspector  = false;
    bool showSaveInst   = false;
    bool showPreview3D  = false;
    bool showSettings   = false;

    // Explorer Settings
    bool showInactive   = true;
    bool showPointers   = true;
    bool compactRows    = false;
    bool confirmDelete  = false;
    bool consoleAutoScr = true;
    int  consoleFilter  = 0; // 0=All,1=Info,2=Warn,3=Hook

    // Expand/collapse commands
    int  expandCmd      = 0; // 1=Expand All, -1=Collapse All
    void* renameTargetGo = nullptr;
    bool  renameFocusReq = false;
    char  inlineRenameBuf[128] = "";
} g_dex;

static UINT s_drawFrame = 0;
static std::vector<int>* s_visibleOrderScratch = nullptr;
static bool g_capFindAll    = true;
static bool g_capComponents = true;
static void* g_fakeTypeBuf  = nullptr;
static char g_searchBuf[128] = "";
static char g_renameBuf[128] = "";
static char g_tagBuf[64]     = "";
static char g_propSearch[64] = "";
static char g_consSearch[64] = "";
static char g_inspSearch[64] = "";
static void* g_lastEditGo    = nullptr;
static std::string g_statusMsg;
static float g_prevYaw = 0.55f, g_prevPitch = 0.35f, g_prevZoom = 1.0f;

// ---------------- SEH-safe Game Calls ----------------
static std::vector<std::pair<void*, int>>* s_tfToIdxScratch = nullptr;
static std::unordered_set<void*> s_builtGOs;

static unsigned char s_fakeTypeStorage[0x40];
static void BuildFakeComponentType(void* anyComponent) {
    if (g_fakeTypeBuf || !anyComponent || !g_gaBase || !Offsets::RVA_Object_GetType) return;
    void* rt = nullptr;
    __try { rt = ((tGetTypeFn)(g_gaBase + Offsets::RVA_Object_GetType))(anyComponent, nullptr); }
    __except (EXCEPTION_EXECUTE_HANDLER) { rt = nullptr; }
    if (!rt) return;
    void* compKlass = FindAncestorClass(ObjKlass(anyComponent), "Component");
    if (!compKlass) return;
    if (!SafeRead(rt, s_fakeTypeStorage, sizeof(s_fakeTypeStorage))) return;
    *(void**)(s_fakeTypeStorage + 0x10) = compKlass;
    g_fakeTypeBuf = s_fakeTypeStorage;
}

struct FindAllRes { void* arr; bool faulted; };
static FindAllRes TryFindAllGOs(void* typeOwner) {
    FindAllRes r{ nullptr, false };
    __try {
        void* goType = ((tGetTypeFn)(g_gaBase + Offsets::RVA_Object_GetType))(typeOwner, nullptr);
        if (goType) r.arr = ((tFindAllFn)(g_gaBase + Offsets::RVA_Resources_FindAll))(goType, nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) { r.faulted = true; }
    return r;
}
struct GetCompsRes { void* arr; bool faulted; };
static GetCompsRes TryGetComponents(void* go, void* fakeType) {
    GetCompsRes r{ nullptr, false };
    __try { r.arr = ((tGetCompsFn)(g_gaBase + Offsets::RVA_GO_GetComponentsWrap))(go, fakeType, nullptr); }
    __except (EXCEPTION_EXECUTE_HANDLER) { r.faulted = true; }
    return r;
}
static bool TryGetBehaviourEnabled(void* comp, bool* faulted) {
    *faulted = false;
    __try { return ((tGetBoolFn)(g_gaBase + Offsets::RVA_Behaviour_GetEnabled))(comp, nullptr); }
    __except (EXCEPTION_EXECUTE_HANDLER) { *faulted = true; return true; }
}
static void* TryInstantiateGO(void* go) {
    __try { return ((void*(__fastcall*)(void*, void*))(g_gaBase + Offsets::RVA_Object_Instantiate))(go, nullptr); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
static void TryDestroyGO(void* go) {
    __try { ((void(__fastcall*)(void*, void*))(g_gaBase + Offsets::RVA_Object_Destroy))(go, nullptr); }
    __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static void TrySetParent(void* childTf, void* parentTf, bool worldStays) {
    if (!childTf || !g_gaBase) return;
    __try {
        if (Offsets::RVA_Transform_SetParentW)
            ((tSetParentWFn)(g_gaBase + Offsets::RVA_Transform_SetParentW))(childTf, parentTf, worldStays, nullptr);
        else if (Offsets::RVA_Transform_SetParent)
            ((void(__fastcall*)(void*, void*, void*))(g_gaBase + Offsets::RVA_Transform_SetParent))(childTf, parentTf, nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
static void* TryMakeIl2CppStr(const char* s, int len) {
    void* out = nullptr;
    __try {
        out = ((void*(__fastcall*)(int, void*))(g_gaBase + Offsets::RVA_String_FastAlloc))(len, nullptr);
        if (out) {
            wchar_t* dst = (wchar_t*)((uintptr_t)out + 0x14);
            for (int i = 0; i < len; ++i) dst[i] = (wchar_t)(unsigned char)s[i];
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) { out = nullptr; }
    return out;
}

static DexIcons::DexClassIcon PickNodeIcon(const std::string& name, bool isPlayer) {
    if (isPlayer) return DexIcons::DexClassIcon::GameObject;
    auto has = [&name](const char* k) { return name.find(k) != std::string::npos; };
    if (has("Camera") || has("Cam"))           return DexIcons::DexClassIcon::Camera;
    if (has("Light") || has("Sun"))            return DexIcons::DexClassIcon::Light;
    if (has("Canvas") || has("UI") || has("Panel") || has("Btn")) return DexIcons::DexClassIcon::UI;
    if (has("Audio") || has("Cri") || has("Bgm") || has("Sfx"))   return DexIcons::DexClassIcon::Audio;
    if (has("VFX") || has("Effect") || has("Particle"))           return DexIcons::DexClassIcon::Particle;
    if (has("Controller") || has("Manager") || has("System"))     return DexIcons::DexClassIcon::Script;
    if (has("Text") || has("TMP"))             return DexIcons::DexClassIcon::Text;
    if (has("Collider") || has("Trigger"))     return DexIcons::DexClassIcon::Collider;
    if (has("Mesh") || has("Model") || has("Body")) return DexIcons::DexClassIcon::Renderer;
    return DexIcons::DexClassIcon::GameObject;
}

static void BuildNode(void* go) {
    if (!go || !g_gaBase || !Offsets::RVA_GO_GetTransform) return;
    if (s_builtGOs.count(go)) return;
    void* tf = ((tGetPtrFn)(g_gaBase + Offsets::RVA_GO_GetTransform))(go, nullptr);
    if (!tf) return;
    s_builtGOs.insert(go);

    DexNode n;
    n.go = go;
    n.tf = tf;
    if (Offsets::RVA_Transform_GetParent)
        n.parentTf = ((tGetPtrFn)(g_gaBase + Offsets::RVA_Transform_GetParent))(tf, nullptr);
    if (Offsets::RVA_Object_GetName)
        n.name = ReadIl2CppStr(((tGetPtrFn)(g_gaBase + Offsets::RVA_Object_GetName))(go, nullptr));
    if (n.name.empty()) n.name = "(Unnamed)";
    n.activeSelf = Offsets::RVA_GO_GetActiveSelf
        ? ((tGetBoolFn)(g_gaBase + Offsets::RVA_GO_GetActiveSelf))(go, nullptr) : true;
    n.childCount = Offsets::RVA_Transform_GetChildCount
        ? ((tGetIntFn)(g_gaBase + Offsets::RVA_Transform_GetChildCount))(tf, nullptr) : 0;
    if (Offsets::RVA_Transform_GetPosition)
        n.worldPos = ((tGetVec3Fn)(g_gaBase + Offsets::RVA_Transform_GetPosition))(tf, nullptr);
    n.isPlayerSub = (go == s_playerRootGO);
    n.isCtrlSub   = (n.name.find("Manager") != std::string::npos ||
                     n.name.find("System")  != std::string::npos ||
                     n.name.find("Canvas")  != std::string::npos ||
                     n.name.find("UI")      != std::string::npos);
    n.iconName = n.isPlayerSub ? "player" : "entities";
    n.dexIcon  = PickNodeIcon(n.name, n.isPlayerSub);

    int idx = (int)g_dex.nodes.size();
    if (s_tfToIdxScratch) s_tfToIdxScratch->push_back({ tf, idx });
    g_dex.nodes.push_back(std::move(n));
}

static void WalkChildren(int nodeIdx, int depth) {
    if (nodeIdx < 0 || nodeIdx >= (int)g_dex.nodes.size() || depth > 20) return;
    DexNode& parent = g_dex.nodes[nodeIdx];
    if (!parent.tf || !Offsets::RVA_Transform_GetChild || !Offsets::RVA_Transform_GetChildCount) return;
    int cnt = ((tGetIntFn)(g_gaBase + Offsets::RVA_Transform_GetChildCount))(parent.tf, nullptr);
    if (cnt <= 0 || cnt > 256) return;
    for (int c = 0; c < cnt; ++c) {
        void* ctf = ((tGetPtrIdxFn)(g_gaBase + Offsets::RVA_Transform_GetChild))(parent.tf, c, nullptr);
        if (!ctf) continue;
        void* cgo = Offsets::RVA_Component_GetGameObject
            ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_Component_GetGameObject))(ctf, nullptr) : nullptr;
        if (!cgo || !IsUnityAlive(cgo) || s_builtGOs.count(cgo)) continue;
        BuildNode(cgo);
        int idx = (int)g_dex.nodes.size() - 1;
        if (idx < 0 || idx == nodeIdx || g_dex.nodes[idx].go != cgo) continue;
        g_dex.nodes[nodeIdx].children.push_back(idx);
        WalkChildren(idx, depth + 1);
    }
}

static void RebuildSceneTree(void* playerTransform) {
    g_dex.nodes.clear();
    g_dex.rootIndices.clear();
    s_builtGOs.clear();
    if (!g_gaBase) return;

    std::vector<std::pair<void*, int>> tfToIdx;
    s_tfToIdxScratch = &tfToIdx;

    void* startGO = s_playerRootGO;
    if (!startGO && playerTransform && Offsets::RVA_Component_GetGameObject)
        startGO = ((tGetPtrFn)(g_gaBase + Offsets::RVA_Component_GetGameObject))(playerTransform, nullptr);
    if (startGO && IsUnityAlive(startGO)) {
        void* go = startGO;
        void* topGO = go;
        for (int guard = 0; go && guard < 64; ++guard) {
            void* tf = Offsets::RVA_GO_GetTransform
                ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_GO_GetTransform))(go, nullptr) : nullptr;
            void* pTf = (tf && Offsets::RVA_Transform_GetParent)
                ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_Transform_GetParent))(tf, nullptr) : nullptr;
            if (!pTf) break;
            void* pGO = Offsets::RVA_Component_GetGameObject
                ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_Component_GetGameObject))(pTf, nullptr) : nullptr;
            if (!pGO || !IsUnityAlive(pGO)) break;
            topGO = pGO; go = pGO;
        }
        BuildNode(topGO);
        WalkChildren(0, 0);
    }

    std::vector<void*> foundGOs;
    if (g_capFindAll && Offsets::RVA_Object_GetType && Offsets::RVA_Resources_FindAll) {
        void* typeOwner = s_playerRootGO ? s_playerRootGO : (startGO ? startGO : nullptr);
        if (typeOwner) {
            FindAllRes fr = TryFindAllGOs(typeOwner);
            if (fr.faulted) {
                g_capFindAll = false;
            } else if (fr.arr) {
                int len = 0;
                if (SafeGet((void*)((uintptr_t)fr.arr + 0x18), len) && len > 0 && len < 16000) {
                    foundGOs.reserve(len);
                    for (int i = 0; i < len; ++i) {
                        void* o = SafePtr((void*)((uintptr_t)fr.arr + 0x20 + (size_t)i * sizeof(void*)));
                        if (o && IsUnityAlive(o)) foundGOs.push_back(o);
                    }
                }
            }
        }
    }

    if (!foundGOs.empty()) {
        std::vector<void*> known;
        known.reserve(g_dex.nodes.size());
        for (auto& n : g_dex.nodes) known.push_back(n.go);
        std::sort(known.begin(), known.end());
        int added = 0;
        for (void* go : foundGOs) {
            if (std::binary_search(known.begin(), known.end(), go)) continue;
            BuildNode(go);
            if (++added > 3000) break;
        }
        g_dex.objSourceMode = 2;
    }

    s_tfToIdxScratch = nullptr;

    std::sort(tfToIdx.begin(), tfToIdx.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (int i = 0; i < (int)g_dex.nodes.size(); ++i) {
        void* pTf = g_dex.nodes[i].parentTf;
        if (!pTf) { g_dex.rootIndices.push_back(i); continue; }
        auto it = std::lower_bound(tfToIdx.begin(), tfToIdx.end(), pTf,
            [](const auto& pair, void* key) { return pair.first < key; });
        if (it != tfToIdx.end() && it->first == pTf && it->second != i)
            g_dex.nodes[it->second].children.push_back(i);
        else
            g_dex.rootIndices.push_back(i);
    }
    for (auto& n : g_dex.nodes) std::sort(n.children.begin(), n.children.end());
}

static std::string ComputeObjectPath(void* tf) {
    if (!tf || !g_gaBase) return "";
    std::vector<std::string> parts;
    void* cur = tf;
    for (int i = 0; cur && i < 32; ++i) {
        void* go = Offsets::RVA_Component_GetGameObject
            ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_Component_GetGameObject))(cur, nullptr) : nullptr;
        std::string nm = (go && Offsets::RVA_Object_GetName)
            ? ReadIl2CppStr(((tGetPtrFn)(g_gaBase + Offsets::RVA_Object_GetName))(go, nullptr)) : "";
        if (nm.empty()) nm = "(Unnamed)";
        parts.push_back(nm);
        cur = Offsets::RVA_Transform_GetParent
            ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_Transform_GetParent))(cur, nullptr) : nullptr;
    }
    std::string out;
    for (int i = (int)parts.size() - 1; i >= 0; --i) {
        out += "/" + parts[i];
    }
    return out;
}

static void InspectClassLayout(void* klass) {
    g_dex.inspKlass = klass;
    g_dex.inspKlassName = KlassName(klass);
    g_dex.inspHierarchy.clear();
    g_dex.inspFields.clear();
    g_dex.inspMethods.clear();
    if (!klass) return;

    void** hier = (void**)SafePtr((void*)((uintptr_t)klass + 0x70));
    if (hier) {
        for (int i = 0; i < 24; ++i) {
            void* k = nullptr;
            if (!SafeGet(&hier[i], k) || !k) break;
            std::string kn = KlassName(k);
            if (!kn.empty()) g_dex.inspHierarchy.push_back(kn);
            if (k == klass) break;
        }
    }

    uint16_t fcnt = KlassFieldCount(klass);
    void* farr = KlassFields(klass);
    if (fcnt > 128) fcnt = 128;
    for (uint16_t fi = 0; fi < fcnt && farr; ++fi) {
        DexFieldInfo df;
        if (!ParseField((void*)((uintptr_t)farr + (size_t)fi * 0x20), df)) break;
        g_dex.inspFields.push_back(std::move(df));
    }

    // Read runtime MethodInfo** table (klass + 0x58, count u16 @ klass + 0xC2)
    uint16_t mc = SafeWord((void*)((uintptr_t)klass + 0xC2));
    void* mp = SafePtr((void*)((uintptr_t)klass + 0x58));
    if (mc > 256) mc = 256;
    if (mp && mc > 0) {
        for (uint16_t mi = 0; mi < mc; ++mi) {
            void* minfo = SafePtr((void*)((uintptr_t)mp + (size_t)mi * sizeof(void*)));
            if (!minfo) continue;
            uintptr_t va = (uintptr_t)SafePtr(minfo);
            uint32_t mdIdx = 0;
            SafeGet((void*)((uintptr_t)minfo + 0x10), mdIdx);
            if (va == 0 && mdIdx == 0) continue;
            DexMethodRow row;
            row.index = mi;
            row.mdIdx = mdIdx;
            row.va = va;
            row.rva = (g_gaBase && va > g_gaBase) ? (va - g_gaBase) : 0;
            g_dex.inspMethods.push_back(row);
        }
    }
}

static void InspectSelectedObject(void* go) {
    g_dex.selComponents.clear();
    g_dex.selAlive = false;
    g_dex.selPath.clear();
    if (!go || !g_gaBase || !IsUnityAlive(go)) return;
    void* tf = Offsets::RVA_GO_GetTransform
        ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_GO_GetTransform))(go, nullptr) : nullptr;
    if (!tf) return;
    g_dex.selectedTf = tf;
    g_dex.selAlive   = true;
    if (Offsets::RVA_Object_GetName)
        g_dex.selName = ReadIl2CppStr(((tGetPtrFn)(g_gaBase + Offsets::RVA_Object_GetName))(go, nullptr));
    if (Offsets::RVA_GO_GetTag)
        g_dex.selTag  = ReadIl2CppStr(((tGetPtrFn)(g_gaBase + Offsets::RVA_GO_GetTag))(go, nullptr));
    if (Offsets::RVA_GO_GetLayer)
        g_dex.selLayer  = ((tGetIntFn)(g_gaBase + Offsets::RVA_GO_GetLayer))(go, nullptr);
    if (Offsets::RVA_GO_GetActiveSelf)
        g_dex.selActive = ((tGetBoolFn)(g_gaBase + Offsets::RVA_GO_GetActiveSelf))(go, nullptr);
    if (Offsets::RVA_Transform_GetPosition)
        g_dex.selPos   = ((tGetVec3Fn)(g_gaBase + Offsets::RVA_Transform_GetPosition))(tf, nullptr);
    if (Offsets::RVA_Transform_GetEuler)
        g_dex.selEuler = ((tGetVec3Fn)(g_gaBase + Offsets::RVA_Transform_GetEuler))(tf, nullptr);
    if (Offsets::RVA_Transform_GetLocalScale)
        g_dex.selScale = ((tGetVec3Fn)(g_gaBase + Offsets::RVA_Transform_GetLocalScale))(tf, nullptr);
    g_dex.selPath = ComputeObjectPath(tf);

    if (!g_capComponents) return;
    if (!g_fakeTypeBuf) BuildFakeComponentType(tf);
    if (!g_fakeTypeBuf) { g_capComponents = false; return; }

    GetCompsRes gc = TryGetComponents(go, g_fakeTypeBuf);
    if (gc.faulted) { g_capComponents = false; return; }
    void* arr = gc.arr;
    if (!arr) return;
    int len = 0;
    if (!SafeGet((void*)((uintptr_t)arr + 0x18), len) || len <= 0 || len > 128) return;

    for (int i = 0; i < len; ++i) {
        void* comp = SafePtr((void*)((uintptr_t)arr + 0x20 + (size_t)i * sizeof(void*)));
        if (!comp || !IsUnityAlive(comp)) continue;
        DexComponentInfo ci;
        ci.ptr   = comp;
        ci.klass = ObjKlass(comp);
        ci.className = KlassName(ci.klass);
        if (ci.className.empty()) ci.className = "Component";
        ci.icon = IconCache::IconForComponent(ci.className);
        ci.dexIcon = DexIcons::ClassifyClassName(ci.className);
        ci.isBehaviour = ci.className.find("Behaviour")  != std::string::npos ||
                         ci.className.find("Animator")   != std::string::npos ||
                         ci.className.find("Controller") != std::string::npos ||
                         ci.className.find("Source")     != std::string::npos ||
                         ci.className.find("Light")      != std::string::npos ||
                         ci.className.find("Renderer")   != std::string::npos ||
                         ci.className.find("Collider")   != std::string::npos ||
                         ci.className.find("Camera")     != std::string::npos ||
                         ci.className.find("Motor")      != std::string::npos ||
                         FindAncestorClass(ci.klass, "Behaviour") != nullptr;
        if (ci.isBehaviour && Offsets::RVA_Behaviour_GetEnabled) {
            bool faulted = false;
            ci.enabled = TryGetBehaviourEnabled(comp, &faulted);
            if (faulted) ci.enabled = true;
        }
        uint16_t fcnt = KlassFieldCount(ci.klass);
        void* farr = KlassFields(ci.klass);
        if (fcnt > 48) fcnt = 48;
        for (uint16_t fi = 0; fi < fcnt && farr; ++fi) {
            void* f = (void*)((uintptr_t)farr + (size_t)fi * 0x20);
            DexFieldInfo df;
            if (!ParseField(f, df)) break;
            if (df.isStatic || df.isConst || df.name == "value__") continue;
            if (df.offset == 0 || df.offset >= 0x4000) continue;
            ReadFieldValue(comp, df);
            ci.fields.push_back(std::move(df));
        }
        g_dex.selComponents.push_back(std::move(ci));
    }
    if (!g_dex.inspKlass && !g_dex.selComponents.empty())
        InspectClassLayout(g_dex.selComponents[0].klass);
}

static int FindNodeByGO(void* go) {
    if (!go) return -1;
    for (int i = 0; i < (int)g_dex.nodes.size(); ++i)
        if (g_dex.nodes[i].go == go) return i;
    return -1;
}

static std::string BuildSaveInstanceJson() {
    if (!g_dex.selectedGo || !g_dex.selAlive) return "{}";
    std::ostringstream o;
    o << "{\n";
    o << "  \"name\": \"" << g_dex.selName << "\",\n";
    o << "  \"path\": \"" << g_dex.selPath << "\",\n";
    o << "  \"active\": " << (g_dex.selActive ? "true" : "false") << ",\n";
    o << "  \"tag\": \"" << g_dex.selTag << "\",\n";
    o << "  \"layer\": " << g_dex.selLayer << ",\n";
    o << "  \"position\": [" << g_dex.selPos.x << ", " << g_dex.selPos.y << ", " << g_dex.selPos.z << "],\n";
    o << "  \"rotation\": [" << g_dex.selEuler.x << ", " << g_dex.selEuler.y << ", " << g_dex.selEuler.z << "],\n";
    o << "  \"scale\": [" << g_dex.selScale.x << ", " << g_dex.selScale.y << ", " << g_dex.selScale.z << "],\n";
    o << "  \"components\": [\n";
    for (size_t i = 0; i < g_dex.selComponents.size(); ++i) {
        const auto& c = g_dex.selComponents[i];
        o << "    { \"class\": \"" << c.className << "\", \"enabled\": " << (c.enabled ? "true" : "false")
          << ", \"fields\": " << c.fields.size() << " }";
        if (i + 1 < g_dex.selComponents.size()) o << ",";
        o << "\n";
    }
    o << "  ]\n}\n";
    return o.str();
}

} // namespace

// ============================================================
// Public API
// ============================================================
void DexExplorer::Init(uintptr_t gaBase) {
    g_gaBase = gaBase;
    Log(LogLevel::Info, "Seton Explorer v0.1.0 initialized (GA base 0x%llX)", (unsigned long long)gaBase);
}

void DexExplorer::Log(LogLevel lvl, const char* fmt, ...) {
    char buf[512] = {};
    va_list va;
    va_start(va, fmt);
    vsnprintf(buf, sizeof(buf), fmt, va);
    va_end(va);

    std::lock_guard<std::mutex> lk(g_dex.logMtx);
    if (g_dex.logs.size() >= 300) g_dex.logs.erase(g_dex.logs.begin());
    g_dex.logs.push_back({ lvl, GetTickCount64(), std::string(buf) });
}

void* DexExplorer::ResolveMethodPtr(const char*, const char*, const char*, int) {
    return nullptr;
}

void DexExplorer::SetPlayerRootGO(void* go) { s_playerRootGO = go; }

void DexExplorer::OnMainThreadTick(uintptr_t gaBase, void* playerTransform) {
    if (!gaBase) return;
    g_gaBase = gaBase;
    std::lock_guard<std::mutex> lock(g_dex.mtx);

    if (g_cfg.dex_auto_refresh > 0.0f) {
        ULONGLONG now = GetTickCount64();
        if (now - g_dex.lastAutoRefresh >= (ULONGLONG)(g_cfg.dex_auto_refresh * 1000.0f)) {
            g_dex.lastAutoRefresh = now;
            g_dex.refreshQueued = true;
        }
    }

    if (g_dex.refreshQueued) {
        g_dex.refreshQueued = false;
        RebuildSceneTree(playerTransform);
        if (g_dex.selectedGo && IsUnityAlive(g_dex.selectedGo))
            InspectSelectedObject(g_dex.selectedGo);
    }

    for (const auto& c : g_dex.cmdQueue) {
        switch (c.type) {
            case DexCmd::RefreshTree:
                RebuildSceneTree(playerTransform);
                if (g_dex.selectedGo && IsUnityAlive(g_dex.selectedGo))
                    InspectSelectedObject(g_dex.selectedGo);
                break;
            case DexCmd::SelectGO:
                g_dex.selectedGo = c.targetGo;
                InspectSelectedObject(c.targetGo);
                break;
            case DexCmd::SetActive:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_GO_SetActive)
                    ((tSetBoolFn)(gaBase + Offsets::RVA_GO_SetActive))(c.targetGo, c.bVal, nullptr);
                break;
            case DexCmd::SetName:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_Object_SetName && Offsets::RVA_String_FastAlloc) {
                    void* s = TryMakeIl2CppStr(c.sVal.c_str(), (int)c.sVal.size());
                    if (s) ((tSetStrFn)(gaBase + Offsets::RVA_Object_SetName))(c.targetGo, s, nullptr);
                }
                break;
            case DexCmd::SetTag:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_GO_SetTag && Offsets::RVA_String_FastAlloc) {
                    void* s = TryMakeIl2CppStr(c.sVal.c_str(), (int)c.sVal.size());
                    if (s) ((tSetStrFn)(gaBase + Offsets::RVA_GO_SetTag))(c.targetGo, s, nullptr);
                }
                break;
            case DexCmd::SetLayer:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_GO_SetLayer)
                    ((tSetIntFn)(gaBase + Offsets::RVA_GO_SetLayer))(c.targetGo, c.iVal, nullptr);
                break;
            case DexCmd::SetPos:
            case DexCmd::SetEuler:
            case DexCmd::SetScale: {
                if (!IsUnityAlive(c.targetGo) || !Offsets::RVA_GO_GetTransform) break;
                void* tf = ((tGetPtrFn)(gaBase + Offsets::RVA_GO_GetTransform))(c.targetGo, nullptr);
                if (!IsUnityAlive(tf)) break;
                uintptr_t rva = (c.type == DexCmd::SetPos)   ? Offsets::RVA_Transform_SetPosition
                              : (c.type == DexCmd::SetEuler) ? Offsets::RVA_Transform_SetEuler
                                                             : Offsets::RVA_Transform_SetLocalScale;
                if (rva) ((tSetVec3Fn)(gaBase + rva))(tf, &c.vVal, nullptr);
                if (g_dex.selectedTf == tf) {
                    if (rva == Offsets::RVA_Transform_SetPosition && Offsets::RVA_Transform_GetPosition)
                        g_dex.selPos = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetPosition))(tf, nullptr);
                    if (c.type == DexCmd::SetEuler && Offsets::RVA_Transform_GetEuler)
                        g_dex.selEuler = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetEuler))(tf, nullptr);
                    if (c.type == DexCmd::SetScale && Offsets::RVA_Transform_GetLocalScale)
                        g_dex.selScale = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetLocalScale))(tf, nullptr);
                }
                break;
            }
            case DexCmd::CloneGO:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_Object_Instantiate) {
                    void* cloned = TryInstantiateGO(c.targetGo);
                    if (cloned) { g_dex.selectedGo = cloned; InspectSelectedObject(cloned); RebuildSceneTree(playerTransform); }
                }
                break;
            case DexCmd::DestroyGO:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_Object_Destroy) {
                    TryDestroyGO(c.targetGo);
                    if (g_dex.selectedGo == c.targetGo) { g_dex.selectedGo = nullptr; g_dex.selAlive = false; }
                    RebuildSceneTree(playerTransform);
                }
                break;
            case DexCmd::DestroyChildren:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_GO_GetTransform &&
                    Offsets::RVA_Transform_GetChildCount && Offsets::RVA_Transform_GetChild) {
                    void* tf = ((tGetPtrFn)(gaBase + Offsets::RVA_GO_GetTransform))(c.targetGo, nullptr);
                    if (tf) {
                        int cnt = ((tGetIntFn)(gaBase + Offsets::RVA_Transform_GetChildCount))(tf, nullptr);
                        for (int ci = cnt - 1; ci >= 0 && ci < 256; --ci) {
                            void* ctf = ((tGetPtrIdxFn)(gaBase + Offsets::RVA_Transform_GetChild))(tf, ci, nullptr);
                            void* cgo = (ctf && Offsets::RVA_Component_GetGameObject)
                                ? ((tGetPtrFn)(gaBase + Offsets::RVA_Component_GetGameObject))(ctf, nullptr) : nullptr;
                            if (cgo && IsUnityAlive(cgo)) TryDestroyGO(cgo);
                        }
                        RebuildSceneTree(playerTransform);
                    }
                }
                break;
            case DexCmd::ReparentGO:
                if (IsUnityAlive(c.targetGo) && Offsets::RVA_GO_GetTransform) {
                    void* childTf = ((tGetPtrFn)(gaBase + Offsets::RVA_GO_GetTransform))(c.targetGo, nullptr);
                    void* parentTf = nullptr;
                    if (c.parentGo && IsUnityAlive(c.parentGo))
                        parentTf = ((tGetPtrFn)(gaBase + Offsets::RVA_GO_GetTransform))(c.parentGo, nullptr);
                    if (childTf && childTf != parentTf) {
                        TrySetParent(childTf, parentTf, true);
                        RebuildSceneTree(playerTransform);
                        if (g_dex.selectedGo && IsUnityAlive(g_dex.selectedGo))
                            InspectSelectedObject(g_dex.selectedGo);
                    }
                }
                break;
            case DexCmd::PasteIntoGO:
                if (IsUnityAlive(c.targetGo) && IsUnityAlive(c.parentGo) && Offsets::RVA_GO_GetTransform) {
                    void* parentTf = ((tGetPtrFn)(gaBase + Offsets::RVA_GO_GetTransform))(c.parentGo, nullptr);
                    void* subjectGo = c.bVal /*isCut*/ ? c.targetGo : TryInstantiateGO(c.targetGo);
                    if (subjectGo && parentTf) {
                        void* stf = ((tGetPtrFn)(gaBase + Offsets::RVA_GO_GetTransform))(subjectGo, nullptr);
                        if (stf && stf != parentTf) TrySetParent(stf, parentTf, true);
                        g_dex.selectedGo = subjectGo;
                        InspectSelectedObject(subjectGo);
                        RebuildSceneTree(playerTransform);
                    }
                }
                break;
            case DexCmd::TeleportPlayer:
                if (IsUnityAlive(c.targetGo) && IsUnityAlive(playerTransform) && Offsets::RVA_GO_GetTransform) {
                    void* tf = ((tGetPtrFn)(gaBase + Offsets::RVA_GO_GetTransform))(c.targetGo, nullptr);
                    if (IsUnityAlive(tf) && Offsets::RVA_Transform_GetPosition && Offsets::RVA_Transform_SetPosition) {
                        Vec3 p = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetPosition))(tf, nullptr);
                        ((tSetVec3Fn)(gaBase + Offsets::RVA_Transform_SetPosition))(playerTransform, &p, nullptr);
                    }
                }
                break;
            case DexCmd::SetCompEnabled:
                if (IsUnityAlive(c.targetComp) && Offsets::RVA_Behaviour_SetEnabled)
                    ((void(__fastcall*)(void*, bool, void*))(gaBase + Offsets::RVA_Behaviour_SetEnabled))(c.targetComp, c.bVal, nullptr);
                break;
            case DexCmd::SetFieldVal:
                if (IsUnityAlive(c.targetComp))
                    WriteFieldValue(c.targetComp, const_cast<DexFieldInfo&>(c.fieldInfo));
                break;
            case DexCmd::InspectClass:
                InspectClassLayout(c.targetKlass);
                break;
        }
    }
    g_dex.cmdQueue.clear();

    g_dex.gizmoVisible = false;
    if (g_dex.selectedGo && g_dex.selAlive) {
        if (!IsUnityAlive(g_dex.selectedGo)) {
            g_dex.selAlive = false;
        } else {
            void* tf = g_dex.selectedTf;
            if (tf && !g_dex.uiEditingTransform) {
                if (Offsets::RVA_Transform_GetPosition)
                    g_dex.selPos = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetPosition))(tf, nullptr);
                if (Offsets::RVA_Transform_GetEuler)
                    g_dex.selEuler = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetEuler))(tf, nullptr);
                if (Offsets::RVA_Transform_GetLocalScale)
                    g_dex.selScale = ((tGetVec3Fn)(gaBase + Offsets::RVA_Transform_GetLocalScale))(tf, nullptr);
            }
            if (g_dex.gizmoMode != GizmoMode::None && tf && Offsets::RVA_Camera_GetMain && Offsets::RVA_Camera_WorldToScreen) {
                void* cam = ((void*(__fastcall*)(void*))(gaBase + Offsets::RVA_Camera_GetMain))(nullptr);
                if (IsUnityAlive(cam)) {
                    Vec3 pos = g_dex.selPos;
                    auto fnW2S = (Vec3(__fastcall*)(void*, const Vec3*, void*))(gaBase + Offsets::RVA_Camera_WorldToScreen);
                    Vec3 s0 = fnW2S(cam, &pos, nullptr);
                    if (s0.z > 0.1f) {
                        float sh = ImGui::GetIO().DisplaySize.y;
                        Vec3 px = { pos.x + 1.2f, pos.y, pos.z };
                        Vec3 py = { pos.x, pos.y + 1.2f, pos.z };
                        Vec3 pz = { pos.x, pos.y, pos.z + 1.2f };
                        Vec3 sx = fnW2S(cam, &px, nullptr);
                        Vec3 sy = fnW2S(cam, &py, nullptr);
                        Vec3 sz = fnW2S(cam, &pz, nullptr);
                        g_dex.gizmoOrigin  = ImVec2(s0.x, sh - s0.y);
                        g_dex.gizmoEndX    = ImVec2(sx.x, sh - sx.y);
                        g_dex.gizmoEndY    = ImVec2(sy.x, sh - sy.y);
                        g_dex.gizmoEndZ    = ImVec2(sz.x, sh - sz.y);
                        g_dex.gizmoVisible = true;
                    }
                }
            }
        }
    }
}

// ============================================================
// Dex++ UI Helpers & Panes
// ============================================================
namespace {

static bool DexChipButton(const char* label, DexIcons::DexClassIcon icon, bool active = false, ImVec2 size = ImVec2(0, 22)) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 txt = ImGui::CalcTextSize(label);
    float h = size.y > 0 ? size.y : 22.0f;
    float isz = h - 7.0f;
    float w = size.x > 0 ? size.x : (isz + txt.x + 16.0f);

    ImVec2 pMin = ImGui::GetCursorScreenPos();
    ImVec2 pMax(pMin.x + w, pMin.y + h);
    bool pressed = ImGui::InvisibleButton(label, ImVec2(w, h));
    bool hovered = ImGui::IsItemHovered();

    ImU32 bg = active ? IM_COL32(11, 90, 175, 255)
                      : (hovered ? IM_COL32(72, 72, 72, 255) : IM_COL32(55, 55, 55, 255));
    dl->AddRectFilled(pMin, pMax, bg, 2.0f);
    dl->AddRect(pMin, pMax, active ? IM_COL32(56, 189, 248, 220) : IM_COL32(33, 33, 33, 255), 2.0f);

    DexIcons::DrawDexClass(dl, icon, ImVec2(pMin.x + 5.0f, pMin.y + (h - isz) * 0.5f), isz);
    dl->AddText(ImVec2(pMin.x + 5.0f + isz + 5.0f, pMin.y + (h - txt.y) * 0.5f),
                active ? IM_COL32(255, 255, 255, 255) : IM_COL32(230, 230, 230, 255), label);
    return pressed;
}

static void HandleTreeClick(void* go) {
    ImGuiIO& io = ImGui::GetIO();
    if (io.KeyCtrl) {
        auto& sel = g_dex.selectedGos;
        auto it = std::find(sel.begin(), sel.end(), go);
        if (it != sel.end()) sel.erase(it);
        else                 sel.push_back(go);
        g_dex.selectAnchor = go;
    } else if (io.KeyShift && g_dex.selectAnchor && s_visibleOrderScratch) {
        int a = -1, b = -1;
        for (int i = 0; i < (int)s_visibleOrderScratch->size(); ++i) {
            void* g = g_dex.nodes[(*s_visibleOrderScratch)[i]].go;
            if (g == g_dex.selectAnchor) a = i;
            if (g == go)                 b = i;
        }
        if (a >= 0 && b >= 0) {
            if (a > b) std::swap(a, b);
            g_dex.selectedGos.clear();
            for (int i = a; i <= b; ++i)
                g_dex.selectedGos.push_back(g_dex.nodes[(*s_visibleOrderScratch)[i]].go);
        }
    } else {
        g_dex.selectedGos.assign(1, go);
        g_dex.selectAnchor = go;
    }
}

static bool NodeMatchesSubtree(int idx, const std::string& fl, int depth = 0) {
    if (fl.empty()) return true;
    if (idx < 0 || idx >= (int)g_dex.nodes.size() || depth > 20) return false;
    const auto& n = g_dex.nodes[idx];
    std::string nl;
    for (char c : n.name) nl += (char)tolower((unsigned char)c);
    if (nl.find(fl) != std::string::npos) return true;
    for (int ch : n.children)
        if (NodeMatchesSubtree(ch, fl, depth + 1)) return true;
    return false;
}

static void DrawTreeNode(int idx, const std::string& filterLower) {
    if (idx < 0 || idx >= (int)g_dex.nodes.size()) return;
    auto& n = g_dex.nodes[idx];
    if (!g_dex.showInactive && !n.activeSelf) return;
    if (n.lastDrawn == s_drawFrame) return;
    n.lastDrawn = s_drawFrame;

    if (!filterLower.empty() && !NodeMatchesSubtree(idx, filterLower))
        return;

    if (s_visibleOrderScratch) s_visibleOrderScratch->push_back(idx);

    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
    if (n.children.empty()) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    bool inMultiSel = std::find(g_dex.selectedGos.begin(), g_dex.selectedGos.end(), n.go) != g_dex.selectedGos.end();
    if (g_dex.selectedGo == n.go || inMultiSel) flags |= ImGuiTreeNodeFlags_Selected;

    if (g_dex.expandCmd != 0)
        ImGui::SetNextItemOpen(g_dex.expandCmd > 0, ImGuiCond_Always);

    ImGui::PushID(idx);

    // Active checkbox
    bool active = n.activeSelf;
    ImGui::PushStyleColor(ImGuiCol_CheckMark, ImVec4(0.22f, 0.74f, 0.97f, 1.0f));
    if (ImGui::Checkbox("##act", &active)) {
        DexCmd c; c.type = DexCmd::SetActive; c.targetGo = n.go; c.bVal = active;
        g_dex.cmdQueue.push_back(c);
    }
    ImGui::PopStyleColor();
    ImGui::SameLine(0, 4);

    // Colored Dex++ Class Icon
    float iconS = ImGui::GetTextLineHeight();
    IconCache::DrawColoredIcon(ImGui::GetWindowDrawList(), n.iconName.c_str(), n.dexIcon,
                               ImGui::GetCursorScreenPos(), iconS, 0, n.activeSelf ? 1.0f : 0.45f);
    ImGui::Dummy(ImVec2(iconS + 3.0f, iconS));
    ImGui::SameLine(0, 2);

    bool opened = false;
    if (g_dex.renameTargetGo == n.go) {
        if (g_dex.renameFocusReq) { ImGui::SetKeyboardFocusHere(); g_dex.renameFocusReq = false; }
        ImGui::SetNextItemWidth(180);
        if (ImGui::InputText("##inren", g_dex.inlineRenameBuf, sizeof(g_dex.inlineRenameBuf),
                             ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll)) {
            DexCmd c; c.type = DexCmd::SetName; c.targetGo = n.go; c.sVal = g_dex.inlineRenameBuf;
            g_dex.cmdQueue.push_back(c);
            g_dex.renameTargetGo = nullptr;
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) g_dex.renameTargetGo = nullptr;
    } else {
        if (!n.activeSelf) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.58f, 0.62f, 1.0f));
        opened = ImGui::TreeNodeEx("##node", flags, "%s", n.name.c_str());
        if (!n.activeSelf) ImGui::PopStyleColor();

        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
            HandleTreeClick(n.go);
            DexCmd c; c.type = DexCmd::SelectGO; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
        }

        // Drag-and-Drop Reparenting (Transform::SetParent)
        if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
            void* payloadGo = n.go;
            ImGui::SetDragDropPayload("DEX_GO_PTR", &payloadGo, sizeof(void*));
            ImGui::Text("Move %s", n.name.c_str());
            ImGui::EndDragDropSource();
        }
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("DEX_GO_PTR")) {
                void* droppedGo = *(void* const*)payload->Data;
                if (droppedGo && droppedGo != n.go) {
                    DexCmd c; c.type = DexCmd::ReparentGO; c.targetGo = droppedGo; c.parentGo = n.go;
                    g_dex.cmdQueue.push_back(c);
                    g_statusMsg = "Reparented -> " + n.name;
                }
            }
            ImGui::EndDragDropTarget();
        }
    }

    // Full Dex++ v3.0 Context Menu
    if (ImGui::BeginPopupContextItem("ctx")) {
        if (ImGui::MenuItem("Cut")) {
            g_dex.clipboardGo = n.go;
            g_dex.clipboardCut = true;
            g_statusMsg = "Cut: " + n.name;
        }
        if (ImGui::MenuItem("Copy")) {
            g_dex.clipboardGo = n.go;
            g_dex.clipboardCut = false;
            g_statusMsg = "Copied ref: " + n.name;
        }
        if (ImGui::MenuItem("Paste Into", nullptr, false, g_dex.clipboardGo != nullptr && IsUnityAlive(g_dex.clipboardGo))) {
            DexCmd c; c.type = DexCmd::PasteIntoGO; c.targetGo = g_dex.clipboardGo; c.parentGo = n.go; c.bVal = g_dex.clipboardCut;
            g_dex.cmdQueue.push_back(c);
            if (g_dex.clipboardCut) g_dex.clipboardGo = nullptr;
        }
        if (ImGui::MenuItem("Duplicate")) {
            DexCmd c; c.type = DexCmd::CloneGO; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Rename (F2)")) {
            g_dex.renameTargetGo = n.go;
            g_dex.renameFocusReq = true;
            snprintf(g_dex.inlineRenameBuf, sizeof(g_dex.inlineRenameBuf), "%s", n.name.c_str());
        }
        if (ImGui::MenuItem("Select Children", nullptr, false, !n.children.empty())) {
            g_dex.selectedGos.clear();
            for (int ch : n.children) g_dex.selectedGos.push_back(g_dex.nodes[ch].go);
        }
        if (ImGui::MenuItem("Jump to Parent", nullptr, false, n.parentTf != nullptr)) {
            void* pgo = Offsets::RVA_Component_GetGameObject
                ? ((tGetPtrFn)(g_gaBase + Offsets::RVA_Component_GetGameObject))(n.parentTf, nullptr) : nullptr;
            if (pgo) { DexCmd c; c.type = DexCmd::SelectGO; c.targetGo = pgo; g_dex.cmdQueue.push_back(c); }
        }
        if (ImGui::MenuItem("Unparent (Move to Root)", nullptr, false, n.parentTf != nullptr)) {
            DexCmd c; c.type = DexCmd::ReparentGO; c.targetGo = n.go; c.parentGo = nullptr;
            g_dex.cmdQueue.push_back(c);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Teleport Player To")) {
            DexCmd c; c.type = DexCmd::TeleportPlayer; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
        }
        if (ImGui::MenuItem("Move (3D Gizmo)")) {
            DexCmd c; c.type = DexCmd::SelectGO; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
            g_dex.gizmoMode = GizmoMode::Move;
        }
        if (ImGui::MenuItem("Scale (3D Gizmo)")) {
            DexCmd c; c.type = DexCmd::SelectGO; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
            g_dex.gizmoMode = GizmoMode::Scale;
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Expand All"))   g_dex.expandCmd = 1;
        if (ImGui::MenuItem("Collapse All")) g_dex.expandCmd = -1;
        if (ImGui::MenuItem("Copy Path")) {
            std::string p = ComputeObjectPath(n.tf);
            ImGui::SetClipboardText(p.c_str());
            g_statusMsg = "Path copied: " + p;
        }
        if (ImGui::MenuItem("Save / Export Instance")) {
            DexCmd c; c.type = DexCmd::SelectGO; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
            g_dex.showSaveInst = true;
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Delete Children", nullptr, false, !n.children.empty())) {
            DexCmd c; c.type = DexCmd::DestroyChildren; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
        }
        if (ImGui::MenuItem("Delete", nullptr, false, IsUnityAlive(n.go))) {
            DexCmd c; c.type = DexCmd::DestroyGO; c.targetGo = n.go;
            g_dex.cmdQueue.push_back(c);
        }
        ImGui::EndPopup();
    }

    if (opened && !n.children.empty()) {
        for (int ch : n.children) DrawTreeNode(ch, filterLower);
        ImGui::TreePop();
    }
    ImGui::PopID();
}

static void DrawExplorerPane() {
    float h = g_dex.showProperties ? ImGui::GetContentRegionAvail().y * 0.48f : ImGui::GetContentRegionAvail().y;
    ImGui::BeginChild("DexHierarchy", ImVec2(0, h), ImGuiChildFlags_Borders);

    // Search + Expand/Collapse row
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 130.0f);
    ImGui::InputTextWithHint("##dexfilter", "Filter Explorer...", g_searchBuf, sizeof(g_searchBuf));
    ImGui::SameLine();
    if (ImGui::Button("Expand", ImVec2(58, 0)))   g_dex.expandCmd = 1;
    ImGui::SameLine();
    if (ImGui::Button("Collapse", ImVec2(64, 0))) g_dex.expandCmd = -1;

    std::string fl;
    for (char c : std::string(g_searchBuf)) fl += (char)tolower((unsigned char)c);

    if (g_dex.nodes.empty()) {
        ImGui::TextDisabled("No scene objects yet. Enter world & click Refresh.");
    } else {
        // Categorized Dex++ virtual root sections
        auto drawCategory = [&](const char* catName, DexIcons::DexClassIcon catIcon, auto&& pred) {
            std::vector<int> list;
            for (int r : g_dex.rootIndices)
                if (pred(g_dex.nodes[r])) list.push_back(r);
            if (list.empty()) return;

            ImGui::PushID(catName);
            float isz = ImGui::GetTextLineHeight();
            IconCache::DrawColoredIcon(ImGui::GetWindowDrawList(), "entities", catIcon,
                                       ImGui::GetCursorScreenPos(), isz);
            ImGui::Dummy(ImVec2(isz + 4.0f, isz));
            ImGui::SameLine(0, 2);
            bool open = ImGui::TreeNodeEx("##cat", ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth,
                                          "%s (%d)", catName, (int)list.size());
            if (open) {
                for (int r : list) DrawTreeNode(r, fl);
                ImGui::TreePop();
            }
            ImGui::PopID();
        };

        drawCategory("Local Player", DexIcons::DexClassIcon::GameObject,
                     [](const DexNode& n) { return n.isPlayerSub; });
        drawCategory("Active Scene", DexIcons::DexClassIcon::Scene,
                     [](const DexNode& n) { return !n.isPlayerSub && !n.isCtrlSub && n.activeSelf; });
        drawCategory("DontDestroyOnLoad / Controllers", DexIcons::DexClassIcon::Script,
                     [](const DexNode& n) { return !n.isPlayerSub && n.isCtrlSub; });
        if (g_dex.showInactive) {
            drawCategory("Hidden / Inactive", DexIcons::DexClassIcon::Folder,
                         [](const DexNode& n) { return !n.isPlayerSub && !n.isCtrlSub && !n.activeSelf; });
        }
    }
    g_dex.expandCmd = 0;
    ImGui::EndChild();
}

static void DrawPropertiesPane() {
    ImGui::BeginChild("DexProperties", ImVec2(0, 0), ImGuiChildFlags_Borders);
    if (!g_dex.selectedGo || !g_dex.selAlive) {
        ImGui::TextDisabled("Select an object in Explorer to inspect Properties.");
        ImGui::EndChild();
        return;
    }

    if (g_lastEditGo != g_dex.selectedGo) {
        g_lastEditGo = g_dex.selectedGo;
        snprintf(g_renameBuf, sizeof(g_renameBuf), "%s", g_dex.selName.c_str());
        snprintf(g_tagBuf, sizeof(g_tagBuf), "%s", g_dex.selTag.c_str());
    }

    // Header + quick actions
    ImGui::TextColored(ImVec4(0.30f, 0.70f, 1.0f, 1.0f), "%s", g_dex.selName.c_str());
    if (g_dex.showPointers) {
        ImGui::SameLine();
        ImGui::TextDisabled("(0x%llX)", (unsigned long long)(uintptr_t)g_dex.selectedGo);
    }
    if (!g_dex.selPath.empty()) ImGui::TextDisabled("%s", g_dex.selPath.c_str());

    if (DexChipButton("Refresh##p", DexIcons::DexClassIcon::Generic)) {
        DexCmd c; c.type = DexCmd::SelectGO; c.targetGo = g_dex.selectedGo; g_dex.cmdQueue.push_back(c);
    }
    ImGui::SameLine();
    if (DexChipButton("Teleport##p", DexIcons::DexClassIcon::Teleport)) {
        DexCmd c; c.type = DexCmd::TeleportPlayer; c.targetGo = g_dex.selectedGo; g_dex.cmdQueue.push_back(c);
    }
    ImGui::SameLine();
    if (DexChipButton("Duplicate##p", DexIcons::DexClassIcon::Duplicate)) {
        DexCmd c; c.type = DexCmd::CloneGO; c.targetGo = g_dex.selectedGo; g_dex.cmdQueue.push_back(c);
    }
    ImGui::SameLine();
    if (DexChipButton("Delete##p", DexIcons::DexClassIcon::Delete)) {
        DexCmd c; c.type = DexCmd::DestroyGO; c.targetGo = g_dex.selectedGo; g_dex.cmdQueue.push_back(c);
    }

    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##propfilter", "Search properties...", g_propSearch, sizeof(g_propSearch));
    std::string pfl;
    for (char c : std::string(g_propSearch)) pfl += (char)tolower((unsigned char)c);

    // Category: Identity & Transform
    if (ImGui::CollapsingHeader("Data / Identity & Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::BeginTable("##goprops", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, 120.0f);
            ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted("Active");
            ImGui::TableNextColumn();
            bool act = g_dex.selActive;
            if (ImGui::Checkbox("##actp", &act)) {
                DexCmd c; c.type = DexCmd::SetActive; c.targetGo = g_dex.selectedGo; c.bVal = act;
                g_dex.cmdQueue.push_back(c);
            }

            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted("Name");
            ImGui::TableNextColumn();
            ImGui::SetNextItemWidth(-1);
            if (ImGui::InputText("##namep", g_renameBuf, sizeof(g_renameBuf), ImGuiInputTextFlags_EnterReturnsTrue)) {
                DexCmd c; c.type = DexCmd::SetName; c.targetGo = g_dex.selectedGo; c.sVal = g_renameBuf;
                g_dex.cmdQueue.push_back(c);
            }

            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted("Tag");
            ImGui::TableNextColumn();
            ImGui::SetNextItemWidth(-1);
            if (ImGui::InputText("##tagp", g_tagBuf, sizeof(g_tagBuf), ImGuiInputTextFlags_EnterReturnsTrue)) {
                DexCmd c; c.type = DexCmd::SetTag; c.targetGo = g_dex.selectedGo; c.sVal = g_tagBuf;
                g_dex.cmdQueue.push_back(c);
            }

            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted("Layer");
            ImGui::TableNextColumn();
            int layer = g_dex.selLayer;
            ImGui::SetNextItemWidth(-1);
            if (ImGui::InputInt("##layerp", &layer, 0, 0)) {
                g_dex.selLayer = layer;
                DexCmd c; c.type = DexCmd::SetLayer; c.targetGo = g_dex.selectedGo; c.iVal = layer;
                g_dex.cmdQueue.push_back(c);
            }

            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted("Position");
            ImGui::TableNextColumn();
            ImGui::SetNextItemWidth(-1);
            if (ImGui::DragFloat3("##posp", &g_dex.selPos.x, 0.1f, 0.0f, 0.0f, "%.2f")) {
                DexCmd c; c.type = DexCmd::SetPos; c.targetGo = g_dex.selectedGo; c.vVal = g_dex.selPos;
                g_dex.cmdQueue.push_back(c);
            }
            if (ImGui::IsItemActive()) g_dex.uiEditingTransform = true;

            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted("Rotation");
            ImGui::TableNextColumn();
            ImGui::SetNextItemWidth(-1);
            if (ImGui::DragFloat3("##rotp", &g_dex.selEuler.x, 0.5f, 0.0f, 0.0f, "%.1f")) {
                DexCmd c; c.type = DexCmd::SetEuler; c.targetGo = g_dex.selectedGo; c.vVal = g_dex.selEuler;
                g_dex.cmdQueue.push_back(c);
            }
            if (ImGui::IsItemActive()) g_dex.uiEditingTransform = true;

            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::TextUnformatted("Scale");
            ImGui::TableNextColumn();
            ImGui::SetNextItemWidth(-1);
            if (ImGui::DragFloat3("##scalep", &g_dex.selScale.x, 0.05f, 0.0f, 0.0f, "%.2f")) {
                DexCmd c; c.type = DexCmd::SetScale; c.targetGo = g_dex.selectedGo; c.vVal = g_dex.selScale;
                g_dex.cmdQueue.push_back(c);
            }
            if (ImGui::IsItemActive()) g_dex.uiEditingTransform = true;

            ImGui::EndTable();
        }
    }

    // Components
    ImGui::Separator();
    ImGui::Text("Components (%d)", (int)g_dex.selComponents.size());
    for (int ci = 0; ci < (int)g_dex.selComponents.size(); ++ci) {
        auto& comp = g_dex.selComponents[ci];
        if (!pfl.empty()) {
            std::string cl; for (char c : comp.className) cl += (char)tolower((unsigned char)c);
            bool anyField = false;
            for (const auto& f : comp.fields) {
                std::string fn; for (char c : f.name) fn += (char)tolower((unsigned char)c);
                if (fn.find(pfl) != std::string::npos) { anyField = true; break; }
            }
            if (cl.find(pfl) == std::string::npos && !anyField) continue;
        }

        ImGui::PushID(ci);
        float isz = ImGui::GetTextLineHeight();
        IconCache::DrawColoredIcon(ImGui::GetWindowDrawList(), comp.icon.c_str(), comp.dexIcon,
                                   ImGui::GetCursorScreenPos(), isz);
        ImGui::Dummy(ImVec2(isz + 4.0f, isz));
        ImGui::SameLine(0, 2);
        bool open = ImGui::CollapsingHeader(comp.className.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
        if (open) {
            if (comp.isBehaviour) {
                bool en = comp.enabled;
                if (ImGui::Checkbox("Enabled", &en)) {
                    comp.enabled = en;
                    DexCmd c; c.type = DexCmd::SetCompEnabled; c.targetComp = comp.ptr; c.bVal = en;
                    g_dex.cmdQueue.push_back(c);
                }
                ImGui::SameLine();
            }
            if (ImGui::SmallButton("Method Inspector ->")) {
                DexCmd c; c.type = DexCmd::InspectClass; c.targetKlass = comp.klass;
                g_dex.cmdQueue.push_back(c);
                g_dex.showInspector = true;
            }

            if (ImGui::BeginTable("##cfields", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                ImGui::TableSetupColumn("Field", ImGuiTableColumnFlags_WidthFixed, 145.0f);
                ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
                for (int fi = 0; fi < (int)comp.fields.size(); ++fi) {
                    auto& f = comp.fields[fi];
                    if (!pfl.empty()) {
                        std::string fn; for (char c : f.name) fn += (char)tolower((unsigned char)c);
                        if (fn.find(pfl) == std::string::npos) continue;
                    }
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(f.name.c_str());
                    ImGui::TableNextColumn();
                    ImGui::PushID(fi);
                    char buf[64];
                    switch (f.typeEnum) {
                        case 2:
                            if (ImGui::Checkbox("##b", &f.bVal)) {
                                DexCmd c; c.type = DexCmd::SetFieldVal; c.targetComp = comp.ptr; c.fieldInfo = f;
                                g_dex.cmdQueue.push_back(c);
                            }
                            break;
                        case 3: case 4: case 5: case 6: case 7: case 8: case 9:
                            ImGui::SetNextItemWidth(-1);
                            if (ImGui::InputInt("##i", &f.iVal, 0, 0)) {
                                DexCmd c; c.type = DexCmd::SetFieldVal; c.targetComp = comp.ptr; c.fieldInfo = f;
                                g_dex.cmdQueue.push_back(c);
                            }
                            break;
                        case 0x0C:
                            ImGui::SetNextItemWidth(-1);
                            if (ImGui::DragFloat("##f", &f.fVal, 0.05f, 0.0f, 0.0f, "%.3f")) {
                                DexCmd c; c.type = DexCmd::SetFieldVal; c.targetComp = comp.ptr; c.fieldInfo = f;
                                g_dex.cmdQueue.push_back(c);
                            }
                            break;
                        case 0x0B: case 0x0D:
                            snprintf(buf, sizeof(buf), "%.4f", f.dVal);
                            ImGui::InputText("##d", buf, sizeof(buf), ImGuiInputTextFlags_ReadOnly);
                            break;
                        case 0x0E:
                            ImGui::Text("\"%s\"", f.sVal.c_str());
                            break;
                        case 0x11:
                            ImGui::SetNextItemWidth(-1);
                            if (ImGui::DragFloat3("##v", &f.vVal.x, 0.05f, 0.0f, 0.0f, "%.2f")) {
                                DexCmd c; c.type = DexCmd::SetFieldVal; c.targetComp = comp.ptr; c.fieldInfo = f;
                                g_dex.cmdQueue.push_back(c);
                            }
                            break;
                        default:
                            snprintf(buf, sizeof(buf), "+0x%X (%s)", f.offset, TypeEnumLabel(f.typeEnum));
                            ImGui::TextDisabled("%s", buf);
                            break;
                    }
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
}

static void DrawConsoleWindow() {
    ImGui::SetNextWindowSize(ImVec2(560, 280), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Console##dex", &g_dex.showConsole, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }
    const char* fLabels[] = { "All", "Info", "Warn", "Hook" };
    for (int i = 0; i < 4; ++i) {
        if (i > 0) ImGui::SameLine();
        if (DexChipButton(fLabels[i], DexIcons::DexClassIcon::Console, g_dex.consoleFilter == i))
            g_dex.consoleFilter = i;
    }
    ImGui::SameLine();
    if (ImGui::Button("Clear")) { std::lock_guard<std::mutex> lk(g_dex.logMtx); g_dex.logs.clear(); }
    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &g_dex.consoleAutoScr);
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##csearch", "Filter console output...", g_consSearch, sizeof(g_consSearch));
    std::string fl; for (char c : std::string(g_consSearch)) fl += (char)tolower((unsigned char)c);

    ImGui::BeginChild("##conslog", ImVec2(0, 0), ImGuiChildFlags_Borders);
    std::lock_guard<std::mutex> lk(g_dex.logMtx);
    for (const auto& e : g_dex.logs) {
        if (g_dex.consoleFilter == 1 && e.level != DexExplorer::LogLevel::Info) continue;
        if (g_dex.consoleFilter == 2 && e.level != DexExplorer::LogLevel::Warn) continue;
        if (g_dex.consoleFilter == 3 && e.level != DexExplorer::LogLevel::Hook) continue;
        if (!fl.empty()) {
            std::string ml; for (char c : e.msg) ml += (char)tolower((unsigned char)c);
            if (ml.find(fl) == std::string::npos) continue;
        }
        ImVec4 col = (e.level == DexExplorer::LogLevel::Warn) ? ImVec4(1.0f, 0.78f, 0.25f, 1.0f)
                   : (e.level == DexExplorer::LogLevel::Hook) ? ImVec4(0.35f, 0.88f, 0.58f, 1.0f)
                                                              : ImVec4(0.86f, 0.90f, 0.95f, 1.0f);
        ImGui::TextColored(col, "[%llu] %s", (unsigned long long)(e.tsMs / 1000), e.msg.c_str());
    }
    if (g_dex.consoleAutoScr && ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
        ImGui::SetScrollHereY(1.0f);
    ImGui::EndChild();
    ImGui::End();
}

static void DrawMethodInspectorWindow() {
    ImGui::SetNextWindowSize(ImVec2(580, 420), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Method Inspector##dex", &g_dex.showInspector, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }
    if (!g_dex.inspKlass) {
        ImGui::TextDisabled("Click 'Method Inspector ->' on any component in Properties.");
        ImGui::End();
        return;
    }
    ImGui::TextColored(ImVec4(0.32f, 0.85f, 0.58f, 1.0f), "Class: %s", g_dex.inspKlassName.c_str());
    if (g_dex.showPointers) {
        ImGui::SameLine();
        ImGui::TextDisabled("(Il2CppClass 0x%llX)", (unsigned long long)(uintptr_t)g_dex.inspKlass);
    }
    if (!g_dex.inspHierarchy.empty()) {
        std::string h;
        for (size_t i = 0; i < g_dex.inspHierarchy.size(); ++i) {
            if (i > 0) h += " -> ";
            h += g_dex.inspHierarchy[i];
        }
        ImGui::TextDisabled("Hierarchy: %s", h.c_str());
    }
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##inspf", "Filter fields / RVAs...", g_inspSearch, sizeof(g_inspSearch));
    std::string fl; for (char c : std::string(g_inspSearch)) fl += (char)tolower((unsigned char)c);

    if (ImGui::BeginTabBar("##insptabs")) {
        if (ImGui::BeginTabItem("Runtime Methods")) {
            if (ImGui::BeginTable("##mtbl", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
                ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 34);
                ImGui::TableSetupColumn("RVA", ImGuiTableColumnFlags_WidthFixed, 100);
                ImGui::TableSetupColumn("MetadataIdx", ImGuiTableColumnFlags_WidthFixed, 95);
                ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();
                for (const auto& m : g_dex.inspMethods) {
                    char rvaBuf[32];
                    snprintf(rvaBuf, sizeof(rvaBuf), "0x%llX", (unsigned long long)m.rva);
                    if (!fl.empty() && std::string(rvaBuf).find(fl) == std::string::npos) continue;
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn(); ImGui::Text("%d", m.index);
                    ImGui::TableNextColumn(); ImGui::TextColored(ImVec4(0.38f, 0.78f, 1.0f, 1.0f), "%s", rvaBuf);
                    ImGui::TableNextColumn(); ImGui::Text("%u", m.mdIdx);
                    ImGui::TableNextColumn();
                    ImGui::PushID(m.index);
                    if (ImGui::SmallButton("Copy RVA")) ImGui::SetClipboardText(rvaBuf);
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Class Fields")) {
            if (ImGui::BeginTable("##ftbl", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
                ImGui::TableSetupColumn("Offset", ImGuiTableColumnFlags_WidthFixed, 64);
                ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 90);
                ImGui::TableSetupColumn("Flags", ImGuiTableColumnFlags_WidthFixed, 70);
                ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();
                for (const auto& f : g_dex.inspFields) {
                    if (!fl.empty()) {
                        std::string nl; for (char c : f.name) nl += (char)tolower((unsigned char)c);
                        if (nl.find(fl) == std::string::npos) continue;
                    }
                    ImGui::TableNextRow();
                    ImGui::TableNextColumn(); ImGui::Text("+0x%X", f.offset);
                    ImGui::TableNextColumn(); ImGui::Text("%s", TypeEnumLabel(f.typeEnum));
                    ImGui::TableNextColumn(); ImGui::TextDisabled("%s", f.isStatic ? "static" : (f.isConst ? "const" : "inst"));
                    ImGui::TableNextColumn(); ImGui::TextUnformatted(f.name.c_str());
                }
                ImGui::EndTable();
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
}

static void DrawSaveInstanceWindow() {
    ImGui::SetNextWindowSize(ImVec2(480, 340), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Save Instance##dex", &g_dex.showSaveInst, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }
    if (!g_dex.selectedGo || !g_dex.selAlive) {
        ImGui::TextDisabled("Select an object in Explorer first.");
        ImGui::End();
        return;
    }
    if (ImGui::Button("Generate Snapshot")) {
        g_dex.savePreviewText = BuildSaveInstanceJson();
    }
    ImGui::SameLine();
    if (ImGui::Button("Save to JSON File")) {
        if (g_dex.savePreviewText.empty()) g_dex.savePreviewText = BuildSaveInstanceJson();
        std::string safeName = g_dex.selName.empty() ? "instance" : g_dex.selName;
        for (char& ch : safeName)
            if (!isalnum((unsigned char)ch) && ch != '_' && ch != '-') ch = '_';
        std::string path = "dex_saved_" + safeName + ".json";
        std::ofstream f(path, std::ios::binary);
        if (f) {
            f << g_dex.savePreviewText;
            g_dex.saveLastFile = "Saved: " + path;
            DexExplorer::Log(DexExplorer::LogLevel::Info, "Saved instance to %s", path.c_str());
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Copy JSON")) {
        if (g_dex.savePreviewText.empty()) g_dex.savePreviewText = BuildSaveInstanceJson();
        ImGui::SetClipboardText(g_dex.savePreviewText.c_str());
    }
    if (!g_dex.saveLastFile.empty())
        ImGui::TextColored(ImVec4(0.35f, 0.88f, 0.58f, 1.0f), "%s", g_dex.saveLastFile.c_str());

    if (g_dex.savePreviewText.empty()) g_dex.savePreviewText = BuildSaveInstanceJson();
    ImGui::BeginChild("##saveprev", ImVec2(0, 0), ImGuiChildFlags_Borders);
    ImGui::TextUnformatted(g_dex.savePreviewText.c_str());
    ImGui::EndChild();
    ImGui::End();
}

static void DrawPreview3DWindow() {
    ImGui::SetNextWindowSize(ImVec2(320, 320), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("3D Preview##dex", &g_dex.showPreview3D, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }
    if (!g_dex.selectedGo || !g_dex.selAlive) {
        ImGui::TextDisabled("Select an object to preview.");
        ImGui::End();
        return;
    }
    if (ImGui::Button("Reset View")) { g_prevYaw = 0.55f; g_prevPitch = 0.35f; g_prevZoom = 1.0f; }
    ImGui::SameLine();
    ImGui::TextDisabled("Drag to orbit | Pos (%.1f, %.1f, %.1f)", g_dex.selPos.x, g_dex.selPos.y, g_dex.selPos.z);

    ImVec2 avail = ImGui::GetContentRegionAvail();
    if (avail.x < 40) avail.x = 40;
    if (avail.y < 40) avail.y = 40;
    ImVec2 p0 = ImGui::GetCursorScreenPos();
    ImGui::InvisibleButton("##3dorb", avail);
    if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        ImVec2 d = ImGui::GetIO().MouseDelta;
        g_prevYaw   += d.x * 0.01f;
        g_prevPitch += d.y * 0.01f;
    }
    if (ImGui::IsItemHovered() && fabsf(ImGui::GetIO().MouseWheel) > 0.01f) {
        g_prevZoom = fmaxf(0.3f, fminf(4.0f, g_prevZoom + ImGui::GetIO().MouseWheel * 0.1f));
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p0, ImVec2(p0.x + avail.x, p0.y + avail.y), IM_COL32(28, 28, 30, 255), 3.0f);
    ImVec2 ctr(p0.x + avail.x * 0.5f, p0.y + avail.y * 0.5f);
    float s = fminf(avail.x, avail.y) * 0.25f * g_prevZoom;

    auto proj = [&](float x, float y, float z) -> ImVec2 {
        float cy = cosf(g_prevYaw), sy = sinf(g_prevYaw);
        float cp = cosf(g_prevPitch), sp = sinf(g_prevPitch);
        float x1 = x * cy - z * sy;
        float z1 = x * sy + z * cy;
        float y2 = y * cp - z1 * sp;
        return ImVec2(ctr.x + x1 * s, ctr.y - y2 * s);
    };

    // Draw scaled wireframe cube around selected bounds
    float sx = fmaxf(0.25f, fminf(3.0f, fabsf(g_dex.selScale.x)));
    float sy = fmaxf(0.25f, fminf(3.0f, fabsf(g_dex.selScale.y)));
    float sz = fmaxf(0.25f, fminf(3.0f, fabsf(g_dex.selScale.z)));
    ImVec2 c[8] = {
        proj(-sx,-sy,-sz), proj( sx,-sy,-sz), proj( sx, sy,-sz), proj(-sx, sy,-sz),
        proj(-sx,-sy, sz), proj( sx,-sy, sz), proj( sx, sy, sz), proj(-sx, sy, sz)
    };
    ImU32 wire = IM_COL32(56, 189, 248, 210);
    for (int i = 0; i < 4; ++i) {
        dl->AddLine(c[i], c[(i + 1) % 4], wire, 1.5f);
        dl->AddLine(c[4 + i], c[4 + ((i + 1) % 4)], wire, 1.5f);
        dl->AddLine(c[i], c[4 + i], wire, 1.5f);
    }
    // World Axes
    ImVec2 o = proj(0, 0, 0);
    dl->AddLine(o, proj(1.4f, 0, 0), IM_COL32(255, 75, 75, 255), 2.0f);
    dl->AddLine(o, proj(0, 1.4f, 0), IM_COL32(75, 255, 95, 255), 2.0f);
    dl->AddLine(o, proj(0, 0, 1.4f), IM_COL32(75, 155, 255, 255), 2.0f);
    ImGui::End();
}

static void DrawSettingsWindow() {
    ImGui::SetNextWindowSize(ImVec2(320, 250), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Dex Settings##dex", &g_dex.showSettings, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }
    ImGui::Checkbox("Dock Explorer Right", &g_cfg.explorer_dock_right);
    ImGui::Checkbox("Show Inactive GameObjects", &g_dex.showInactive);
    ImGui::Checkbox("Show Memory Pointers", &g_dex.showPointers);
    ImGui::Checkbox("Compact Rows", &g_dex.compactRows);
    ImGui::SliderFloat("Width", &g_cfg.explorer_width, 420.0f, 1200.0f, "%.0f px");
    ImGui::SliderFloat("Auto Refresh", &g_cfg.dex_auto_refresh, 0.0f, 30.0f, "%.1f s");
    ImGui::End();
}

} // namespace

// ============================================================
// Render Entry Point — Top Floating Bar + Dex++ Studio Suite
// ============================================================
void DexExplorer::Render() {
    std::lock_guard<std::mutex> lock(g_dex.mtx);
    Theme::PushDexStyle();

    ImGuiIO& io = ImGui::GetIO();

    // ---------- 1) Top Floating Bar ("seton-zzz v0.1.0") ----------
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f - 390.0f, 8.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(780.0f, 36.0f), ImGuiCond_Always);
    if (ImGui::Begin("seton-zzz v0.1.0##dexbar", nullptr,
                     ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        ImGui::TextColored(ImVec4(0.32f, 0.78f, 1.0f, 1.0f), "seton-zzz v0.1.0");
        ImGui::SameLine(0, 12);
        if (DexChipButton("Explorer", DexIcons::DexClassIcon::Scene, g_dex.showExplorer))
            g_dex.showExplorer = !g_dex.showExplorer;
        ImGui::SameLine();
        if (DexChipButton("Properties", DexIcons::DexClassIcon::Script, g_dex.showProperties))
            g_dex.showProperties = !g_dex.showProperties;
        ImGui::SameLine();
        if (DexChipButton("Console", DexIcons::DexClassIcon::Console, g_dex.showConsole))
            g_dex.showConsole = !g_dex.showConsole;
        ImGui::SameLine();
        if (DexChipButton("Methods", DexIcons::DexClassIcon::Network, g_dex.showInspector))
            g_dex.showInspector = !g_dex.showInspector;
        ImGui::SameLine();
        if (DexChipButton("Save", DexIcons::DexClassIcon::Save, g_dex.showSaveInst))
            g_dex.showSaveInst = !g_dex.showSaveInst;
        ImGui::SameLine();
        if (DexChipButton("3D", DexIcons::DexClassIcon::Preview3D, g_dex.showPreview3D))
            g_dex.showPreview3D = !g_dex.showPreview3D;
        ImGui::SameLine();
        if (DexChipButton("Settings", DexIcons::DexClassIcon::SelectPart, g_dex.showSettings))
            g_dex.showSettings = !g_dex.showSettings;
        ImGui::SameLine(0, 14);
        if (ImGui::Button("Refresh", ImVec2(64, 22))) {
            g_dex.refreshQueued = true;
            g_statusMsg = "Refreshing hierarchy...";
        }
        ImGui::SameLine();
        if (ImGui::Button("X", ImVec2(24, 22)))
            g_cfg.show_dex_explorer = false;
    }
    ImGui::End();

    // ---------- 2) Dockable Explorer + Properties Workspace ----------
    ++s_drawFrame;
    std::vector<int> visibleOrder;
    s_visibleOrderScratch = &visibleOrder;
    g_dex.uiEditingTransform = false;

    if (g_dex.showExplorer || g_dex.showProperties) {
        float w = g_cfg.explorer_width < 360.0f ? 620.0f : g_cfg.explorer_width;
        ImVec2 basePos = g_cfg.explorer_dock_right
            ? ImVec2(io.DisplaySize.x - w - 10.0f, 52.0f)
            : ImVec2(20.0f, 52.0f);
        ImGui::SetNextWindowPos(basePos, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(w, io.DisplaySize.y * 0.86f), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSizeConstraints(ImVec2(380, 320), ImVec2(1400, 2000));

        if (ImGui::Begin("Seton Explorer##dexmain", nullptr, ImGuiWindowFlags_NoCollapse)) {
            // Toolbar
            if (DexChipButton("Refresh##tb", DexIcons::DexClassIcon::Generic)) {
                g_dex.refreshQueued = true;
                g_statusMsg = "Refreshing...";
            }
            ImGui::SameLine();
            if (DexChipButton("Move##tb", DexIcons::DexClassIcon::Teleport, g_dex.gizmoMode == GizmoMode::Move))
                g_dex.gizmoMode = (g_dex.gizmoMode == GizmoMode::Move ? GizmoMode::None : GizmoMode::Move);
            ImGui::SameLine();
            if (DexChipButton("Scale##tb", DexIcons::DexClassIcon::Preview3D, g_dex.gizmoMode == GizmoMode::Scale))
                g_dex.gizmoMode = (g_dex.gizmoMode == GizmoMode::Scale ? GizmoMode::None : GizmoMode::Scale);
            ImGui::SameLine();
            ImGui::TextDisabled("%d objs | %d roots", (int)g_dex.nodes.size(), (int)g_dex.rootIndices.size());

            // Keyboard shortcut F2 inline rename
            if (g_dex.selectedGo && ImGui::IsKeyPressed(ImGuiKey_F2)) {
                g_dex.renameTargetGo = g_dex.selectedGo;
                g_dex.renameFocusReq = true;
                snprintf(g_dex.inlineRenameBuf, sizeof(g_dex.inlineRenameBuf), "%s", g_dex.selName.c_str());
            }

            if (!g_statusMsg.empty())
                ImGui::TextColored(ImVec4(0.32f, 0.78f, 1.0f, 1.0f), "%s", g_statusMsg.c_str());

            if (g_dex.showExplorer)   DrawExplorerPane();
            if (g_dex.showProperties) DrawPropertiesPane();
        }
        ImGui::End();
    }

    // ---------- 3) Suite Utility Windows ----------
    if (g_dex.showConsole)   DrawConsoleWindow();
    if (g_dex.showInspector) DrawMethodInspectorWindow();
    if (g_dex.showSaveInst)  DrawSaveInstanceWindow();
    if (g_dex.showPreview3D) DrawPreview3DWindow();
    if (g_dex.showSettings)  DrawSettingsWindow();

    s_visibleOrderScratch = nullptr;
    Theme::PopDexStyle();
}

void DexExplorer::RenderGizmoOverlay() {
    std::lock_guard<std::mutex> lock(g_dex.mtx);
    if (!g_dex.gizmoVisible || g_dex.gizmoMode == GizmoMode::None || !g_dex.selectedGo || !g_dex.selAlive)
        return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    ImVec2 o = g_dex.gizmoOrigin;
    ImVec2 ends[3] = { g_dex.gizmoEndX, g_dex.gizmoEndY, g_dex.gizmoEndZ };
    ImU32  cols[3] = { IM_COL32(255, 65, 65, 255), IM_COL32(65, 255, 85, 255), IM_COL32(65, 145, 255, 255) };
    const char* lbl[3] = { "X", "Y", "Z" };

    ImVec2 mouse = ImGui::GetIO().MousePos;
    bool mouseDown = ImGui::IsMouseDown(ImGuiMouseButton_Left);
    bool mouseClicked = ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    if (!mouseDown) g_dex.activeAxis = -1;

    for (int a = 0; a < 3; ++a) {
        dl->AddLine(o, ends[a], cols[a], 3.0f);
        dl->AddCircleFilled(ends[a], 7.0f, cols[a]);
        dl->AddText(ImVec2(ends[a].x + 8.0f, ends[a].y - 6.0f), cols[a], lbl[a]);
        float dx = mouse.x - ends[a].x;
        float dy = mouse.y - ends[a].y;
        if (mouseClicked && (dx * dx + dy * dy <= 16.0f * 16.0f)) g_dex.activeAxis = a;
    }

    if (mouseDown && g_dex.activeAxis >= 0 && g_dex.activeAxis < 3) {
        int a = g_dex.activeAxis;
        ImVec2 dir(ends[a].x - o.x, ends[a].y - o.y);
        float len = sqrtf(dir.x * dir.x + dir.y * dir.y);
        if (len > 1.0f) {
            ImVec2 delta = ImGui::GetIO().MouseDelta;
            float proj = (delta.x * (dir.x / len) + delta.y * (dir.y / len)) * 0.03f;
            if (fabsf(proj) > 0.0001f) {
                if (g_dex.gizmoMode == GizmoMode::Move) {
                    if (a == 0) g_dex.selPos.x += proj;
                    if (a == 1) g_dex.selPos.y += proj;
                    if (a == 2) g_dex.selPos.z += proj;
                    DexCmd c; c.type = DexCmd::SetPos; c.targetGo = g_dex.selectedGo; c.vVal = g_dex.selPos;
                    g_dex.cmdQueue.push_back(c);
                } else if (g_dex.gizmoMode == GizmoMode::Scale) {
                    if (a == 0) g_dex.selScale.x = fmaxf(0.05f, g_dex.selScale.x + proj);
                    if (a == 1) g_dex.selScale.y = fmaxf(0.05f, g_dex.selScale.y + proj);
                    if (a == 2) g_dex.selScale.z = fmaxf(0.05f, g_dex.selScale.z + proj);
                    DexCmd c; c.type = DexCmd::SetScale; c.targetGo = g_dex.selectedGo; c.vVal = g_dex.selScale;
                    g_dex.cmdQueue.push_back(c);
                }
            }
        }
    }
}
