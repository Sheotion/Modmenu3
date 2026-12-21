// hooks.cpp — Seton ZZZ ImGui Mod Menu (Reworked against dump_max_v25)
// Rule 1 verified RVAs, calling conventions (static vs instance), & layouts.

#include "hooks.h"
#include "menu.h"
#include "theme.h"
#include "offsets.h"
#include "dex_explorer.h"
#include "icon_cache.h"
#include "MinHook.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>
#include <dxgi.h>
#include <windows.h>
#include <vector>
#include <string>
#include <unordered_set>
#include <unordered_map>
#include <algorithm>
#include <cstring>
#include <cmath>
#include <cstdio>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static uintptr_t g_gaBase = 0;

// ============================================================
// IL2CPP calling convention typedefs (MSVC x64)
// ============================================================
struct Vec3 { float x, y, z; }; // 12 bytes -> returned via hidden RCX, passed by const Vec3*

using tSetIntFn         = void(__fastcall*)(int, void*);
using tSetFloatFn       = void(__fastcall*)(void*, float, void*);
using tGetVec3RetFn     = Vec3(__fastcall*)(void*, void*);
using tSetVector3Fn     = void(__fastcall*)(void*, const Vec3*, void*);
using tGetMainCamFn     = void*(__fastcall*)(void*);
using tGetTransformFn   = void*(__fastcall*)(void*, void*);
using tVoidMethodFn     = void(__fastcall*)(void*, void*);
using tVoidBoolFn       = void(__fastcall*)(void*, bool, void*);
using tVoidBool2Fn      = void(__fastcall*)(void*, bool, bool, void*);
using tVoidArg1Fn       = void(__fastcall*)(void*, void*, void*);
using tBoolMethodFn     = bool(__fastcall*)(void*, void*);
using tBoolArg1Fn       = bool(__fastcall*)(void*, void*, void*);
using tBoolArg1IntFn    = bool(__fastcall*)(int, void*);
using tIntMethodFn      = int(__fastcall*)(void*, void*);
using tIntIntMethodFn   = int(__fastcall*)(void*, int, void*);
using tFloatMethodFn    = float(__fastcall*)(void*, void*);
using tBeHitFn          = void(__fastcall*)(void*, void*, void*);
using tModifyPropFn     = double(__fastcall*)(void*, int, void*, int, double, double, void*);
using tModifyProp4Fn    = double(__fastcall*)(void*, int, void*, int, double, void*);
using tModifyProp5EclFn = double(__fastcall*)(void*, void*, int, void*, int, double, void*);
using tGetPropFn        = double(__fastcall*)(void*, int, void*, void*);
using tGetEntityCampFn  = int(__fastcall*)(void*, void*);
using tGetEntityPropsFn = void*(__fastcall*)(void*, void*);
using tBigiafloeocFn    = bool(__fastcall*)(void*, void*, void*, void*, void*, void*, void*, void*, void*, uint32_t, bool, void*); // STATIC -> bool
using tTryHitFn         = void(__fastcall*)(void*, void*, bool, bool, bool, void*); // STATIC 5 params + mi
using tBldkHitFn        = int(__fastcall*)(void*, void*, void*, void*, void*, void*, uint32_t, bool, bool, void*); // STATIC
using tHitReactFn       = int(__fastcall*)(void*, void*, int, void*, void*, bool, void*, bool, void*);
using tHitDirectFn      = void(__fastcall*)(void*, void*, void*);
using tHitDirect2Fn     = bool(__fastcall*)(void*, void*, void*);
using tOgSetInvincFn    = void(__fastcall*)(void*, int, void*);
using tHitInfoIntFn     = int(__fastcall*)(void*, void*);
using tSkinOwnedFn      = bool(__fastcall*)(void*, int, void*);
using tSkinIntBoolFn    = bool(__fastcall*)(void*, int, bool, void*);
using tSkinOwnedObjFn   = bool(__fastcall*)(void*, uint64_t, void*); // 8-byte struct JFIPBFFKEPK
using tSkinStatusObjFn  = int(__fastcall*)(void*, uint64_t, void*);  // 8-byte struct JFIPBFFKEPK
using tSkinStatusIntFn  = int(__fastcall*)(void*, int, void*);
using tSkinSendSaveFn   = void(__fastcall*)(void*, uint64_t, void*, void*);
using tSkinEquipRpcFn   = void(__fastcall*)(void*, int, void*, void*);
using tSkinGetEqFn      = int(__fastcall*)(void*, int, void*);
using tSkinMgrListFn    = void*(__fastcall*)(void*, uint32_t, bool, bool, void*);
using tSkinMgrEquipFn   = void(__fastcall*)(void*, void*, void*, void*);
using tSkinMgrGetCurFn  = void*(__fastcall*)(void*, uint32_t, bool, void*);
using tSkinMgrGetIdFn   = uint32_t(__fastcall*)(void*, uint32_t, void*);
using tSkinMgrGetId2Fn  = int(__fastcall*)(void*, int, bool, void*);
using tSkinMgrChk3Fn    = bool(__fastcall*)(void*, uint32_t, uint32_t, void*);
using tSkinSetAgentFn   = void(__fastcall*)(void*, int, uint32_t, void*);
using tSkinInitDataFn   = void(__fastcall*)(void*, int, int, void*);
using tAgentCanUseFn    = bool(__fastcall*)(void*, void*, bool, void*);
using tAgentCheck3Fn    = bool(__fastcall*)(void*, void*, int, void*);
using tAgentIntFn       = int(__fastcall*)(void*, void*);
using tAgentSkillFn     = int(__fastcall*)(void*, int, void*);
using tEntityTickFn     = void(__fastcall*)(void*, void*, void*);
using tFighterCampFn    = int(__fastcall*)(void*, void*);
using tPhysMoveStatFn   = void(__fastcall*)(float, void*, void*, void*, void*);
using tDbGetIdFn        = int(__fastcall*)(void*, void*);
using tDbGetNameFn      = void*(__fastcall*)(void*, void*);
using tGetTimeScaleFn   = float(__fastcall*)(void*, uint32_t, void*);
using tGetTimeScale2Fn  = float(__fastcall*)(void*, uint32_t, float, void*);
using tSkinAllowFn      = bool(__fastcall*)(void*, uint64_t, void*);
using tSetInvincFn      = void(__fastcall*)(void*, bool, void*);
using tAjhnHitFn        = void(__fastcall*)(void*, void*, void*, int, void*, void*);
using tAjhnHitAdvFn     = void(__fastcall*)(void*, void*, void*, void*, bool, bool, bool, void*);
using tDecreaseHpFn     = bool(__fastcall*)(void*, void*, int, float, float, bool, bool, void*);
using tDecreaseSpFn     = bool(__fastcall*)(void*, void*, int, float, float, bool, void*);
using tVariantMapFn     = int(__fastcall*)(int, int, int, void*); // STATIC
using tElemDmgMod1Fn    = float(__fastcall*)(int, int, void*);     // STATIC
using tElemDmgMod2Fn    = float(__fastcall*)(void*, int, int, void*);
using tDciMod1Fn        = void(__fastcall*)(void*, void*, void*, void*);
using tDciMod2Fn        = void(__fastcall*)(void*, void*, void*);
using tTeleportPosFn    = void(__fastcall*)(void*, const Vec3*, float, void*, void*); // STATIC
using tSetCollisionFn   = void(__fastcall*)(void*, bool, void*); // STATIC
using tSetAIActiveFn    = void(__fastcall*)(void*, bool, int, void*); // STATIC
using tBossBeginEndFn   = bool(__fastcall*)(void*, bool, void*);
using tHadalPrepFn      = bool(__fastcall*)(void*, int, bool, int, void*, int, void*);
using tLevelEndInvFn    = bool(__fastcall*)(void*, bool, int, bool, float, bool, void*);
using tDmgSpawnFn       = void(__fastcall*)(void*, double, const Vec3*, void*, void*, void*, bool, void*);
using tPushCamStateFn   = void(__fastcall*)(void*, void*, void*);
using tShowTransFn      = void(__fastcall*)(void*, void*, void*, void*);
using tGetOptBtnFn      = void*(__fastcall*)(void*, int, void*);
using tEndDungeonFn     = void(__fastcall*)(bool, void*, void*, void*); // STATIC
using tGetArrayFn       = void*(__fastcall*)(void*, void*);
using tGetByIdFn        = void*(__fastcall*)(void*, int, void*);
using tCreateMonsterFn  = void*(__fastcall*)(void*, int, void*, int, int, void*);
using tCreateSyncFn     = void*(__fastcall*)(void*, void*, int, void*, int, int, bool, void*);
using tEbmCtorFn        = void(__fastcall*)(void*, void*, void*);
using tEbmCreateMonFn   = uint32_t(__fastcall*)(void*, uint32_t, const Vec3*, float, int, void*, void*, int, int, void*);
using tSwitchCtrlFn     = void(__fastcall*)(void*, void*, void*);
using tSwitchManualFn   = void(__fastcall*)(void*, void*, void*, void*);
using tAvatarCtorFn     = void(__fastcall*)(void*, int, int, int, void*, bool, int, int, int, int, int, bool, void*, void*);
using tGetSkillLvFn     = int(__fastcall*)(void*, int, void*);
using tSetTextFn        = void(__fastcall*)(void*, void*, void*);
using tFastAllocStrFn   = void*(__fastcall*)(int, void*);
using tSkinMgrFilterFn  = void*(__fastcall*)(void*, void*, bool, bool, void*);
using tSkinMgrChk1Fn    = bool(__fastcall*)(void*, uint32_t, uint32_t, int32_t, void*); // 3 params + mi
using tSkinMgrChk2Fn    = bool(__fastcall*)(void*, uint32_t, void*);
using tEndurSprintFn    = void(__fastcall*)(void*, void*, void*);
using tEndurConsumeFn   = void(__fastcall*)(void*, uint32_t, float, bool, bool, void*);
using tEndurFloatFn     = float(__fastcall*)(void*, void*);
using tBuffCheckGrpFn   = bool(__fastcall*)(int, void*); // STATIC: BLHPPOCMEGD::OAAKHAOBLNI
using tElemIntFn        = int(__fastcall*)(void*, void*);
using tElemApplyStaticFn= void(__fastcall*)(void*, int, int, float, int, void*); // STATIC: IBGFADKGGJE::KKMAAOOIAGI
using tElemSetFn        = void(__fastcall*)(void*, int, void*, void*);
using tLevelEndStatFn   = void*(__fastcall*)(bool, bool, float, bool, void*, void*); // STATIC
using tUidGetShownFn    = void*(__fastcall*)(void*, void*);
using tSkinStateFn      = int(__fastcall*)(void*, bool, void*);
using tRoleInitListFn   = void(__fastcall*)(void*, int, void*, int, int, bool, void*);
using tRoleBuildListFn  = void(__fastcall*)(void*, bool, void*, void*, bool, int, void*, void*, bool, void*);
using tRoleFilterItemFn = void(__fastcall*)(void*, void*, void*, void*, void*);
using tMissionLockFn    = bool(__fastcall*)(int, void*); // STATIC
using tSlotLockedFn     = bool(__fastcall*)(void*, int, void*);
using tTeamRefreshAvFn  = void(__fastcall*)(void*, void*, bool, void*);
using tMoveCtrlSet2Fn   = void(__fastcall*)(void*, const Vec3*, bool, void*);
using tTextMapGetFn     = void*(__fastcall*)(void*, void*, void*, void*);
using tAidTrigger1Fn    = void(__fastcall*)(void*, void*, float, int, float, int, int, int, int, bool, int, int, void*, void*);
using tAidTrigger2Fn    = bool(__fastcall*)(void*, int, int, int, int, int, void*);
using tAidTrigger3Fn    = void(__fastcall*)(void*, int, int, void*, int, int, int, void*);
using tAidDispatchFn    = void(__fastcall*)(void*, int, void*, void*, bool, void*);
using tAlertFilterFn    = bool(__fastcall*)(void*, void*, void*, void*, void*, void*, void*, void*);
using tSkillTrigByNmFn  = void*(__fastcall*)(void*, void*, void*);               // STATIC CHEDKKKHMBJ::IKOIBONMPKE
using tSkillTrigExecFn  = void(__fastcall*)(void*, void*, bool, uint64_t, void*); // STATIC CHEDKKKHMBJ::PEAAFHBGMOO (Nullable<int>=uint64)
using tEcsGetCompFn     = void*(__fastcall*)(void*, int, void*);
using tWorldToScreenFn  = Vec3(__fastcall*)(void*, const Vec3*, void*);

// Original function pointers
static tSetIntFn         oSetTargetFPS        = nullptr;
static tSetIntFn         oSetVSync            = nullptr;
static tSetFloatFn       oSetFOV              = nullptr;
static tPushCamStateFn   oPushCamState        = nullptr;
static tVoidMethodFn     oChatPlusUpdate      = nullptr;
static tVoidMethodFn     oMainCityUpdate      = nullptr;
static tVoidArg1Fn       oChatUpdateSkip      = nullptr;
static tVoidArg1Fn       oChatOnNodeRun       = nullptr;
static tBoolMethodFn     oGetCanAutoNext      = nullptr;
static tShowTransFn      oShowTrans           = nullptr;
static tBeHitFn          oOnBeingHit          = nullptr;
static tBeHitFn          oBeHit               = nullptr;
static tTryHitFn         oGodTryHit           = nullptr;
static tBldkHitFn        oGodBldkHit          = nullptr;
static tHitReactFn       oGodHitReact         = nullptr;
static tHitDirectFn      oGodHitDirect        = nullptr;
static tHitDirect2Fn     oGodHitDirect2       = nullptr;
static tAjhnHitFn        oAjhnApplyHit        = nullptr;
static tAjhnHitAdvFn     oAjhnApplyHitAdv     = nullptr;
static tDecreaseHpFn     oDecreaseHpNode      = nullptr;
static tDecreaseSpFn     oDecreaseSpNode      = nullptr;
static tModifyPropFn     oModifyProp          = nullptr;
static tModifyPropFn     oPropModKBF          = nullptr;
static tModifyProp4Fn    oKbfModProp4         = nullptr;
static tModifyProp4Fn    oKbfPropModMain      = nullptr;
static tModifyProp5EclFn oKbfPropModInner     = nullptr;
static tBigiafloeocFn    oCombatResolveHit    = nullptr;
static tHitInfoIntFn     oHitInfoGetElem      = nullptr;
static tHitInfoIntFn     oHitInfoGetSpecText  = nullptr;
static tDciMod1Fn        oElemDciMod1         = nullptr;
static tDciMod2Fn        oElemDciMod2         = nullptr;
static tElemDmgMod1Fn    oElemDmgMod1         = nullptr;
static tElemDmgMod2Fn    oElemDmgMod2         = nullptr;
static tSkinOwnedFn      oSkinIsOwned         = nullptr;
static tSkinOwnedObjFn   oSkinIsOwnedObj      = nullptr;
static tSkinOwnedObjFn   oSkinIsOwnedObj2     = nullptr;
static tSkinIntBoolFn    oSkinCheckUnlockInt  = nullptr;
static tSkinOwnedObjFn   oSkinCheckAvatarUnl  = nullptr;
static tSkinOwnedFn      oSkinCheckTrialOrUnl = nullptr;
static tSkinStatusObjFn  oSkinGetStatus       = nullptr;
static tSkinStatusIntFn  oSkinGetStatusInt    = nullptr;
static tVoidMethodFn     oSkinOnClickSwitch   = nullptr;
static tGetByIdFn        oSkinSwitchTo        = nullptr;
static tIntIntMethodFn   oSkinGetEq1          = nullptr;
static tIntIntMethodFn   oSkinGetEq2          = nullptr;
static void(__fastcall*  oSkinChangeSkinFn)(void*, int, void*) = nullptr;
static tSkinSendSaveFn   oSkinSendSave        = nullptr;
static tSkinEquipRpcFn   oSkinEquipProxyRpc   = nullptr;
static tVoidArg1Fn       oSkinCardRefresh1    = nullptr;
static tVoidArg1Fn       oSkinCardRefresh2    = nullptr;
static tVoidMethodFn     oSkinRefreshBtn      = nullptr;
static tSkinMgrListFn    oSkinMgrList         = nullptr;
static tSkinMgrEquipFn   oSkinMgrEquip        = nullptr;
static tSkinMgrGetCurFn  oSkinMgrGetCur       = nullptr;
static tSkinMgrGetIdFn   oSkinMgrGetId        = nullptr;
static tSkinMgrGetId2Fn  oSkinMgrGetId2       = nullptr;
static tSkinMgrChk3Fn    oSkinMgrCheck3       = nullptr;
static tBoolMethodFn     oSkinMgrCheck4       = nullptr;
static tSkinInitDataFn   oSkinInitAvatarData  = nullptr;
static tAgentCanUseFn    oAgentCanUse         = nullptr;
static tBoolArg1Fn       oAgentCheck1         = nullptr;
static tBoolArg1Fn       oAgentCheck2         = nullptr;
static tAgentCheck3Fn    oAgentCheck3         = nullptr;
static tAgentCheck3Fn    oAgentCheck4         = nullptr;
static tAgentIntFn       oAgentGetLevel       = nullptr;
static tAgentIntFn       oAgentGetStar        = nullptr;
static tAgentSkillFn     oAgentGetSkillLv     = nullptr;
static tEntityTickFn     oCombatEntityTick    = nullptr;
static tPhysMoveStatFn   oPhysMoveStat        = nullptr;
static tGetTimeScaleFn   oGetEntityTimeScale  = nullptr;
static tGetTimeScale2Fn  oGetEntityTimeScale2 = nullptr;
static tSetVector3Fn     oTransformSetPos     = nullptr;
static tSkinAllowFn      oSkinAllowEquip      = nullptr;
static tVariantMapFn     oVariantMap          = nullptr;
static tSetAIActiveFn    oSetAIActive         = nullptr;
static tVoidMethodFn     oBattleRegionUpdate  = nullptr;
static tSetVector3Fn     oFighterSetPos       = nullptr;
static tGetVec3RetFn     oGetTrackTargetPos   = nullptr;
static tSetTextFn        oSetText             = nullptr;
static tDmgSpawnFn       oDmgTextSpawn        = nullptr;
static tAvatarCtorFn     oAvatarCtor          = nullptr;
static tGetSkillLvFn     oBuddyGetSkill       = nullptr;
static tVoidMethodFn     oBehaviorUpdate      = nullptr;
static tVoidMethodFn     oBehaviorFixedUpdate = nullptr;
static tVoidArg1Fn       oBehaviorTick        = nullptr;
static tVoidArg1Fn       oBehaviorFixedTick   = nullptr;
static tVoidMethodFn     oCriVideoPlay        = nullptr;
static tBoolArg1Fn       oAgentIsUnlocked     = nullptr;
static tBoolArg1Fn       oAgentIsTrial        = nullptr;
static tBoolArg1IntFn    oSkinIsSkinGet       = nullptr;
static tGetArrayFn       oMonsterDBGetAll     = nullptr;
static tGetByIdFn        oMonsterDBGetById    = nullptr;
static tGetByIdFn        oMonsterDBGetByKey   = nullptr;
static tVoidMethodFn     oMonsterDBInit       = nullptr;
static tGetArrayFn       oMonsterCardGetAll   = nullptr;
static tGetByIdFn        oMonsterCardGetById  = nullptr;
static tGetByIdFn        oMonsterCardGetByCard= nullptr;
static tVoidMethodFn     oMonsterCardInit     = nullptr;
static tCreateSyncFn     oCreateMonsterSync   = nullptr;
static tVoidMethodFn     oCreateSyncStart     = nullptr;
static tCreateMonsterFn  oCreateMonsterNode   = nullptr;
static tVoidMethodFn     oCreateNodeStart     = nullptr;
static tEbmCtorFn        oEbmCtor             = nullptr;
static tEbmCreateMonFn   oEbmCreateMonster    = nullptr;
static tGetArrayFn       oDhefGetEbm          = nullptr;
static tVoidMethodFn     oAchndOnCreate       = nullptr;
static tGetByIdFn        oAchndGetEntity      = nullptr;
static tVoidMethodFn     oPajonOnCreate       = nullptr;
static tGetByIdFn        oPajonGetByType      = nullptr;
static tVoidMethodFn     oHackOnUpdate        = nullptr;
static tVoidMethodFn     oAirParryHit         = nullptr;
static tBossBeginEndFn   oBossBeginEnd        = nullptr;
static tGetByIdFn        oBossPrep            = nullptr;
static tHadalPrepFn      oHadalPrep           = nullptr;
static tLevelEndInvFn    oLevelEndInv         = nullptr;
static tBoolMethodFn     oRoleCollectUnowned  = nullptr;
static tBoolMethodFn     oRoleCanClick        = nullptr;
static tRoleBuildListFn  oRoleBuildList       = nullptr;
static tRoleFilterItemFn oRoleFilterItem      = nullptr;
static tMissionLockFn    oRoleCanUseRole      = nullptr;
static tIntMethodFn      oRoleTrialType       = nullptr;
static tSlotLockedFn     oLineupCheckReady     = nullptr;
static tBoolMethodFn     oLineupCheck2        = nullptr;
static tVoidArg1Fn       oLineupBeginBattle   = nullptr;
static tSlotLockedFn     oLineupSlotLocked    = nullptr;
static tTeamRefreshAvFn  oTeamEditRefreshAv   = nullptr;
static tVoidBoolFn       oLineupSetLocked     = nullptr;
static tVoidBoolFn       oLineupSetSel        = nullptr;
static tBoolMethodFn     oLineupIsSel         = nullptr;
static tVoidBool2Fn      oLineupRefreshBtn    = nullptr;
static tSkinOwnedFn      oSkinMgrIsOwned      = nullptr;
static tSkinMgrFilterFn  oSkinMgrFilter       = nullptr;
static tSkinMgrChk1Fn    oSkinMgrCheck1       = nullptr;
static tSkinMgrChk2Fn    oSkinMgrCheck2       = nullptr;
static tBoolMethodFn     oEndurIsOut          = nullptr;
static tEndurFloatFn     oEndurGetCur         = nullptr;
static tEndurSprintFn    oEndurSprint         = nullptr;
static tEndurConsumeFn   oEndurConsume        = nullptr;
static tBuffCheckGrpFn   oBuffCheckGroup      = nullptr;
static tElemIntFn        oElemFfpGet          = nullptr;
static tElemIntFn        oElemVar1Get         = nullptr;
static tElemIntFn        oElemVar2Get         = nullptr;
static tElemApplyStaticFn oElemApplyAttr      = nullptr;
static tElemIntFn        oElemAtkGet1         = nullptr;
static tElemSetFn        oElemAtkSet1         = nullptr;
static tElemIntFn        oElemChkGet1         = nullptr;
static tElemSetFn        oElemChkSet1         = nullptr;
static tBossBeginEndFn   oBattleEnd           = nullptr;
static tBoolMethodFn     oBattleIsEnd         = nullptr;
static tUidGetShownFn    oUidGetShown         = nullptr;
static tVoidMethodFn     oUidUpdateInfo       = nullptr;
static tSkinStateFn      oSkinDataGetState    = nullptr;
static tRoleInitListFn   oRoleInitList        = nullptr;
static tMissionLockFn    oRoleMissionLock     = nullptr;
static tVoidMethodFn     oUidTipsUpdate       = nullptr;
static tVoidMethodFn     oUidTipsRefresh      = nullptr;
static tVoidMethodFn     oGalgameUpdate       = nullptr;
static tVoidMethodFn     oTypeTextUpdate      = nullptr;
static tVoidArg1Fn       oSkinCtrlRefresh     = nullptr;
static tTextMapGetFn     oTextMapGet          = nullptr;
static tVoidMethodFn     oLocTextForceRefresh = nullptr;

// Cursor hooks
static tIntMethodFn      oCursorInLevel       = nullptr;
static tIntMethodFn      oCursorMonsterFant   = nullptr;
static tIntMethodFn      oCursorTriggerShoot  = nullptr;
static tIntMethodFn      oCursorCompanion     = nullptr;
static tIntMethodFn      oCursorHsrTactics    = nullptr;
static tBoolMethodFn     oRouletteCursorBase  = nullptr;
static tBoolMethodFn     oRouletteCursorCity  = nullptr;
static tSetFloatFn       oInLevelMainUpdate   = nullptr;

// Combat / Aid / Sprint / Speed / Fly / Stealth hooks
static tVoidMethodFn     oAidUpdate           = nullptr;
static tAidDispatchFn    oAidDispatch1        = nullptr;
static tAidDispatchFn    oAidDispatch2        = nullptr;
static tAidTrigger1Fn    oAidTrigger1         = nullptr;
static tAidTrigger2Fn    oAidTrigger2         = nullptr;
static tAidTrigger3Fn    oAidTrigger3         = nullptr;
static tVoidBoolFn       oBeeUpdate1          = nullptr;
static tVoidBoolFn       oBeeUpdate2          = nullptr;
static tBoolMethodFn     oAidBtnCheck         = nullptr;
static tVoidMethodFn     oAidBtnClick         = nullptr;
static tBoolArg1Fn       oSkillBtnBasePtrDown = nullptr;
static tFloatMethodFn    oSkillCdGetRem1      = nullptr;
static tFloatMethodFn    oSkillCdGetRem2      = nullptr;
static tSkinStatusObjFn  oSkillCdGetState     = nullptr;
static tIntMethodFn      oCheckSkillCdNode    = nullptr;
static tVoidMethodFn     oRootMotionAnimMove  = nullptr;
static tSetFloatFn       oPhysMoveCtrlSetSpd  = nullptr;
static tSetFloatFn       oAnimatorSetSpeed    = nullptr;
static tMoveCtrlSet2Fn   oMoveCtrlSetPosVec   = nullptr;
static tSetVector3Fn     oMoveCtrlSetPosVec1  = nullptr;
static tSetVector3Fn     oNpmSetPos           = nullptr;
static tIntMethodFn      oAlertSetOnUpdate    = nullptr;
static tIntMethodFn      oAlertHoldOnUpdate   = nullptr;
static tIntMethodFn      oAlertWriteOnUpdate  = nullptr;
static tAlertFilterFn    oAlertFilterPass     = nullptr;
static tVoidMethodFn     oHatredTickLine      = nullptr;

// Live captured game objects
static void*     g_achndSys          = nullptr;
static void*     g_pajonSys          = nullptr;
static void*     g_ebmSys            = nullptr;
static void*     g_playerFighter     = nullptr;
static void*     g_playerProps       = nullptr;
static void*     g_playerOg                = nullptr;
static void*     g_playerAnimCtrl          = nullptr;
static void*     g_playerAnimator          = nullptr;
static void*     g_playerTransform         = nullptr;
static void*     g_playerRootGO            = nullptr;
static void*     g_localAvatarEnt          = nullptr;
static void*     g_controlledMonsterEntity = nullptr;
static uint32_t  g_localAvatarId           = 0;
static void*     g_monsterDB         = nullptr;
static void*     g_monsterCardDB     = nullptr;
static void*     g_hackSys           = nullptr;
static void*     g_airCombatSys      = nullptr;
static void*     g_bossSettleSys     = nullptr;
static void*     g_hadalSettleSys    = nullptr;
static void*     g_battleCtrl        = nullptr;
static void*     g_levelEndNode      = nullptr;
static void*     g_createSyncNode    = nullptr;
static void*     g_createMonsterNode = nullptr;
static void*     g_inLevelMainCtrl   = nullptr;
static void*     g_aidBtnCtrl        = nullptr;
static void*     g_dashSkillInfo     = nullptr;
static void*     g_locText           = nullptr;
static ULONGLONG g_lastBattleTick    = 0;
static bool      g_inBattle          = false;
static Vec3      g_questPos          = { 0.f, 0.f, 0.f };
static bool      g_hasQuestPos       = false;

static SRWLOCK   g_entityLock        = SRWLOCK_INIT;
static SRWLOCK   g_espLock           = SRWLOCK_INIT;
static SRWLOCK   g_qpcLock           = SRWLOCK_INIT;

struct TrackedFighter {
    void*     ptr      = nullptr;
    void*     props    = nullptr;
    int       camp     = 0;
    ULONGLONG lastSeen = 0;
    ULONGLONG lastKill = 0;
};
static std::vector<TrackedFighter> g_trackedFighters;

struct TrackedEntity {
    void*     ent          = nullptr;
    void*     props        = nullptr;
    void*     rootGO       = nullptr;
    void*     skillComp    = nullptr;
    void*     animCtrl     = nullptr;
    void*     unityAnim    = nullptr;
    int       camp         = 0;
    int       entType      = 0;
    uint32_t  entityId     = 0;
    ULONGLONG lastSeen     = 0;
    ULONGLONG lastKill     = 0;
    bool      aiDisabled   = false;
    bool      hasFrozenPos = false;
    Vec3      frozenPos    = { 0.f, 0.f, 0.f };
};
static std::vector<TrackedEntity> g_trackedEntities;

struct EspBoxData {
    float x1, y1, x2, y2;
    float hpRatio;
    float stunRatio;
    float distMeters;
    double curHp, maxHp;
    uint32_t entityId;
};
static std::vector<EspBoxData> g_espBoxes;
static std::vector<void*>      g_trackedBees;

// ============================================================
// C2712-Safe Raw SEH POD Helpers (NEVER add C++ destructors here!)
// ============================================================
static bool SafeReadPtr(void* base, uintptr_t off, void** out) {
    if (!base || !out) return false;
    __try {
        *out = *(void**)((uintptr_t)base + off);
        return *out != nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *out = nullptr;
        return false;
    }
}

static bool SafeWritePtr(void* base, uintptr_t off, void* val) {
    if (!base) return false;
    __try {
        *(void**)((uintptr_t)base + off) = val;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static bool SafeReadInt(void* base, uintptr_t off, int* out) {
    if (!base || !out) return false;
    __try {
        *out = *(int*)((uintptr_t)base + off);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *out = 0;
        return false;
    }
}

static bool SafeWriteInt(void* base, uintptr_t off, int val) {
    if (!base) return false;
    __try {
        *(int*)((uintptr_t)base + off) = val;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static bool SafeReadFloat(void* base, uintptr_t off, float* out) {
    if (!base || !out) return false;
    __try {
        *out = *(float*)((uintptr_t)base + off);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *out = 0.0f;
        return false;
    }
}

static bool SafeWriteFloat(void* base, uintptr_t off, float val) {
    if (!base) return false;
    __try {
        *(float*)((uintptr_t)base + off) = val;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static bool SafeReadVec3(void* base, uintptr_t off, Vec3* out) {
    if (!base || !out) return false;
    __try {
        *out = *(Vec3*)((uintptr_t)base + off);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *out = { 0.f, 0.f, 0.f };
        return false;
    }
}

static bool SafeWriteVec3(void* base, uintptr_t off, Vec3 val) {
    if (!base) return false;
    __try {
        *(Vec3*)((uintptr_t)base + off) = val;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static bool SafeReadBool(void* base, uintptr_t off, bool* out) {
    if (!base || !out) return false;
    __try {
        *out = *(bool*)((uintptr_t)base + off);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *out = false;
        return false;
    }
}

static bool SafeWriteBool(void* base, uintptr_t off, bool val) {
    if (!base) return false;
    __try {
        *(bool*)((uintptr_t)base + off) = val;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static bool SafeEntityIsValid(void* ent) {
    if (!ent || (uintptr_t)ent < 0x10000) return false;
    void* vt = nullptr;
    if (!SafeReadPtr(ent, 0, &vt) || !vt) return false;
    if (g_gaBase && Offsets::RVA_Ecs_IsValid) {
        __try {
            return ((tBoolMethodFn)(g_gaBase + Offsets::RVA_Ecs_IsValid))(ent, nullptr);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return false;
        }
    }
    return true;
}

static bool TryCallActionInvoke(void* act) {
    if (!act || !g_gaBase || !Offsets::RVA_Action_Invoke) return false;
    __try {
        ((tVoidMethodFn)(g_gaBase + Offsets::RVA_Action_Invoke))(act, nullptr);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

static void* TryCallTextMapRaw(void* locText, void* keyStr) {
    if (!locText || !keyStr || !oTextMapGet) return nullptr;
    __try {
        return oTextMapGet(locText, keyStr, nullptr, nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

static void* TryCallVoidMethodRaw(void* fnAddr, void* instance) {
    if (!fnAddr || !instance) return nullptr;
    __try {
        ((tVoidMethodFn)fnAddr)(instance, nullptr);
        return (void*)1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

static void TryWriteUidTextViaVtable(void* uidTxt, void* strObj) {
    if (!uidTxt || !strObj) return;
    __try {
        void** vt = *(void***)uidTxt;
        if (!vt) return;
        auto fnSetTxt = (void(__fastcall*)(void*, void*, void*))(vt[0x350 / sizeof(void*)]);
        if (fnSetTxt) fnSetTxt(uidTxt, strObj, nullptr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

static void* TryMakeIl2CppStringRaw(const char* s, int len) {
    if (!g_gaBase || !Offsets::RVA_String_FastAlloc || !s || len < 0) return nullptr;
    __try {
        void* out = ((tFastAllocStrFn)(g_gaBase + Offsets::RVA_String_FastAlloc))(len, nullptr);
        if (out && len > 0) {
            wchar_t* dst = (wchar_t*)((uintptr_t)out + 0x14);
            for (int i = 0; i < len; ++i) dst[i] = (wchar_t)(unsigned char)s[i];
        }
        return out;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

static bool ReadCStrSEH(void* p, char* out, int maxLen) {
    if (!p || !out || maxLen <= 1) return false;
    __try {
        const char* s = (const char*)p;
        int i = 0;
        for (; i < maxLen - 1 && s[i]; ++i) out[i] = s[i];
        out[i] = '\0';
        return i > 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        out[0] = '\0';
        return false;
    }
}

// ============================================================
// Entity / Fighter / String utilities
// ============================================================
static bool IsPlayerCamp(int camp) { return camp == 5 || camp == 2 || camp == 4; }
static bool IsEnemyCamp(int camp)  { return camp == 1 || camp == 6; }

static int SafeGetFighterCamp(void* fighter) {
    if (!fighter) return 0;
    int camp = 0;
    SafeReadInt(fighter, 0xB0, &camp);
    return camp;
}

static int SafeGetEntityType(void* ent) {
    int et = 0;
    SafeReadInt(ent, 0x50, &et); // EntityType: Avatar=1, Monster=2, Robot=4, Buddy=20
    return et;
}

static int SafeGetEntityCamp(void* ent) {
    if (!ent || !g_gaBase || !Offsets::RVA_Entity_GetCamp || !SafeEntityIsValid(ent)) return 0;
    return ((tGetEntityCampFn)(g_gaBase + Offsets::RVA_Entity_GetCamp))(ent, nullptr);
}

static void* SafeGetEntityProps(void* ent) {
    if (!ent || !g_gaBase || !Offsets::RVA_Entity_GetProps || !SafeEntityIsValid(ent)) return nullptr;
    return ((tGetEntityPropsFn)(g_gaBase + Offsets::RVA_Entity_GetProps))(ent, nullptr);
}

static uint32_t SafeGetEntityId(void* ent) {
    if (!ent) return 0;
    if (g_gaBase && Offsets::RVA_Entity_GetID && SafeEntityIsValid(ent))
        return ((uint32_t(__fastcall*)(void*, void*))(g_gaBase + Offsets::RVA_Entity_GetID))(ent, nullptr);
    int id = 0;
    SafeReadInt(ent, 0x30, &id);
    return (uint32_t)id;
}

static void* SafeGetLocalAvatar() {
    void* av = nullptr;
    if (g_achndSys && SafeReadPtr(g_achndSys, 0x1E0, &av) && SafeEntityIsValid(av)) {
        g_localAvatarEnt = av;
        g_localAvatarId  = SafeGetEntityId(av);
        void* p = SafeGetEntityProps(av);
        if (p) g_playerProps = p;
        return av;
    }
    if (g_localAvatarEnt && SafeEntityIsValid(g_localAvatarEnt) && SafeGetEntityType(g_localAvatarEnt) == 1)
        return g_localAvatarEnt;
    return nullptr;
}

static bool IsPlayerEntity(void* ent) {
    if (!ent) return false;
    void* me = SafeGetLocalAvatar();
    if (me != nullptr && ent == me) return true;
    return SafeGetEntityType(ent) == 1 /*Avatar*/;
}

static bool IsEnemyEntity(void* ent) {
    if (!ent) return false;
    void* me = SafeGetLocalAvatar();
    if (me != nullptr && ent == me) return false;
    int et = SafeGetEntityType(ent);
    if (et == 1 /*Avatar*/ || et == 20 /*Buddy*/) return false;
    if (et == 2 /*Monster*/ || et == 4 /*Robot*/) return true;
    int camp = SafeGetEntityCamp(ent);
    return (camp == 1 || camp == 6);
}

static std::string GetObjClassName(void* obj) {
    void* klass = nullptr;
    if (!SafeReadPtr(obj, 0x0, &klass) || !klass) return "";
    void* namePtr = nullptr;
    if (!SafeReadPtr(klass, 0x50, &namePtr) || !namePtr) return "";
    char buf[96] = {};
    if (!ReadCStrSEH(namePtr, buf, sizeof(buf))) return "";
    return std::string(buf);
}

static void FindEntityComponents(void* ent, void** outSkillComp, void** outAnimCtrl, void** outOgComp) {
    if (outSkillComp) *outSkillComp = nullptr;
    if (outAnimCtrl)  *outAnimCtrl  = nullptr;
    if (outOgComp)    *outOgComp    = nullptr;
    if (!ent || !SafeEntityIsValid(ent)) return;
    void* compList = nullptr;
    if (!SafeReadPtr(ent, 0x10, &compList) || !compList) return;
    void* items = nullptr;
    int count = 0;
    if (!SafeReadPtr(compList, 0x10, &items) || !SafeReadInt(compList, 0x18, &count)) return;
    if (!items || count <= 0 || count > 128) return;

    for (int i = 0; i < count; ++i) {
        void* comp = nullptr;
        if (!SafeReadPtr(items, 0x20 + (size_t)i * sizeof(void*), &comp) || !comp) continue;
        std::string cname = GetObjClassName(comp);
        if (outSkillComp && cname == "CDAJIJIPMLM") *outSkillComp = comp;
        else if (outAnimCtrl && cname == "DKDEPLEBEDP") *outAnimCtrl = comp;
        else if (outOgComp && cname == "OGINGNBBIHJ") *outOgComp = comp;
    }
}

static void TrackEntity(void* ent) {
    if (!ent || !SafeEntityIsValid(ent)) return;
    int et = SafeGetEntityType(ent);
    if (et != 1 && et != 2 && et != 20 && et != 4) return;
    int camp = (et == 1) ? 2 : SafeGetEntityCamp(ent);
    if (et == 2 && camp == 2) camp = 1;
    void* props = SafeGetEntityProps(ent);
    uint32_t eid = SafeGetEntityId(ent);
    void* rootGO = nullptr;
    SafeReadPtr(ent, 0x48, &rootGO);

    void* skillC = nullptr;
    void* animC  = nullptr;
    void* ogC    = nullptr;
    FindEntityComponents(ent, &skillC, &animC, (et == 1) ? &ogC : nullptr);
    void* unityAnim = nullptr;
    if (animC) SafeReadPtr(animC, 0x228, &unityAnim);

    if (et == 1 /*Avatar*/) {
        g_localAvatarEnt = ent;
        g_localAvatarId  = eid;
        if (rootGO)    g_playerRootGO   = rootGO;
        if (props)     g_playerProps    = props;
        if (animC)     g_playerAnimCtrl = animC;
        if (unityAnim) g_playerAnimator = unityAnim;
        if (ogC)       g_playerOg       = ogC;
    }

    ULONGLONG now = GetTickCount64();
    AcquireSRWLockExclusive(&g_entityLock);
    for (auto& te : g_trackedEntities) {
        if (te.ent == ent) {
            te.camp     = camp;
            te.entType  = et;
            te.entityId = eid;
            if (props)     te.props     = props;
            if (rootGO)    te.rootGO    = rootGO;
            if (skillC)    te.skillComp = skillC;
            if (animC)     te.animCtrl  = animC;
            if (unityAnim) te.unityAnim = unityAnim;
            te.lastSeen = now;
            ReleaseSRWLockExclusive(&g_entityLock);
            return;
        }
    }
    if (g_trackedEntities.size() < 256) {
        TrackedEntity ne;
        ne.ent       = ent;
        ne.props     = props;
        ne.rootGO    = rootGO;
        ne.skillComp = skillC;
        ne.animCtrl  = animC;
        ne.unityAnim = unityAnim;
        ne.camp      = camp;
        ne.entType   = et;
        ne.entityId  = eid;
        ne.lastSeen  = now;
        g_trackedEntities.push_back(ne);
    }
    ReleaseSRWLockExclusive(&g_entityLock);
}

static void TrackFighter(void* self, int camp) {
    if (!self) return;
    void* props = nullptr;
    SafeReadPtr(self, 0x50, &props);
    if (camp == 5 /*TeamMember*/ || camp == 4 /*TeamKind*/) {
        g_playerFighter = self;
        if (props) g_playerProps = props;
    }
    ULONGLONG now = GetTickCount64();
    AcquireSRWLockExclusive(&g_entityLock);
    for (auto& tf : g_trackedFighters) {
        if (tf.ptr == self) {
            tf.camp     = camp;
            tf.props    = props;
            tf.lastSeen = now;
            ReleaseSRWLockExclusive(&g_entityLock);
            return;
        }
    }
    if (g_trackedFighters.size() < 256)
        g_trackedFighters.push_back({ self, props, camp, now, 0 });
    ReleaseSRWLockExclusive(&g_entityLock);
}

static bool IsPlayerPropsPtr(void* propsPtr) {
    if (!propsPtr) return false;
    void* me = SafeGetLocalAvatar();
    void* myProps = me ? SafeGetEntityProps(me) : g_playerProps;
    return (myProps != nullptr && propsPtr == myProps);
}

static bool IsPlayerSideFighter(void* self, int camp) {
    if (!self) return false;
    if (self == g_playerFighter) return true;
    void* props = nullptr;
    SafeReadPtr(self, 0x50, &props);
    if (props && props == g_playerProps) return true;
    if (g_playerProps && props && g_localAvatarEnt && SafeGetEntityProps(g_localAvatarEnt) == props) return true;
    return IsPlayerCamp(camp);
}

static std::string ReadIl2CppString(void* strObj) {
    if (!strObj) return "";
    int len = 0;
    if (!SafeReadInt(strObj, 0x10, &len) || len <= 0 || len >= 256) return "";
    wchar_t wbuf[256] = {};
    memcpy(wbuf, (void*)((uintptr_t)strObj + 0x14), (size_t)len * sizeof(wchar_t));
    char cbuf[512] = {};
    WideCharToMultiByte(CP_UTF8, 0, wbuf, len, cbuf, sizeof(cbuf) - 1, nullptr, nullptr);
    return std::string(cbuf);
}

static std::string SafeResolveTextMap(void* strObj) {
    if (!strObj) return "";
    std::string raw = ReadIl2CppString(strObj);
    if (raw.empty()) return "";
    if (g_locText && oTextMapGet) {
        void* localized = TryCallTextMapRaw(g_locText, strObj);
        std::string locStr = ReadIl2CppString(localized);
        if (!locStr.empty() && locStr.find("???") == std::string::npos)
            return locStr;
    }
    return raw;
}

static void* MakeIl2CppString(const char* ascii) {
    if (!ascii) return nullptr;
    return TryMakeIl2CppStringRaw(ascii, (int)strlen(ascii));
}

static void SendGameKey(WORD vk) {
    if (vk == VK_LBUTTON) {
        mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
        mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
        return;
    }
    if (vk == VK_RBUTTON) {
        mouse_event(MOUSEEVENTF_RIGHTDOWN, 0, 0, 0, 0);
        mouse_event(MOUSEEVENTF_RIGHTUP, 0, 0, 0, 0);
        return;
    }
    INPUT inp[2] = {};
    UINT sc = MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    inp[0].type = INPUT_KEYBOARD;
    inp[0].ki.wVk = vk;
    inp[0].ki.wScan = (WORD)sc;
    inp[0].ki.dwFlags = sc ? KEYEVENTF_SCANCODE : 0;
    inp[1] = inp[0];
    inp[1].ki.dwFlags = (sc ? KEYEVENTF_SCANCODE : 0) | KEYEVENTF_KEYUP;
    SendInput(2, inp, sizeof(INPUT));
}

// ============================================================
// SPEEDHACK — CE-style QueryPerformanceCounter + GetTickCount64
// ============================================================
using tQPC   = BOOL(WINAPI*)(LARGE_INTEGER*);
using tGTC64 = ULONGLONG(WINAPI*)();

static tQPC   oQPC   = nullptr;
static tGTC64 oGTC64 = nullptr;

static LONGLONG  g_qpcFake = 0;
static ULONGLONG g_gtcFake = 0;
static LONGLONG  g_qpcPrev = 0;
static ULONGLONG g_gtcPrev = 0;

static BOOL WINAPI hkQPC(LARGE_INTEGER* out) {
    BOOL r = oQPC(out);
    if (r && out) {
        AcquireSRWLockExclusive(&g_qpcLock);
        LONGLONG real = out->QuadPart;
        if (g_qpcPrev == 0) { g_qpcPrev = real; g_qpcFake = real; }
        LONGLONG delta = real - g_qpcPrev;
        if (delta > 0) {
            g_qpcPrev = real;
            double spd = g_cfg.game_speed_en ? (double)g_cfg.game_speed : 1.0;
            g_qpcFake += (LONGLONG)((double)delta * spd);
        }
        out->QuadPart = g_qpcFake;
        ReleaseSRWLockExclusive(&g_qpcLock);
    }
    return r;
}

static ULONGLONG WINAPI hkGTC64() {
    ULONGLONG real = oGTC64();
    AcquireSRWLockExclusive(&g_qpcLock);
    if (g_gtcPrev == 0) { g_gtcPrev = real; g_gtcFake = real; }
    if (real > g_gtcPrev) {
        ULONGLONG delta = real - g_gtcPrev;
        g_gtcPrev = real;
        double spd = g_cfg.game_speed_en ? (double)g_cfg.game_speed : 1.0;
        g_gtcFake += (ULONGLONG)((double)delta * spd);
    }
    ULONGLONG ret = g_gtcFake;
    ReleaseSRWLockExclusive(&g_qpcLock);
    return ret;
}

// ============================================================
// Hotkey polling for ALL features + menu + Dex Explorer
// ============================================================
static bool g_imguiInit = false;

static void PollHotkeys() {
    bool typing = g_imguiInit && (ImGui::GetIO().WantTextInput || Menu::IsCapturingHotkey());

    // Master Menu open/close hotkey (always works unless currently binding a key)
    {
        auto& hk = g_cfg.menu_hk;
        int vk = hk.vk ? hk.vk : VK_INSERT;
        if (!Menu::IsCapturingHotkey()) {
            bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
            if (down && !hk.was_down) {
                g_cfg.show_menu = !g_cfg.show_menu;
                DexExplorer::Log(DexExplorer::LogLevel::Info, "Menu %s", g_cfg.show_menu ? "Opened" : "Closed");
            }
            hk.was_down = down;
        }
    }

    // Player
    g_cfg.hk_god_mode.ApplyState(g_cfg.god_mode, typing);
    g_cfg.hk_invisible.ApplyState(g_cfg.invisible, typing);
    g_cfg.hk_auto_parry.ApplyState(g_cfg.auto_parry, typing);
    g_cfg.hk_auto_dodge.ApplyState(g_cfg.auto_dodge, typing);
    g_cfg.hk_unhittable.ApplyState(g_cfg.unhittable, typing);
    g_cfg.hk_multi_hit.ApplyState(g_cfg.multi_hit, typing);
    g_cfg.hk_no_sprint_cd.ApplyState(g_cfg.no_sprint_cd, typing);
    g_cfg.hk_no_skill_cd.ApplyState(g_cfg.no_skill_cd, typing);
    g_cfg.hk_infinite_assist.ApplyState(g_cfg.infinite_assist, typing);
    g_cfg.hk_player_speed.ApplyState(g_cfg.player_speed_en, typing);
    g_cfg.hk_element_changer.ApplyState(g_cfg.element_changer, typing);
    g_cfg.noclip_hotkey.ApplyState(g_cfg.noclip, typing);
    g_cfg.noclip_alt_hk.ApplyState(g_cfg.noclip_use_alt, typing);
    g_cfg.hk_force_lv60.ApplyState(g_cfg.force_lv60_passive6, typing);
    g_cfg.hk_force_talent6.ApplyState(g_cfg.force_talent6, typing);
    g_cfg.hk_force_skill12.ApplyState(g_cfg.force_skill_lv12, typing);
    g_cfg.hk_unlock_agents.ApplyState(g_cfg.unlock_all_agents, typing);
    g_cfg.hk_unlock_skins.ApplyState(g_cfg.unlock_all_skins, typing);
    g_cfg.hk_dmg_mult.ApplyState(g_cfg.dmg_mult_enabled, typing);
    g_cfg.hk_one_shot.ApplyState(g_cfg.one_shot_kill, typing);
    g_cfg.hk_always_crit.ApplyState(g_cfg.always_crit, typing);
    g_cfg.hk_fast_anomaly.ApplyState(g_cfg.fast_anomaly, typing);
    g_cfg.hk_instant_sp.ApplyState(g_cfg.instant_sp, typing);
    g_cfg.hk_instant_ult.ApplyState(g_cfg.instant_ult, typing);
    g_cfg.hk_always_stun.ApplyState(g_cfg.always_stun, typing);

    // World
    g_cfg.hk_game_speed.ApplyState(g_cfg.game_speed_en, typing);
    g_cfg.hk_fps_unlock.ApplyState(g_cfg.fps_unlock, typing);
    g_cfg.hk_dumb_enemies.ApplyState(g_cfg.dumb_enemies, typing);
    g_cfg.hk_freeze_enemies.ApplyState(g_cfg.freeze_enemies, typing);
    g_cfg.hk_enemies_fight.ApplyState(g_cfg.enemies_fight_each_other, typing);
    g_cfg.hk_mob_vacuum.ApplyState(g_cfg.mob_vacuum, typing);
    g_cfg.hk_kill_aura.ApplyState(g_cfg.kill_aura, typing);
    g_cfg.hk_auto_dialogues.ApplyState(g_cfg.auto_dialogues, typing);
    g_cfg.hk_auto_skip.ApplyState(g_cfg.auto_skip, typing);
    if (g_cfg.instant_win_hk.PollEdge(typing))
        g_cfg.instant_win_trig = true;

    // Visuals
    g_cfg.hk_fov_changer.ApplyState(g_cfg.fov_changer, typing);
    g_cfg.hk_uid_changer.ApplyState(g_cfg.uid_changer, typing);
    g_cfg.hk_enemy_esp.ApplyState(g_cfg.enemy_esp, typing);

    // Fun & Seton Explorer
    if (g_cfg.tpq_enabled && g_cfg.tpq_hotkey.vk != 0 && !typing) {
        if (g_cfg.tpq_hotkey.hold_mode)
            g_cfg.tpq_hotkey.state = (GetAsyncKeyState(g_cfg.tpq_hotkey.vk) & 0x8000) != 0;
        else if (g_cfg.tpq_hotkey.PollEdge(typing))
            g_cfg.tpq_hotkey.state = !g_cfg.tpq_hotkey.state;
    }
    if (g_cfg.hk_fun_return_player.PollEdge(typing))
        g_cfg.fun_return_player_trig = true;
    for (int i = 0; i < 12; ++i) {
        if (g_cfg.fun_attack_hks[i].PollEdge(typing)) {
            g_cfg.fun_trigger_attack_idx = i;
            g_cfg.fun_trigger_attack     = true;
        }
    }
    g_cfg.hk_dex_explorer.ApplyState(g_cfg.show_dex_explorer, typing);
}

// ============================================================
// Thread-safe tracked entity lookup helpers (pure POD reads)
// ============================================================
static bool IsTrackedEnemyId(uint32_t entityId) {
    if (entityId == 0 || entityId == g_localAvatarId) return false;
    AcquireSRWLockShared(&g_entityLock);
    bool found = false;
    for (const auto& te : g_trackedEntities) {
        if (te.entityId == entityId && (te.entType == 2 || te.entType == 4)) {
            found = true;
            break;
        }
    }
    ReleaseSRWLockShared(&g_entityLock);
    return found;
}

static bool IsTrackedEnemyAnimCtrl(void* animCtrl) {
    if (!animCtrl || animCtrl == g_playerAnimCtrl) return false;
    AcquireSRWLockShared(&g_entityLock);
    bool found = false;
    for (const auto& te : g_trackedEntities) {
        if (te.animCtrl == animCtrl && (te.entType == 2 || te.entType == 4)) {
            found = true;
            break;
        }
    }
    ReleaseSRWLockShared(&g_entityLock);
    return found;
}

static bool IsTrackedEnemyUnityAnim(void* unityAnim) {
    if (!unityAnim || unityAnim == g_playerAnimator) return false;
    AcquireSRWLockShared(&g_entityLock);
    bool found = false;
    for (const auto& te : g_trackedEntities) {
        if (te.unityAnim == unityAnim && (te.entType == 2 || te.entType == 4)) {
            found = true;
            break;
        }
    }
    ReleaseSRWLockShared(&g_entityLock);
    return found;
}

static bool IsEnemyBehaviorTree(void* bTree) {
    if (!bTree || !g_gaBase || !Offsets::RVA_Component_GetGameObject) return false;
    void* bhv = nullptr;
    if (!SafeReadPtr(bTree, 0x18, &bhv) || !bhv) return false;
    void* go = ((tGetTransformFn)(g_gaBase + Offsets::RVA_Component_GetGameObject))(bhv, nullptr);
    if (!go) return false;
    if (g_playerRootGO && go == g_playerRootGO) return false;

    AcquireSRWLockShared(&g_entityLock);
    bool isEnemy = false;
    for (const auto& te : g_trackedEntities) {
        if ((te.entType == 2 || te.entType == 4) && te.rootGO == go) {
            isEnemy = true;
            break;
        }
    }
    ReleaseSRWLockShared(&g_entityLock);
    return isEnemy;
}

// ============================================================
// FLY / NOCLIP & REAL SPEED CHANGER
// ============================================================
static void* g_noclipDisabledGO     = nullptr;
static bool  s_flyWasActive         = false;
static bool  s_flyHasPos            = false;
static Vec3  s_flyPos               = { 0.f, 0.f, 0.f };
static ULONGLONG s_flyLastStepTick  = 0;
static thread_local bool t_inOurFlyWrite = false;

static void GetCameraBasis(Vec3& outFwd, Vec3& outRight) {
    outFwd   = { 0.f, 0.f, 1.f };
    outRight = { 1.f, 0.f, 0.f };
    if (!g_gaBase || Offsets::RVA_Camera_GetMain == 0 || Offsets::RVA_Component_GetTransform == 0)
        return;

    auto fnGetMain = (tGetMainCamFn)(g_gaBase + Offsets::RVA_Camera_GetMain);
    void* cam = fnGetMain(nullptr);
    if (!cam) return;

    auto fnGetTf = (tGetTransformFn)(g_gaBase + Offsets::RVA_Component_GetTransform);
    void* camTf = fnGetTf(cam, nullptr);
    if (!camTf) return;

    if (Offsets::RVA_Transform_GetForward)
        outFwd = ((tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetForward))(camTf, nullptr);
    if (Offsets::RVA_Transform_GetRight)
        outRight = ((tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetRight))(camTf, nullptr);
}

static void UpdatePlayerTransform() {
    static void* s_lastAvatar = nullptr;
    void* avatarEntity = SafeGetLocalAvatar();
    if (!avatarEntity) return;

    g_localAvatarEnt = avatarEntity;
    g_localAvatarId  = SafeGetEntityId(avatarEntity);
    void* tf = nullptr;
    void* go = nullptr;
    if (SafeReadPtr(avatarEntity, 0x40, &tf) && tf) g_playerTransform = tf;
    if (SafeReadPtr(avatarEntity, 0x48, &go) && go) g_playerRootGO    = go;
    void* props = SafeGetEntityProps(avatarEntity);
    if (props) g_playerProps = props;

    if (avatarEntity != s_lastAvatar || !g_playerAnimCtrl || !g_playerOg) {
        s_lastAvatar = avatarEntity;
        void* sk = nullptr;
        void* ac = nullptr;
        void* og = nullptr;
        FindEntityComponents(avatarEntity, &sk, &ac, &og);
        if (ac) {
            g_playerAnimCtrl = ac;
            void* ua = nullptr;
            if (SafeReadPtr(ac, 0x228, &ua) && ua) g_playerAnimator = ua;
        }
        if (og) g_playerOg = og;
    }
}

static void SyncNoclipColliderState() {
    if (!g_gaBase || !Offsets::RVA_Fly_SetCollision) return;
    auto fnSetCol = (tSetCollisionFn)(g_gaBase + Offsets::RVA_Fly_SetCollision);
    if (g_cfg.noclip) {
        if (g_playerRootGO && g_noclipDisabledGO != g_playerRootGO) {
            if (g_noclipDisabledGO) fnSetCol(g_noclipDisabledGO, true, nullptr);
            fnSetCol(g_playerRootGO, false, nullptr);
            g_noclipDisabledGO = g_playerRootGO;
        }
    } else if (g_noclipDisabledGO) {
        fnSetCol(g_noclipDisabledGO, true, nullptr);
        g_noclipDisabledGO = nullptr;
    }
}

static void __fastcall hkTransformSetPos(void* tf, const Vec3* pos, void* mi) {
    if (g_cfg.noclip && tf && tf == g_playerTransform && !t_inOurFlyWrite && s_flyHasPos)
        return;
    oTransformSetPos(tf, pos, mi);
}

static void __fastcall hkMoveCtrlSetPosVec(void* self, const Vec3* pos, bool b, void* mi) {
    if (self && !t_inOurFlyWrite) {
        void* tf = nullptr;
        if (SafeReadPtr(self, 0x58, &tf) && tf) {
            if (g_cfg.noclip && tf == g_playerTransform && s_flyHasPos) return;
            if (g_cfg.freeze_enemies && tf != g_playerTransform) {
                AcquireSRWLockShared(&g_entityLock);
                bool freeze = false;
                for (const auto& te : g_trackedEntities) {
                    void* mTf = nullptr;
                    if ((te.entType == 2 || te.entType == 4) && te.hasFrozenPos &&
                        SafeReadPtr(te.ent, 0x40, &mTf) && mTf == tf) {
                        freeze = true;
                        break;
                    }
                }
                ReleaseSRWLockShared(&g_entityLock);
                if (freeze) return;
            }
        }
    }
    oMoveCtrlSetPosVec(self, pos, b, mi);
}

static void __fastcall hkMoveCtrlSetPosVec1(void* self, const Vec3* pos, void* mi) {
    if (self && !t_inOurFlyWrite) {
        void* tf = nullptr;
        if (SafeReadPtr(self, 0x58, &tf) && tf) {
            if (g_cfg.noclip && tf == g_playerTransform && s_flyHasPos) return;
        }
    }
    oMoveCtrlSetPosVec1(self, pos, mi);
}

static void __fastcall hkNpmSetPos(void* self, const Vec3* pos, void* mi) {
    if (self && !t_inOurFlyWrite) {
        void* tf = nullptr;
        for (uintptr_t off = 0x10; off <= 0x70; off += 8) {
            if (!SafeReadPtr(self, off, &tf) || !tf) continue;
            if (g_cfg.noclip && s_flyHasPos && (tf == g_localAvatarEnt || tf == g_playerTransform))
                return;
            if (g_cfg.freeze_enemies && tf != g_localAvatarEnt && tf != g_playerTransform && IsEnemyEntity(tf))
                return;
        }
    }
    oNpmSetPos(self, pos, mi);
}

static void __fastcall hkRootMotionAnimMove(void* self, void* mi) {
    if (self && g_cfg.noclip) {
        void* owner = nullptr;
        if (SafeReadPtr(self, 0x18, &owner) && IsPlayerEntity(owner))
            return;
    }
    oRootMotionAnimMove(self, mi);
}

static float __fastcall hkGetEntityTimeScale(void* self, uint32_t entityId, void* mi) {
    float base = oGetEntityTimeScale(self, entityId, mi);
    if (g_cfg.noclip && g_localAvatarId != 0 && entityId == g_localAvatarId)
        return 0.0f;
    if (g_cfg.player_speed_en && g_localAvatarId != 0 && entityId == g_localAvatarId)
        return (base > 0.01f ? base : 1.0f) * g_cfg.player_speed;
    if (g_cfg.freeze_enemies && IsTrackedEnemyId(entityId))
        return 0.0f;
    return base;
}

static float __fastcall hkGetEntityTimeScale2(void* self, uint32_t entityId, float dt, void* mi) {
    float base = oGetEntityTimeScale2(self, entityId, dt, mi);
    if (g_cfg.noclip && g_localAvatarId != 0 && entityId == g_localAvatarId)
        return 0.0f;
    if (g_cfg.player_speed_en && g_localAvatarId != 0 && entityId == g_localAvatarId)
        return (base > 0.01f ? base : 1.0f) * g_cfg.player_speed;
    if (g_cfg.freeze_enemies && IsTrackedEnemyId(entityId))
        return 0.0f;
    return base;
}

static void __fastcall hkPhysMoveCtrlSetSpeed(void* self, float spd, void* mi) {
    if (self) {
        if (g_cfg.freeze_enemies && IsTrackedEnemyAnimCtrl(self))
            spd = 0.0f;
        else if (g_cfg.player_speed_en && !g_cfg.noclip && g_playerAnimCtrl && self == g_playerAnimCtrl)
            spd *= g_cfg.player_speed;
    }
    oPhysMoveCtrlSetSpd(self, spd, mi);
}

static void __fastcall hkAnimatorSetSpeed(void* self, float spd, void* mi) {
    if (self) {
        if (g_cfg.freeze_enemies && IsTrackedEnemyUnityAnim(self))
            spd = 0.0f;
        else if (g_cfg.player_speed_en && !g_cfg.noclip && g_playerAnimator && self == g_playerAnimator)
            spd *= g_cfg.player_speed;
    }
    oAnimatorSetSpeed(self, spd, mi);
}

static void UpdateFlyPosition(void* targetTf) {
    if (!g_gaBase || !targetTf ||
        Offsets::RVA_Transform_GetPosition == 0 || Offsets::RVA_Transform_SetPosition == 0)
        return;

    auto fnGet = (tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition);
    auto fnSet = oTransformSetPos ? oTransformSetPos : (tSetVector3Fn)(g_gaBase + Offsets::RVA_Transform_SetPosition);

    if (!s_flyWasActive || !s_flyHasPos) {
        s_flyPos          = fnGet(targetTf, nullptr);
        s_flyHasPos       = true;
        s_flyWasActive    = true;
        s_flyLastStepTick = GetTickCount64();
    }

    ULONGLONG now = GetTickCount64();
    if (now - s_flyLastStepTick >= 8) {
        float dt = (float)(now - s_flyLastStepTick) / 1000.0f;
        if (dt > 0.05f) dt = 0.016f;
        s_flyLastStepTick = now;

        float speed = g_cfg.noclip_use_alt ? g_cfg.noclip_alt_speed : g_cfg.noclip_speed;
        float step  = speed * dt;

        bool typing = g_imguiInit && (ImGui::GetIO().WantTextInput || Menu::IsCapturingHotkey());
        if (!typing) {
            Vec3 fwd{}, right{};
            GetCameraBasis(fwd, right);

            float rLen = sqrtf(right.x * right.x + right.z * right.z);
            Vec3 rightNorm = (rLen > 0.001f) ? Vec3{ right.x / rLen, 0.f, right.z / rLen } : right;

            bool kW    = (GetAsyncKeyState('W') & 0x8000) != 0;
            bool kS    = (GetAsyncKeyState('S') & 0x8000) != 0;
            bool kA    = (GetAsyncKeyState('A') & 0x8000) != 0;
            bool kD    = (GetAsyncKeyState('D') & 0x8000) != 0;
            bool kUp   = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
            bool kDown = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0 ||
                         (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0 ||
                         (GetAsyncKeyState('C') & 0x8000) != 0;

            if (kW)    { s_flyPos.x += fwd.x * step;       s_flyPos.y += fwd.y * step;       s_flyPos.z += fwd.z * step; }
            if (kS)    { s_flyPos.x -= fwd.x * step;       s_flyPos.y -= fwd.y * step;       s_flyPos.z -= fwd.z * step; }
            if (kD)    { s_flyPos.x += rightNorm.x * step; s_flyPos.z += rightNorm.z * step; }
            if (kA)    { s_flyPos.x -= rightNorm.x * step; s_flyPos.z -= rightNorm.z * step; }
            if (kUp)   { s_flyPos.y += step; }
            if (kDown) { s_flyPos.y -= step; }
        }
    }

    t_inOurFlyWrite = true;
    fnSet(targetTf, &s_flyPos, nullptr);
    if (g_playerFighter && oFighterSetPos)
        oFighterSetPos(g_playerFighter, &s_flyPos, nullptr);
    t_inOurFlyWrite = false;
}

static void ApplyFly() {
    if (!g_gaBase) return;
    SyncNoclipColliderState();

    if (!g_cfg.noclip) {
        s_flyWasActive = false;
        s_flyHasPos    = false;
        return;
    }
    if (!g_playerTransform) return;
    UpdateFlyPosition(g_playerTransform);
}

static bool IsPlayerPhysicsState(void* ngj) {
    if (!ngj) return false;
    void* me = SafeGetLocalAvatar();
    uint32_t myId = g_localAvatarId;
    if (!me && myId == 0) return false;
    for (uintptr_t off = 0x40; off <= 0x68; off += 8) {
        void* p = nullptr;
        if (SafeReadPtr(ngj, off, &p) && me && p == me) return true;
    }
    if (myId != 0) {
        for (uintptr_t off = 0x40; off <= 0x6C; off += 4) {
            int val = 0;
            if (SafeReadInt(ngj, off, &val) && (uint32_t)val == myId) return true;
        }
    }
    return false;
}

static bool HandleNgjPhysics(void* ngj, float& dt) {
    if (!ngj) return false;
    if (!IsPlayerPhysicsState(ngj)) {
        if (g_cfg.freeze_enemies) {
            SafeWriteFloat(ngj, 0xC8, 0.0f);
            SafeWriteVec3(ngj, 0xB8, { 0.f, 0.f, 0.f });
            dt = 0.0f;
            return true;
        }
        return false;
    }

    if (g_cfg.noclip) {
        SafeWriteFloat(ngj, 0xC8, 0.0f);
        SafeWriteVec3(ngj, 0xB8, { 0.f, 0.f, 0.f });
        void* tf = nullptr;
        if (SafeReadPtr(ngj, 0x58, &tf)) {
            g_playerTransform = tf;
            UpdateFlyPosition(tf);
        }
        dt = 0.0f;
        return true;
    }
    if (g_cfg.player_speed_en) {
        dt *= g_cfg.player_speed;
    }
    return false;
}

static void __fastcall hkPhysMoveStat(float dt, void* lak, void* gmg, void* ngj, void* mi) {
    HandleNgjPhysics(ngj, dt);
    oPhysMoveStat(dt, lak, gmg, ngj, mi);
}

static void ApplyPlayerSpeed() {
    static Vec3  s_prevPos = { 0.f, 0.f, 0.f };
    static bool  s_hasPrev = false;
    static void* s_prevTf  = nullptr;

    static bool s_wasSpeed = false;
    if (!g_gaBase || !g_cfg.player_speed_en || g_cfg.noclip ||
        Offsets::RVA_Transform_GetPosition == 0 || Offsets::RVA_Transform_SetPosition == 0) {
        if (s_wasSpeed) {
            s_wasSpeed = false;
            if (g_playerAnimCtrl && oPhysMoveCtrlSetSpd) oPhysMoveCtrlSetSpd(g_playerAnimCtrl, 1.0f, nullptr);
            if (g_playerAnimator && oAnimatorSetSpeed)  oAnimatorSetSpeed(g_playerAnimator, 1.0f, nullptr);
        }
        s_hasPrev = false;
        return;
    }
    s_wasSpeed = true;
    if (!g_playerTransform) { s_hasPrev = false; return; }

    auto fnGet = (tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition);
    auto fnSet = oTransformSetPos ? oTransformSetPos : (tSetVector3Fn)(g_gaBase + Offsets::RVA_Transform_SetPosition);
    Vec3 cur = fnGet(g_playerTransform, nullptr);

    if (!s_hasPrev || s_prevTf != g_playerTransform) {
        s_prevPos = cur;
        s_prevTf  = g_playerTransform;
        s_hasPrev = true;
        return;
    }

    float dx = cur.x - s_prevPos.x;
    float dz = cur.z - s_prevPos.z;
    float distSq = dx * dx + dz * dz;
    float maxDeltaSq = (g_cfg.player_speed > 5.0f) ? 36.0f : 4.0f;
    if (distSq > 0.00001f && distSq < maxDeltaSq) {
        float extra = g_cfg.player_speed - 1.0f;
        cur.x += dx * extra;
        cur.z += dz * extra;
        t_inOurFlyWrite = true;
        fnSet(g_playerTransform, &cur, nullptr);
        t_inOurFlyWrite = false;
    }
    s_prevPos = cur;
}

// ============================================================
// Teleport-to-Quest
// ============================================================
static Vec3 __fastcall hkGetTrackTargetPos(void* self, void* mi) {
    Vec3 pos = oGetTrackTargetPos(self, mi);
    if (pos.x != 0.f || pos.y != 0.f || pos.z != 0.f) {
        g_questPos = pos;
        g_hasQuestPos = true;
    }
    return pos;
}

static void ApplyTeleportToQuest() {
    if (!g_cfg.tpq_enabled || !g_hasQuestPos) return;
    if (!g_cfg.tpq_hotkey.IsActive()) return;
    if (!g_gaBase || Offsets::RVA_Transform_SetPosition == 0) return;
    if (!g_playerTransform) return;
    auto fnSet = oTransformSetPos ? oTransformSetPos : (tSetVector3Fn)(g_gaBase + Offsets::RVA_Transform_SetPosition);
    t_inOurFlyWrite = true;
    fnSet(g_playerTransform, &g_questPos, nullptr);
    t_inOurFlyWrite = false;
    s_flyPos = g_questPos;
    if (!g_cfg.tpq_hotkey.hold_mode) g_cfg.tpq_hotkey.state = false;
}

// ============================================================
// System Captures, Live Battlefield Enumeration & Monster Catalog
// ============================================================
static void* __fastcall hkTextMapGet(void* self, void* key, void* args, void* mi) {
    if (self && !g_locText) g_locText = self;
    return oTextMapGet(self, key, args, mi);
}

static void __fastcall hkLocTextForceRefresh(void* self, void* mi) {
    if (self && !g_locText) g_locText = self;
    oLocTextForceRefresh(self, mi);
}

static void __fastcall hkAchndOnCreate(void* self, void* mi) {
    if (self) g_achndSys = self;
    oAchndOnCreate(self, mi);
}

static void* __fastcall hkAchndGetEntity(void* self, int id, void* mi) {
    if (self) g_achndSys = self;
    void* r = oAchndGetEntity(self, id, mi);
    if (r) TrackEntity(r);
    return r;
}

static void __fastcall hkPajonOnCreate(void* self, void* mi) {
    if (self) g_pajonSys = self;
    oPajonOnCreate(self, mi);
}

static void __fastcall hkEbmCtor(void* self, void* dhef, void* mi) {
    if (self) g_ebmSys = self;
    oEbmCtor(self, dhef, mi);
}

static uint32_t __fastcall hkEbmCreateMonster(void* self, uint32_t mId, const Vec3* pos, float rot, int camp,
                                              void* d1, void* d2, int a7, int a8, void* mi) {
    if (self) g_ebmSys = self;
    return oEbmCreateMonster(self, mId, pos, rot, camp, d1, d2, a7, a8, mi);
}

static void* __fastcall hkMonsterCardGetAll(void* self, void* mi) {
    if (self) g_monsterCardDB = self;
    return oMonsterCardGetAll(self, mi);
}
static void* __fastcall hkMonsterCardGetById(void* self, int id, void* mi) {
    if (self) g_monsterCardDB = self;
    return oMonsterCardGetById(self, id, mi);
}
static void* __fastcall hkMonsterCardGetByCard(void* self, int cardId, void* mi) {
    if (self) g_monsterCardDB = self;
    return oMonsterCardGetByCard(self, cardId, mi);
}
static void __fastcall hkMonsterCardInit(void* self, void* mi) {
    if (self) g_monsterCardDB = self;
    oMonsterCardInit(self, mi);
}

static void* __fastcall hkMonsterDBGetAll(void* self, void* mi) {
    if (self) g_monsterDB = self;
    return oMonsterDBGetAll(self, mi);
}
static void* __fastcall hkMonsterDBGetById(void* self, int id, void* mi) {
    if (self) g_monsterDB = self;
    return oMonsterDBGetById(self, id, mi);
}
static void* __fastcall hkMonsterDBGetByKey(void* self, int key, void* mi) {
    if (self) g_monsterDB = self;
    return oMonsterDBGetByKey(self, key, mi);
}
static void __fastcall hkMonsterDBInit(void* self, void* mi) {
    if (self) g_monsterDB = self;
    oMonsterDBInit(self, mi);
}

static void* __fastcall hkCreateMonsterSync(void* self, void* flow, int monsterId, void* spawnName,
                                             int camp, int aiCfgId, bool isAddInteract, void* mi) {
    if (self) g_createSyncNode = self;
    return oCreateMonsterSync(self, flow, monsterId, spawnName, camp, aiCfgId, isAddInteract, mi);
}
static void __fastcall hkCreateSyncStart(void* self, void* mi) {
    if (self) g_createSyncNode = self;
    oCreateSyncStart(self, mi);
}
static void* __fastcall hkCreateMonsterNode(void* self, int monsterId, void* spawnName,
                                             int camp, int idType, void* mi) {
    if (self) g_createMonsterNode = self;
    return oCreateMonsterNode(self, monsterId, spawnName, camp, idType, mi);
}
static void __fastcall hkCreateNodeStart(void* self, void* mi) {
    if (self) g_createMonsterNode = self;
    oCreateNodeStart(self, mi);
}

static const std::vector<std::string> kDefaultAttacks = {
    "Normal Attack [Key 1]", "Heavy / Dash [Key 2]", "Special Skill [Key 3]", "Ultimate / Burst [Key 4]"
};

static void TrackEntityList(void* listObj) {
    if (!listObj) return;
    void* items = nullptr;
    int count = 0;
    if (!SafeReadPtr(listObj, 0x10, &items) || !SafeReadInt(listObj, 0x18, &count)) return;
    if (!items || count <= 0 || count > 256) return;
    for (int i = 0; i < count; ++i) {
        void* ent = nullptr;
        if (SafeReadPtr(items, 0x20 + (size_t)i * sizeof(void*), &ent) && ent)
            TrackEntity(ent);
    }
}

static void EnumerateSceneEntities() {
    if (g_pajonSys && oPajonGetByType) {
        void* monsters = oPajonGetByType(g_pajonSys, 2 /*Monster*/, nullptr);
        TrackEntityList(monsters);
        void* robots = oPajonGetByType(g_pajonSys, 4 /*Robot*/, nullptr);
        TrackEntityList(robots);
    }
    if (g_achndSys) {
        void* djList = nullptr;
        if (SafeReadPtr(g_achndSys, 0xC0, &djList) && djList)
            TrackEntityList(djList);
        void* mlList = nullptr;
        if (SafeReadPtr(g_achndSys, 0x28, &mlList) && mlList)
            TrackEntityList(mlList);
    }

    ULONGLONG now = GetTickCount64();
    AcquireSRWLockExclusive(&g_entityLock);
    for (size_t i = 0; i < g_trackedEntities.size(); ) {
        auto& te = g_trackedEntities[i];
        if (!te.ent || !SafeEntityIsValid(te.ent) || (now - te.lastSeen > 12000)) {
            g_trackedEntities[i] = g_trackedEntities.back();
            g_trackedEntities.pop_back();
        } else {
            ++i;
        }
    }
    ReleaseSRWLockExclusive(&g_entityLock);
}

static void ScanEntityAttacks(void* ent, std::vector<std::string>& outNames, std::vector<int>& outIds) {
    outNames.clear();
    outIds.clear();
    if (!ent || !SafeEntityIsValid(ent)) {
        outNames = kDefaultAttacks;
        outIds.assign(outNames.size(), 0);
        return;
    }

    void* skillComp = nullptr;
    void* animCtrl  = nullptr;
    FindEntityComponents(ent, &skillComp, &animCtrl, nullptr);

    std::unordered_set<std::string> seen;
    auto pushAttack = [&](const std::string& nm, int skillId) {
        if (nm.empty() || nm.size() > 64) return;
        if (outNames.size() >= 12) return;
        if (seen.insert(nm).second) {
            outNames.push_back(nm);
            outIds.push_back(skillId);
        }
    };

    // 1. Scan CDAJIJIPMLM +0x90 Dictionary<string, BCBBEDMOKIF> GPLLDLBLPMP
    if (skillComp) {
        void* dict = nullptr;
        if (SafeReadPtr(skillComp, 0x90, &dict) && dict) {
            void* entries = nullptr;
            int count = 0;
            if (SafeReadPtr(dict, 0x18, &entries) && SafeReadInt(dict, 0x20, &count) &&
                entries && count > 0 && count <= 128) {
                for (int i = 0; i < count; ++i) {
                    uintptr_t eBase = (uintptr_t)entries + 0x20 + (size_t)i * 0x18;
                    int hashCode = -1;
                    if (!SafeReadInt((void*)eBase, 0x0, &hashCode) || hashCode < 0) continue;
                    void* keyStr = nullptr;
                    void* valObj = nullptr;
                    SafeReadPtr((void*)eBase, 0x08, &keyStr);
                    SafeReadPtr((void*)eBase, 0x10, &valObj);
                    std::string s = ReadIl2CppString(keyStr);
                    int skillId = 0;
                    if (valObj) SafeReadInt(valObj, 0x38, &skillId);
                    pushAttack(s, skillId);
                }
            }
        }
        // Fallback List<string> +0x70 ANAFANLDPHC
        void* nameList = nullptr;
        if (SafeReadPtr(skillComp, 0x70, &nameList) && nameList) {
            void* items = nullptr;
            int count = 0;
            if (SafeReadPtr(nameList, 0x10, &items) && SafeReadInt(nameList, 0x18, &count) &&
                items && count > 0 && count <= 64) {
                for (int i = 0; i < count; ++i) {
                    void* sObj = nullptr;
                    if (SafeReadPtr(items, 0x20 + (size_t)i * sizeof(void*), &sObj) && sObj)
                        pushAttack(ReadIl2CppString(sObj), 0);
                }
            }
        }
    }

    // 2. Scan DKDEPLEBEDP::JNINBKGABOL() -> List<ConfigEntityAnimEventGroup>
    if (animCtrl && g_gaBase && Offsets::RVA_AnimCtrl_GetEvents && outNames.size() < 12) {
        void* evtList = ((tGetArrayFn)(g_gaBase + Offsets::RVA_AnimCtrl_GetEvents))(animCtrl, nullptr);
        void* items = nullptr;
        int count = 0;
        if (evtList && SafeReadPtr(evtList, 0x10, &items) && SafeReadInt(evtList, 0x18, &count) &&
            items && count > 0 && count <= 64) {
            for (int i = 0; i < count && outNames.size() < 12; ++i) {
                void* grp = nullptr;
                if (!SafeReadPtr(items, 0x20 + (size_t)i * sizeof(void*), &grp) || !grp) continue;
                void* evs = nullptr;
                if (SafeReadPtr(grp, 0x18, &evs) && evs) {
                    void* eItems = nullptr;
                    int eCount = 0;
                    if (SafeReadPtr(evs, 0x10, &eItems) && SafeReadInt(evs, 0x18, &eCount) &&
                        eItems && eCount > 0 && eCount <= 32) {
                        for (int j = 0; j < eCount && outNames.size() < 12; ++j) {
                            void* sObj = nullptr;
                            if (SafeReadPtr(eItems, 0x20 + (size_t)j * sizeof(void*), &sObj) && sObj) {
                                std::string s = ReadIl2CppString(sObj);
                                if (s.find("Atk") != std::string::npos || s.find("Attack") != std::string::npos ||
                                    s.find("Skill") != std::string::npos || s.find("Hit") != std::string::npos ||
                                    outNames.size() < 4)
                                    pushAttack(s, 0);
                            }
                        }
                    }
                }
            }
        }
    }

    if (outNames.empty()) {
        outNames = kDefaultAttacks;
        outIds.assign(outNames.size(), 0);
    }
}

static void QueryMonsterDB() {
    g_cfg.fun_scan_trigger     = false;
    g_cfg.fun_scan_in_progress = false;
    g_entities.clear();

    EnumerateSceneEntities();
    std::unordered_set<int> seenIds;

    // 1. Live monsters always added first so combat transform & attack detection work immediately
    std::vector<TrackedEntity> snapshot;
    AcquireSRWLockShared(&g_entityLock);
    snapshot = g_trackedEntities;
    ReleaseSRWLockShared(&g_entityLock);

    for (const auto& te : snapshot) {
        if (!te.ent || (te.entType != 2 && te.entType != 4) || !SafeEntityIsValid(te.ent)) continue;
        EntityEntry e;
        e.monster_id = (int)(te.entityId & 0x7FFFFFFF);
        char buf[96];
        snprintf(buf, sizeof(buf), "[LIVE #%d] %s", e.monster_id, (te.entType == 4 ? "Robot" : "Field Enemy"));
        e.name    = buf;
        e.address = (uintptr_t)te.ent;
        e.type    = "Enemy(live)";
        ScanEntityAttacks(te.ent, e.attack_names, e.attack_ids);
        e.attacks_scanned = true;
        g_entities.push_back(e);
    }

    // 2. Priority: Curated MonsterCard DB (FGAMPOOFKBC::HEOCKCBIPIM)
    if (g_monsterCardDB && oMonsterCardGetAll) {
        void* arr = oMonsterCardGetAll(g_monsterCardDB, nullptr);
        int count = 0;
        if (arr && SafeReadInt(arr, 0x18, &count) && count > 0 && count < 3000) {
            auto fnGetId1   = (Offsets::RVA_MonsterCard_GetId1 && g_gaBase)   ? (tDbGetIdFn)(g_gaBase + Offsets::RVA_MonsterCard_GetId1)     : nullptr;
            auto fnGetId2   = (Offsets::RVA_MonsterCard_GetId2 && g_gaBase)   ? (tDbGetIdFn)(g_gaBase + Offsets::RVA_MonsterCard_GetId2)     : nullptr;
            auto fnGetTitle = (Offsets::RVA_MonsterCard_GetTitle && g_gaBase) ? (tDbGetNameFn)(g_gaBase + Offsets::RVA_MonsterCard_GetTitle) : nullptr;
            auto fnGetNm2   = (Offsets::RVA_MonsterCard_GetName2 && g_gaBase) ? (tDbGetNameFn)(g_gaBase + Offsets::RVA_MonsterCard_GetName2) : nullptr;
            auto fnGetNm3   = (Offsets::RVA_MonsterCard_GetName3 && g_gaBase) ? (tDbGetNameFn)(g_gaBase + Offsets::RVA_MonsterCard_GetName3) : nullptr;

            int cardAdded = 0;
            for (int i = 0; i < count; ++i) {
                void* card = nullptr;
                if (!SafeReadPtr(arr, 0x20 + (size_t)i * sizeof(void*), &card) || !card) continue;

                int monsterId = 0;
                if (fnGetId1) monsterId = fnGetId1(card, nullptr);
                if (monsterId <= 0 && fnGetId2) monsterId = fnGetId2(card, nullptr);
                if (monsterId <= 0) SafeReadInt(card, 0xE0, &monsterId);
                if (monsterId <= 0 || monsterId > 99999999) continue;
                if (!seenIds.insert(monsterId).second) continue;

                std::string nm;
                if (fnGetNm2)   nm = SafeResolveTextMap(fnGetNm2(card, nullptr));
                if (nm.empty() && fnGetTitle) nm = SafeResolveTextMap(fnGetTitle(card, nullptr));
                if (nm.empty() && fnGetNm3)   nm = SafeResolveTextMap(fnGetNm3(card, nullptr));
                if (nm.empty()) {
                    void* f = nullptr;
                    if (SafeReadPtr(card, 0x20, &f)) nm = SafeResolveTextMap(f);
                    if (nm.empty() && SafeReadPtr(card, 0x50, &f)) nm = SafeResolveTextMap(f);
                }
                if (nm.empty()) {
                    char tmp[64];
                    snprintf(tmp, sizeof(tmp), "MonsterCard_%d", monsterId);
                    nm = tmp;
                }

                EntityEntry e;
                e.monster_id = monsterId;
                char label[192];
                snprintf(label, sizeof(label), "[%d] %s", monsterId, nm.c_str());
                e.name         = label;
                e.address      = (uintptr_t)card;
                e.type         = "Card";
                e.attack_names = kDefaultAttacks;
                e.attack_ids.assign(e.attack_names.size(), 0);
                g_entities.push_back(e);
                ++cardAdded;
            }
            if (cardAdded > 0) {
                snprintf(g_cfg.fun_db_source, sizeof(g_cfg.fun_db_source), "MonsterCard (%d) + Live", cardAdded);
                DexExplorer::Log(DexExplorer::LogLevel::Info, "Loaded %d entries from MonsterCardDB", cardAdded);
                return;
            }
        }
    }

    // 3. Fallback: Filtered MonsterDB (DCBJJPCMBEN::HEOCKCBIPIM)
    if (g_monsterDB && oMonsterDBGetAll) {
        void* arr = oMonsterDBGetAll(g_monsterDB, nullptr);
        int count = 0;
        if (arr && SafeReadInt(arr, 0x18, &count) && count > 0 && count <= 8000) {
            auto fnGetId  = (Offsets::RVA_MonsterDB_EntryGetId && g_gaBase)   ? (tDbGetIdFn)(g_gaBase + Offsets::RVA_MonsterDB_EntryGetId)     : nullptr;
            auto fnGetNm1 = (Offsets::RVA_MonsterDB_EntryGetName && g_gaBase) ? (tDbGetNameFn)(g_gaBase + Offsets::RVA_MonsterDB_EntryGetName) : nullptr;
            auto fnGetNm2 = (Offsets::RVA_MonsterDB_EntryGetName2 && g_gaBase)? (tDbGetNameFn)(g_gaBase + Offsets::RVA_MonsterDB_EntryGetName2): nullptr;
            auto fnGetNm3 = (Offsets::RVA_MonsterDB_EntryGetName3 && g_gaBase)? (tDbGetNameFn)(g_gaBase + Offsets::RVA_MonsterDB_EntryGetName3): nullptr;
            auto fnVal1   = (Offsets::RVA_MonsterDB_EntryIsValid1 && g_gaBase)? (tBoolMethodFn)(g_gaBase + Offsets::RVA_MonsterDB_EntryIsValid1): nullptr;

            int dbAdded = 0;
            for (int i = 0; i < count; ++i) {
                void* cfg = nullptr;
                if (!SafeReadPtr(arr, 0x20 + (size_t)i * sizeof(void*), &cfg) || !cfg) continue;

                int mId = fnGetId ? fnGetId(cfg, nullptr) : 0;
                if (mId <= 0) SafeReadInt(cfg, 0x100, &mId);
                if (mId <= 1000 || mId > 99999999) continue;
                if (!seenIds.insert(mId).second) continue;

                std::string nm;
                if (fnGetNm1) nm = SafeResolveTextMap(fnGetNm1(cfg, nullptr));
                if (nm.empty() && fnGetNm2) nm = SafeResolveTextMap(fnGetNm2(cfg, nullptr));
                if (nm.empty() && fnGetNm3) nm = SafeResolveTextMap(fnGetNm3(cfg, nullptr));
                if (nm.empty()) {
                    void* f = nullptr;
                    if (SafeReadPtr(cfg, 0x1A0, &f)) nm = SafeResolveTextMap(f);
                    if (nm.empty() && SafeReadPtr(cfg, 0x20, &f)) nm = SafeResolveTextMap(f);
                }
                if (nm.empty()) {
                    if (fnVal1 && !fnVal1(cfg, nullptr)) continue;
                    continue;
                }

                EntityEntry e;
                e.monster_id = mId;
                char label[192];
                snprintf(label, sizeof(label), "[%d] %s", mId, nm.c_str());
                e.name         = label;
                e.address      = (uintptr_t)cfg;
                e.type         = "Enemy";
                e.attack_names = kDefaultAttacks;
                e.attack_ids.assign(e.attack_names.size(), 0);
                g_entities.push_back(e);
                ++dbAdded;
            }
            if (dbAdded > 0) {
                snprintf(g_cfg.fun_db_source, sizeof(g_cfg.fun_db_source), "FilteredDB (%d)", dbAdded);
                DexExplorer::Log(DexExplorer::LogLevel::Info, "Loaded %d valid entries from MonsterDB (raw=%d)", dbAdded, count);
                return;
            }
        }
    }

    if (!g_entities.empty()) {
        snprintf(g_cfg.fun_db_source, sizeof(g_cfg.fun_db_source), "Live (%d)", (int)g_entities.size());
    } else {
        snprintf(g_cfg.fun_db_source, sizeof(g_cfg.fun_db_source), "Not loaded");
        EntityEntry dummy;
        dummy.name    = "[Enter combat or open Combat Index once, then click Load Enemy List]";
        dummy.type    = "N/A";
        dummy.address = 0;
        g_entities.push_back(dummy);
    }
}

static void ReturnToPlayer() {
    g_cfg.fun_return_player_trig = false;
    if (!g_gaBase || !g_hackSys) {
        g_controlledMonsterEntity = nullptr;
        g_cfg.fun_transform_active = false;
        return;
    }
    if (Offsets::RVA_Hack_ExitManual) {
        ((tVoidArg1Fn)(g_gaBase + Offsets::RVA_Hack_ExitManual))(g_hackSys, nullptr, nullptr);
    }
    void* av = SafeGetLocalAvatar();
    if (av && Offsets::RVA_Hack_SwitchTo) {
        ((tSwitchCtrlFn)(g_gaBase + Offsets::RVA_Hack_SwitchTo))(g_hackSys, av, nullptr);
    }
    g_controlledMonsterEntity = nullptr;
    g_cfg.fun_transform_active = false;
}

static void RescanSelectedEntityAttacks() {
    g_cfg.fun_rescan_attacks_trig = false;
    if (g_entities.empty() || g_cfg.fun_selected_entity < 0 ||
        g_cfg.fun_selected_entity >= (int)g_entities.size())
        return;
    auto& sel = g_entities[g_cfg.fun_selected_entity];
    void* targetEnt = nullptr;
    if (g_controlledMonsterEntity && SafeEntityIsValid(g_controlledMonsterEntity))
        targetEnt = g_controlledMonsterEntity;
    else if (sel.type == "Enemy(live)" && sel.address && SafeEntityIsValid((void*)sel.address))
        targetEnt = (void*)sel.address;
    if (targetEnt) {
        ScanEntityAttacks(targetEnt, sel.attack_names, sel.attack_ids);
        sel.attacks_scanned = true;
    }
}

static void SpawnSelectedEnemy(bool possess) {
    g_cfg.fun_transform_trigger  = false;
    g_cfg.fun_spawn_only_trigger = false;
    if (g_entities.empty() || g_cfg.fun_selected_entity < 0 ||
        g_cfg.fun_selected_entity >= (int)g_entities.size())
        return;

    auto& sel = g_entities[g_cfg.fun_selected_entity];
    if (!sel.address || !g_gaBase) return;

    if (sel.type == "Enemy(live)" && possess) {
        void* ent = (void*)sel.address;
        if (!SafeEntityIsValid(ent)) return;
        ScanEntityAttacks(ent, sel.attack_names, sel.attack_ids);
        sel.attacks_scanned = true;
        if (g_hackSys) {
            g_controlledMonsterEntity = ent;
            if (Offsets::RVA_Hack_SwitchManual)
                ((tSwitchManualFn)(g_gaBase + Offsets::RVA_Hack_SwitchManual))(g_hackSys, ent, nullptr, nullptr);
            else if (Offsets::RVA_Hack_SwitchTo)
                ((tSwitchCtrlFn)(g_gaBase + Offsets::RVA_Hack_SwitchTo))(g_hackSys, ent, nullptr);
            g_cfg.fun_transform_active = true;
            DexExplorer::Log(DexExplorer::LogLevel::Hook, "Possessed live monster 0x%p", ent);
        }
        return;
    }

    if (!g_inBattle || !g_playerTransform || sel.monster_id <= 0) return;

    Vec3 spawnPos = { 0.f, 0.f, 0.f };
    if (Offsets::RVA_Transform_GetPosition) {
        spawnPos = ((tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition))(g_playerTransform, nullptr);
        Vec3 fwd{}, right{};
        GetCameraBasis(fwd, right);
        float len = sqrtf(fwd.x * fwd.x + fwd.z * fwd.z);
        if (len > 0.001f) {
            spawnPos.x += (fwd.x / len) * 2.5f;
            spawnPos.z += (fwd.z / len) * 2.5f;
        } else {
            spawnPos.x += 2.0f;
        }
    }

    void* emptyStr = MakeIl2CppString("");
    void* spawned  = nullptr;
    int   camp     = possess ? 5 /*TeamMember*/ : 1 /*TeamEvil*/;

    if (oCreateMonsterSync && g_createSyncNode) {
        spawned = oCreateMonsterSync(g_createSyncNode, nullptr, sel.monster_id, emptyStr, camp, 0, false, nullptr);
    }
    if (!spawned && oCreateMonsterNode && g_createMonsterNode) {
        spawned = oCreateMonsterNode(g_createMonsterNode, sel.monster_id, emptyStr, camp, 0, nullptr);
    }
    if (!spawned && oEbmCreateMonster && g_ebmSys) {
        uint32_t spawnedId = oEbmCreateMonster(g_ebmSys, (uint32_t)sel.monster_id, &spawnPos, 0.0f,
                                               camp, nullptr, nullptr, 1, 999, nullptr);
        if (spawnedId != 0 && g_achndSys && oAchndGetEntity)
            spawned = oAchndGetEntity(g_achndSys, (int)spawnedId, nullptr);
        if (!spawned) {
            void* lastFighter = nullptr;
            if (SafeReadPtr(g_ebmSys, 0x20, &lastFighter) && lastFighter) {
                void* fighterEnt = nullptr;
                for (uintptr_t off = 0x10; off <= 0x48; off += 8) {
                    if (SafeReadPtr(lastFighter, off, &fighterEnt) && SafeEntityIsValid(fighterEnt)) {
                        spawned = fighterEnt;
                        break;
                    }
                }
            }
        }
    }

    if (spawned && SafeEntityIsValid(spawned)) {
        TrackEntity(spawned);
        if (Offsets::RVA_Fly_TeleportToPos)
            ((tTeleportPosFn)(g_gaBase + Offsets::RVA_Fly_TeleportToPos))(spawned, &spawnPos, 0.0f, nullptr, nullptr);
        ScanEntityAttacks(spawned, sel.attack_names, sel.attack_ids);
        sel.attacks_scanned = true;
        DexExplorer::Log(DexExplorer::LogLevel::Hook, "Spawned monster ID %d -> 0x%p (possess=%d)", sel.monster_id, spawned, (int)possess);
        if (possess && g_hackSys) {
            g_controlledMonsterEntity = spawned;
            if (Offsets::RVA_Hack_SwitchManual)
                ((tSwitchManualFn)(g_gaBase + Offsets::RVA_Hack_SwitchManual))(g_hackSys, spawned, nullptr, nullptr);
            else if (Offsets::RVA_Hack_SwitchTo)
                ((tSwitchCtrlFn)(g_gaBase + Offsets::RVA_Hack_SwitchTo))(g_hackSys, spawned, nullptr);
            g_cfg.fun_transform_active = true;
        }
    }
}

static void DoEntityAction() {
    g_cfg.fun_trigger_attack = false;
    int idx = (g_cfg.fun_trigger_attack_idx >= 0) ? g_cfg.fun_trigger_attack_idx : g_cfg.fun_selected_attack;
    g_cfg.fun_trigger_attack_idx = -1;

    std::string atkName;
    if (!g_entities.empty() && g_cfg.fun_selected_entity >= 0 && g_cfg.fun_selected_entity < (int)g_entities.size()) {
        const auto& sel = g_entities[g_cfg.fun_selected_entity];
        if (idx >= 0 && idx < (int)sel.attack_names.size())
            atkName = sel.attack_names[idx];
    }

    void* ent = (g_controlledMonsterEntity && SafeEntityIsValid(g_controlledMonsterEntity))
                ? g_controlledMonsterEntity : SafeGetLocalAvatar();

    bool fired = false;
    if (ent && !atkName.empty() && atkName.find("[Key") == std::string::npos && g_gaBase) {
        void* skillComp = nullptr;
        void* animCtrl  = nullptr;
        FindEntityComponents(ent, &skillComp, &animCtrl, nullptr);
        void* strObj = MakeIl2CppString(atkName.c_str());

        if (skillComp && strObj && Offsets::RVA_Skill_TriggerByName && Offsets::RVA_Skill_TriggerExec) {
            auto fnFind = (tSkillTrigByNmFn)(g_gaBase + Offsets::RVA_Skill_TriggerByName);
            auto fnExec = (tSkillTrigExecFn)(g_gaBase + Offsets::RVA_Skill_TriggerExec);
            void* skillObj = fnFind(skillComp, strObj, nullptr);
            if (skillObj) {
                fnExec(skillComp, skillObj, false, 0ULL, nullptr);
                fired = true;
            }
        }
        if (!fired && animCtrl && strObj && Offsets::RVA_AnimCtrl_Trigger) {
            ((tVoidArg1Fn)(g_gaBase + Offsets::RVA_AnimCtrl_Trigger))(animCtrl, strObj, nullptr);
            if (Offsets::RVA_AnimCtrl_SetTrigger)
                ((tVoidArg1Fn)(g_gaBase + Offsets::RVA_AnimCtrl_SetTrigger))(animCtrl, strObj, nullptr);
            fired = true;
        }
    }

    if (!fired) {
        const WORD keys[4] = { VK_LBUTTON, VK_RBUTTON, 'E', 'Q' };
        WORD vk = keys[(idx >= 0 ? idx : 0) % 4];
        SendGameKey(vk);
    }
}

// ============================================================
// FPS + VSync + FOV + Unity Main Thread Dispatcher
// ============================================================
static void RunMainThreadTasks();

static void __fastcall hkSetTargetFPS(int fps, void* mi) {
    if (g_cfg.fps_unlock) fps = g_cfg.target_fps;
    oSetTargetFPS(fps, mi);
}
static void __fastcall hkSetVSync(int count, void* mi) {
    if (g_cfg.fps_unlock) count = 0;
    oSetVSync(count, mi);
}
static void __fastcall hkSetFOV(void* cam, float fov, void* mi) {
    if (g_cfg.fov_changer) fov = g_cfg.target_fov;
    oSetFOV(cam, fov, mi);
}
static void __fastcall hkPushCamState(void* self, void* state, void* mi) {
    if (g_cfg.fov_changer && state) {
        SafeWriteFloat(state, 0, g_cfg.target_fov);
    }
    RunMainThreadTasks();
    oPushCamState(self, state, mi);
}

// ============================================================
// Cursor Unlock Hooks (Automatic whenever Menu or Dex Explorer is open)
// ============================================================
static bool WantUiCursor() {
    return g_cfg.show_menu || g_cfg.show_dex_explorer;
}
static int __fastcall hkCursorInLevel(void* self, void* mi) {
    if (WantUiCursor()) return 1;
    return oCursorInLevel(self, mi);
}
static int __fastcall hkCursorMonsterFant(void* self, void* mi) {
    if (WantUiCursor()) return 1;
    return oCursorMonsterFant(self, mi);
}
static int __fastcall hkCursorTriggerShoot(void* self, void* mi) {
    if (WantUiCursor()) return 1;
    return oCursorTriggerShoot(self, mi);
}
static int __fastcall hkCursorCompanion(void* self, void* mi) {
    if (WantUiCursor()) return 1;
    return oCursorCompanion(self, mi);
}
static int __fastcall hkCursorHsrTactics(void* self, void* mi) {
    if (WantUiCursor()) return 1;
    return oCursorHsrTactics(self, mi);
}
static bool __fastcall hkRouletteCursorBase(void* self, void* mi) {
    if (WantUiCursor()) return true;
    return oRouletteCursorBase(self, mi);
}
static bool __fastcall hkRouletteCursorCity(void* self, void* mi) {
    if (WantUiCursor()) return true;
    return oRouletteCursorCity(self, mi);
}

static void __fastcall hkInLevelMainUpdate(void* self, float dt, void* mi) {
    if (self) g_inLevelMainCtrl = self;
    RunMainThreadTasks();
    oInLevelMainUpdate(self, dt, mi);
}

// ============================================================
// Auto Dialogues (Finish-based + fast typewriter skip) & Auto Skip
// ============================================================
static void* g_galgameCtrl    = nullptr;
static void* g_galgameSession = nullptr;
static bool  g_galAutoToggled = false;

static void __fastcall hkTypeTextUpdate(void* self, void* mi) {
    oTypeTextUpdate(self, mi);
    if (!self || !g_gaBase) return;
    if (!g_cfg.auto_dialogues && !g_cfg.auto_skip) return;
    bool skippable = true;
    if (Offsets::RVA_TypeText_IsSkippable)
        skippable = ((tBoolMethodFn)(g_gaBase + Offsets::RVA_TypeText_IsSkippable))(self, nullptr);
    if (skippable && Offsets::RVA_TypeText_Skip)
        ((tVoidMethodFn)(g_gaBase + Offsets::RVA_TypeText_Skip))(self, nullptr);
}

static void __fastcall hkGalgameUpdate(void* self, void* mi) {
    oGalgameUpdate(self, mi);
    if (!self || !g_gaBase) return;
    g_galgameCtrl = self;
    if (self != g_galgameSession) {
        g_galgameSession = self;
        g_galAutoToggled = false;
    }
    if (!g_cfg.auto_dialogues && !g_cfg.auto_skip) return;

    static ULONGLONG lastAdv    = 0;
    static ULONGLONG lastFinish = 0;
    ULONGLONG now = GetTickCount64();

    if (g_cfg.auto_dialogues) {
        if (!g_galAutoToggled) {
            if (Offsets::RVA_Galgame_AutoPlayOutside)
                TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_Galgame_AutoPlayOutside), self);
            g_galAutoToggled = true;
        }
        // Finish / Exit dialogue cleanly every 450ms (falls back through TalkNext -> PlayExit)
        if (now - lastFinish >= 450) {
            lastFinish = now;
            if (Offsets::RVA_Galgame_PlayExit)
                TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_Galgame_PlayExit), self);
        } else if (now - lastAdv >= 160) {
            lastAdv = now;
            if (Offsets::RVA_Galgame_TalkNext)
                ((void(__fastcall*)(void*, bool, void*))(g_gaBase + Offsets::RVA_Galgame_TalkNext))(self, true, nullptr);
            else if (Offsets::RVA_Galgame_ChatNextBtn)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_Galgame_ChatNextBtn))(self, nullptr);
            else if (Offsets::RVA_Galgame_NarratorNext)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_Galgame_NarratorNext))(self, nullptr);
        }
    }
    if (g_cfg.auto_skip && now - lastFinish >= 500) {
        lastFinish = now;
        if (Offsets::RVA_Galgame_SkipUI)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_Galgame_SkipUI), self);
        else if (Offsets::RVA_Galgame_PlayExit)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_Galgame_PlayExit), self);
    }
}

static void __fastcall hkChatPlusUpdate(void* self, void* mi) {
    oChatPlusUpdate(self, mi);
    if (!self || !g_gaBase) return;
    if (!g_cfg.auto_dialogues && !g_cfg.auto_skip) return;

    static ULONGLONG lastChatPlus = 0;
    ULONGLONG now = GetTickCount64();
    if (now - lastChatPlus < 180) return;
    lastChatPlus = now;

    if (g_cfg.auto_dialogues && Offsets::RVA_ChatPlus_Finish) {
        TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_ChatPlus_Finish), self);
    } else if (g_cfg.auto_skip) {
        if (Offsets::RVA_ChatPlus_StartSkip)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_ChatPlus_StartSkip), self);
        if (Offsets::RVA_ChatPlus_SkipStoryPlay)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_ChatPlus_SkipStoryPlay), self);
    }
}

static void __fastcall hkMainCityUpdate(void* self, void* mi) {
    oMainCityUpdate(self, mi);
    if (!self || !g_gaBase) return;
    if (!g_cfg.auto_dialogues && !g_cfg.auto_skip) return;

    static ULONGLONG lastMainCity = 0;
    ULONGLONG now = GetTickCount64();
    if (now - lastMainCity < 180) return;
    lastMainCity = now;

    if (g_cfg.auto_dialogues) {
        if (Offsets::RVA_MainCityChat_Finish)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_MainCityChat_Finish), self);
        if (Offsets::RVA_BaseChat_Finish)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_BaseChat_Finish), self);
    } else if (g_cfg.auto_skip) {
        if (Offsets::RVA_MainCity_StartSkip)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_MainCity_StartSkip), self);
        if (Offsets::RVA_MainCity_SkipStoryPlay)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_MainCity_SkipStoryPlay), self);
    }
}

static void __fastcall hkChatUpdateSkip(void* self, void* node, void* mi) {
    if (self && (g_cfg.auto_dialogues || g_cfg.auto_skip)) {
        SafeWriteBool(self, 0x388, true); // UIBaseChatPlayController.Auto
        if (g_cfg.auto_dialogues && g_gaBase && Offsets::RVA_BaseChat_Finish)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_BaseChat_Finish), self);
        else if (g_cfg.auto_skip && g_gaBase && Offsets::RVA_Chat_StartSkip)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_Chat_StartSkip), self);
    }
    oChatUpdateSkip(self, node, mi);
}

static void __fastcall hkChatOnNodeRun(void* self, void* node, void* mi) {
    if (self && (g_cfg.auto_dialogues || g_cfg.auto_skip))
        SafeWriteBool(self, 0x388, true);
    oChatOnNodeRun(self, node, mi);
}

static bool __fastcall hkGetCanAutoNext(void* self, void* mi) {
    if (g_cfg.auto_dialogues || g_cfg.auto_skip) return true;
    return oGetCanAutoNext(self, mi);
}

static void __fastcall hkShowTrans(void* self, void* node, void* transList, void* mi) {
    oShowTrans(self, node, transList, mi);
    if (!g_cfg.auto_dialogues || !self || !transList || !g_gaBase) return;
    void* items = nullptr;
    int   count = 0;
    if (!SafeReadPtr(transList, 0x10, &items) || !SafeReadInt(transList, 0x18, &count)) return;
    if (!items || count <= 0 || count > 16) return;

    for (int i = 0; i < count; ++i) {
        void* item = nullptr;
        int iconId = 0;
        if (SafeReadPtr(items, 0x20 + (size_t)i * sizeof(void*), &item) && item &&
            SafeReadInt(item, 0x1C, &iconId) && iconId != 0)
            return; // pause on quest/combat branch options
    }
    if (Offsets::RVA_MainCity_GetOptBtn && Offsets::RVA_UIBtn_GetBase) {
        void* optCtrl = ((tGetOptBtnFn)(g_gaBase + Offsets::RVA_MainCity_GetOptBtn))(self, 0, nullptr);
        void* btnWrap = nullptr;
        if (optCtrl && SafeReadPtr(optCtrl, 0x30, &btnWrap) && btnWrap) {
            void* uiBtn = ((tGetTransformFn)(g_gaBase + Offsets::RVA_UIBtn_GetBase))(btnWrap, nullptr);
            void* vt = nullptr;
            if (uiBtn && SafeReadPtr(uiBtn, 0, &vt) && vt) {
                auto fnClick = (tVoidMethodFn)(((void**)vt)[0x2B0 / sizeof(void*)]);
                if (fnClick) TryCallVoidMethodRaw((void*)fnClick, uiBtn);
            }
        }
    }
}

static void __fastcall hkCriVideoPlay(void* self, void* mi) {
    if (g_cfg.auto_skip && g_cfg.skip_cutscenes && self && g_gaBase) {
        if (Offsets::RVA_CriVideo_Stop)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_CriVideo_Stop), self);
        if (Offsets::RVA_CriVideo_Finish)
            TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_CriVideo_Finish), self);
        return;
    }
    oCriVideoPlay(self, mi);
}

// ============================================================
// Element Mapping & Full Element Changer + Fast Anomaly
// ============================================================
static void MapSelectedElement(int idx, int& outDmgElem, int& outSpecialText, int& outVariantElem) {
    static const int dmgElems[12]     = { 200, 201, 202, 203, 204, 205, 300, 202, 205, 200, 201, 200 };
    static const int specialTexts[12] = {   0,   0,   0,   0,   0,   0,  24,  13,  16,  19,  30,   0 };
    static const int varElems[12]     = {   0,   0,   0,   0,   0,   0,   0,   1,   2,   3,   5,   4 };
    if (idx < 0 || idx >= 12) idx = 0;
    outDmgElem     = dmgElems[idx];
    outSpecialText = specialTexts[idx];
    outVariantElem = varElems[idx];
}

static int MapFfpElement(int idx) {
    static const int ffpElems[12] = { 1, 2, 3, 4, 5, 6, 10, 7, 8, 1, 11, 9 };
    if (idx < 0 || idx >= 12) idx = 0;
    return ffpElems[idx];
}

static void* g_lastPlayerHitInfo = nullptr;

static bool IsPlayerHitInfo(void* hitInfo) {
    if (!hitInfo) return false;
    if (hitInfo == g_lastPlayerHitInfo) return true;
    int attackerType = 0;
    SafeReadInt(hitInfo, 0x114, &attackerType);
    return attackerType == 1 /*Avatar*/ || attackerType == 20 /*Buddy*/;
}

static void OverrideHitInfoElement(void* hitInfo) {
    if (!hitInfo || !g_cfg.element_changer) return;
    int dmgElem = 200, specText = 0, varElem = 0;
    MapSelectedElement(g_cfg.selected_element, dmgElem, specText, varElem);
    SafeWriteInt(hitInfo, 0xE0, dmgElem);
    if (specText != 0) {
        SafeWriteBool(hitInfo, 0x202, true);
        SafeWriteInt(hitInfo, 0xFC, specText);
        SafeWriteInt(hitInfo, 0x214, specText);
    }
}

static void __fastcall hkDmgTextSpawn(void* self, double dmg, const Vec3* worldPos, void* attackee,
                                      void* hitInfo, void* attacker, bool isSpecial, void* mi) {
    if (self) {
        SafeWriteBool(self, 0x37D, g_cfg.element_changer);
        if (g_cfg.element_changer) {
            int dmgElem = 200, specText = 0, varElem = 0;
            MapSelectedElement(g_cfg.selected_element, dmgElem, specText, varElem);
            SafeWriteInt(self, 0x380, dmgElem);
            if (hitInfo && (!attacker || IsPlayerEntity(attacker))) {
                OverrideHitInfoElement(hitInfo);
            }
        }
    }
    oDmgTextSpawn(self, dmg, worldPos, attackee, hitInfo, attacker, isSpecial, mi);
}

static int __fastcall hkVariantMap(int eeab, int varElem, int dmgElem, void* mi) {
    if (g_cfg.element_changer) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        dmgElem = de;
        varElem = ve;
    }
    return oVariantMap(eeab, varElem, dmgElem, mi);
}

static int __fastcall hkHitInfoGetElem(void* self, void* mi) {
    if (g_cfg.element_changer && IsPlayerHitInfo(self)) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        return de;
    }
    return oHitInfoGetElem(self, mi);
}

static int __fastcall hkHitInfoGetSpecText(void* self, void* mi) {
    if (g_cfg.element_changer && IsPlayerHitInfo(self)) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        if (sp != 0) return sp;
    }
    return oHitInfoGetSpecText(self, mi);
}

static int __fastcall hkElemFfpGet(void* self, void* mi) {
    if (g_cfg.element_changer) return MapFfpElement(g_cfg.selected_element);
    return oElemFfpGet(self, mi);
}
static int __fastcall hkElemVar1Get(void* self, void* mi) {
    if (g_cfg.element_changer) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        return ve;
    }
    return oElemVar1Get(self, mi);
}
static int __fastcall hkElemVar2Get(void* self, void* mi) {
    if (g_cfg.element_changer) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        return ve;
    }
    return oElemVar2Get(self, mi);
}

// STATIC: IBGFADKGGJE::KKMAAOOIAGI(Entity target, DamageElementType, EVariantElement, float val, int idx)
static void __fastcall hkElemApplyAttr(void* ent, int dmgElem, int varElem, float val, int idx, void* mi) {
    if (ent && IsEnemyEntity(ent)) {
        if (g_cfg.element_changer) {
            int de = 200, sp = 0, ve = 0;
            MapSelectedElement(g_cfg.selected_element, de, sp, ve);
            dmgElem = de;
            varElem = ve;
        }
        if (g_cfg.fast_anomaly) {
            val *= g_cfg.anomaly_multiplier;
        }
    }
    oElemApplyAttr(ent, dmgElem, varElem, val, idx, mi);
}

static void __fastcall hkDciMod1(void* self, void* hitInfo, void* atkProp, void* mi) {
    if (g_cfg.element_changer && hitInfo && IsPlayerHitInfo(hitInfo))
        OverrideHitInfoElement(hitInfo);
    oElemDciMod1(self, hitInfo, atkProp, mi);
    if (self && g_cfg.element_changer && (!hitInfo || IsPlayerHitInfo(hitInfo))) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        SafeWriteInt(self, 0x7C, de);
    }
}

static void __fastcall hkDciMod2(void* self, void* hitInfo, void* mi) {
    if (g_cfg.element_changer && hitInfo && IsPlayerHitInfo(hitInfo))
        OverrideHitInfoElement(hitInfo);
    oElemDciMod2(self, hitInfo, mi);
    if (self && g_cfg.element_changer && (!hitInfo || IsPlayerHitInfo(hitInfo))) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        SafeWriteInt(self, 0x7C, de);
    }
}

static float __fastcall hkElemDmgMod1(int dmgElem, int varElem, void* mi) {
    if (g_cfg.element_changer) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        dmgElem = de;
        varElem = ve;
    }
    float res = oElemDmgMod1(dmgElem, varElem, mi);
    if (g_cfg.fast_anomaly && res > 0.0f) res *= (1.0f + g_cfg.anomaly_multiplier * 0.1f);
    return res;
}

static float __fastcall hkElemDmgMod2(void* self, int dmgElem, int varElem, void* mi) {
    if (g_cfg.element_changer) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        dmgElem = de;
        varElem = ve;
    }
    float res = oElemDmgMod2(self, dmgElem, varElem, mi);
    if (g_cfg.fast_anomaly && res > 0.0f) res *= (1.0f + g_cfg.anomaly_multiplier * 0.1f);
    return res;
}

// IMFHHMKGLHG / INMMGODNDPN: +0x20 = Entity, +0x28 = DamageElementType
static int __fastcall hkElemAtkGet1(void* self, void* mi) {
    if (self && g_cfg.element_changer) {
        void* ent = nullptr;
        if (SafeReadPtr(self, 0x20, &ent) && IsPlayerEntity(ent)) {
            int de = 200, sp = 0, ve = 0;
            MapSelectedElement(g_cfg.selected_element, de, sp, ve);
            return de;
        }
    }
    return oElemAtkGet1(self, mi);
}
static void __fastcall hkElemAtkSet1(void* self, int dmgElem, void* ent, void* mi) {
    if (g_cfg.element_changer && IsPlayerEntity(ent)) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        dmgElem = de;
    }
    oElemAtkSet1(self, dmgElem, ent, mi);
}
static int __fastcall hkElemChkGet1(void* self, void* mi) {
    if (self && g_cfg.element_changer) {
        void* ent = nullptr;
        if (SafeReadPtr(self, 0x20, &ent) && IsPlayerEntity(ent)) {
            int de = 200, sp = 0, ve = 0;
            MapSelectedElement(g_cfg.selected_element, de, sp, ve);
            return de;
        }
    }
    return oElemChkGet1(self, mi);
}
static void __fastcall hkElemChkSet1(void* self, int dmgElem, void* ent, void* mi) {
    if (g_cfg.element_changer && IsPlayerEntity(ent)) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        dmgElem = de;
    }
    oElemChkSet1(self, dmgElem, ent, mi);
}

// ============================================================
// Auto Parry (yellow flicker -> Assist/Space) & Auto Dodge (red flicker -> Dash/Shift)
// ============================================================
static void TrackBeeObject(void* beee) {
    if (!beee || (uintptr_t)beee < 0x10000) return;
    for (void* p : g_trackedBees) {
        if (p == beee) return;
    }
    if (g_trackedBees.size() < 64)
        g_trackedBees.push_back(beee);
}

static void TriggerParryAssist() {
    static ULONGLONG lastParry = 0;
    ULONGLONG now = GetTickCount64();
    if (now - lastParry < 140) return;
    lastParry = now;

    bool acted = false;
    if (g_aidBtnCtrl && g_gaBase && Offsets::RVA_Aid_BtnClick) {
        if (TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_Aid_BtnClick), g_aidBtnCtrl))
            acted = true;
    }
    void* aidBtn = nullptr;
    if (g_inLevelMainCtrl && SafeReadPtr(g_inLevelMainCtrl, 0x510, &aidBtn) && aidBtn &&
        g_gaBase && Offsets::RVA_Aid_BtnClick) {
        if (TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_Aid_BtnClick), aidBtn))
            acted = true;
    }
    void* switchPanel = nullptr;
    if (g_inLevelMainCtrl && SafeReadPtr(g_inLevelMainCtrl, 0x4B0, &switchPanel) && switchPanel &&
        g_gaBase && Offsets::RVA_SwitchBtn_AidTrigger) {
        if (TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_SwitchBtn_AidTrigger), switchPanel))
            acted = true;
    }
    if (g_airCombatSys && g_gaBase && Offsets::RVA_AirCombat_ParryBtn)
        TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_AirCombat_ParryBtn), g_airCombatSys);
    if (!acted)
        SendGameKey(VK_SPACE);
}

static void TriggerDodgeDash() {
    static ULONGLONG lastDodge = 0;
    ULONGLONG now = GetTickCount64();
    if (now - lastDodge < 140) return;
    lastDodge = now;

    if (g_gaBase && Offsets::RVA_SkillBtnD_DodgeCheck)
        ((void(__fastcall*)(bool, void*))(g_gaBase + Offsets::RVA_SkillBtnD_DodgeCheck))(false, nullptr);

    void* dashBtn = nullptr;
    if (g_inLevelMainCtrl && SafeReadPtr(g_inLevelMainCtrl, 0x488, &dashBtn) && dashBtn &&
        g_gaBase && Offsets::RVA_SkillBtnD_UseSkill) {
        if (TryCallVoidMethodRaw((void*)(g_gaBase + Offsets::RVA_SkillBtnD_UseSkill), dashBtn))
            return;
    }
    SendGameKey(VK_LSHIFT);
}

static void HandleAidAttackFlash(int aidType) {
    bool isYellow = (aidType == 1 || aidType == 2 || aidType == 4 || aidType == 6 || aidType == 0);
    bool isRed    = (aidType == 3 || aidType == 5);

    if (isYellow && g_cfg.auto_parry) {
        TriggerParryAssist();
    } else if (isRed && g_cfg.auto_dodge) {
        TriggerDodgeDash();
    } else if (g_cfg.auto_dodge && !g_cfg.auto_parry && isYellow) {
        TriggerDodgeDash();
    }
}

static void ApplyAutoParryDodgeTick() {
    if (!g_inBattle || (!g_cfg.auto_parry && !g_cfg.auto_dodge)) return;
    for (size_t i = 0; i < g_trackedBees.size(); ) {
        void* bee = g_trackedBees[i];
        void* vt  = nullptr;
        if (!bee || !SafeReadPtr(bee, 0x0, &vt)) {
            g_trackedBees[i] = g_trackedBees.back();
            g_trackedBees.pop_back();
            continue;
        }
        bool f1 = false, f2 = false;
        SafeReadBool(bee, 0xE8, &f1);
        SafeReadBool(bee, 0xEA, &f2);
        bool can1 = (g_gaBase && Offsets::RVA_Aid_CanTrigger1) ? ((tBoolMethodFn)(g_gaBase + Offsets::RVA_Aid_CanTrigger1))(bee, nullptr) : false;
        bool can2 = (g_gaBase && Offsets::RVA_Aid_CanTrigger2) ? ((tBoolMethodFn)(g_gaBase + Offsets::RVA_Aid_CanTrigger2))(bee, nullptr) : false;
        if (f1 || f2 || can1 || can2) {
            int aidType = 0;
            SafeReadInt(bee, 0x100, &aidType);
            HandleAidAttackFlash(aidType);
            break;
        }
        ++i;
    }
}

static void __fastcall hkAidUpdate(void* self, void* mi) {
    oAidUpdate(self, mi);
    if (!self || !g_inBattle || (!g_cfg.auto_parry && !g_cfg.auto_dodge)) return;
    ApplyAutoParryDodgeTick();
}

static void __fastcall hkAidDispatch1(void* beee, int enumVal, void* a1, void* a2, bool b, void* mi) {
    TrackBeeObject(beee);
    oAidDispatch1(beee, enumVal, a1, a2, b, mi);
    if (beee && (g_cfg.auto_parry || g_cfg.auto_dodge)) {
        int aidType = 0;
        SafeReadInt(beee, 0x100, &aidType);
        HandleAidAttackFlash(aidType);
    }
}

static void __fastcall hkAidDispatch2(void* beee, int enumVal, void* a1, void* a2, bool b, void* mi) {
    TrackBeeObject(beee);
    oAidDispatch2(beee, enumVal, a1, a2, b, mi);
    if (beee && (g_cfg.auto_parry || g_cfg.auto_dodge)) {
        int aidType = 0;
        SafeReadInt(beee, 0x100, &aidType);
        HandleAidAttackFlash(aidType);
    }
}

static bool __fastcall hkAidBtnCheck(void* self, void* mi) {
    if (self) g_aidBtnCtrl = self;
    bool r = oAidBtnCheck(self, mi);
    if (r && g_cfg.auto_parry)
        TriggerParryAssist();
    return r;
}

static void __fastcall hkAidTrigger1(void* beee, void* animCtrl, float f1, int i1, float f2,
                                     int e1, int e2, int e3, int aidType, bool b1, int e4, int e5,
                                     void* setStr, void* mi) {
    TrackBeeObject(beee);
    oAidTrigger1(beee, animCtrl, f1, i1, f2, e1, e2, e3, aidType, b1, e4, e5, setStr, mi);
    if (g_cfg.auto_parry || g_cfg.auto_dodge)
        HandleAidAttackFlash(aidType);
}

static bool __fastcall hkAidTrigger2(void* beee, int e1, int i1, int e2, int i2, int aidType, void* mi) {
    TrackBeeObject(beee);
    bool r = oAidTrigger2(beee, e1, i1, e2, i2, aidType, mi);
    if (r && (g_cfg.auto_parry || g_cfg.auto_dodge))
        HandleAidAttackFlash(aidType);
    return r;
}

static void __fastcall hkAidTrigger3(void* beee, int e1, int i1, void* strObj, int e2, int i2, int aidType, void* mi) {
    TrackBeeObject(beee);
    oAidTrigger3(beee, e1, i1, strObj, e2, i2, aidType, mi);
    if (g_cfg.auto_parry || g_cfg.auto_dodge)
        HandleAidAttackFlash(aidType);
}

static void __fastcall hkBeeUpdate1(void* self, bool b, void* mi) {
    TrackBeeObject(self);
    oBeeUpdate1(self, b, mi);
    if (!self || (!g_cfg.auto_parry && !g_cfg.auto_dodge)) return;
    bool active = false;
    int aidType = 0;
    if (SafeReadBool(self, 0xE8, &active) && active && SafeReadInt(self, 0x100, &aidType))
        HandleAidAttackFlash(aidType);
}

static void __fastcall hkBeeUpdate2(void* self, bool b, void* mi) {
    TrackBeeObject(self);
    oBeeUpdate2(self, b, mi);
    if (!self || (!g_cfg.auto_parry && !g_cfg.auto_dodge)) return;
    bool active = false;
    int aidType = 0;
    if (SafeReadBool(self, 0xEA, &active) && active && SafeReadInt(self, 0x100, &aidType))
        HandleAidAttackFlash(aidType);
}

// ============================================================
// Combat Pipeline: Complete Unhittable Godmode + Hit/Multi-Hit
// ============================================================
static thread_local bool t_inMultiHit = false;

static bool ShouldBlockPlayerIncomingHit(void* target) {
    if (!target || !IsPlayerEntity(target)) return false;
    if (g_cfg.auto_parry) TriggerParryAssist();
    else if (g_cfg.auto_dodge) TriggerDodgeDash();
    return (g_cfg.god_mode || g_cfg.unhittable);
}

static void __fastcall hkGodTryHit(void* pjp, void* target, bool b1, bool b2, bool b3, void* mi) {
    if (target) TrackEntity(target);
    if (ShouldBlockPlayerIncomingHit(target)) return;
    oGodTryHit(pjp, target, b1, b2, b3, mi);
}

static int __fastcall hkGodBldkHit(void* og, void* pjp, void* hitInfo, void* target, void* attacker,
                                   void* fhd, uint32_t hashVal, bool b1, bool b2, void* mi) {
    if (target)   TrackEntity(target);
    if (attacker) TrackEntity(attacker);
    if (ShouldBlockPlayerIncomingHit(target)) return 0;
    if (hitInfo && attacker && IsPlayerEntity(attacker)) {
        g_lastPlayerHitInfo = hitInfo;
        OverrideHitInfoElement(hitInfo);
    }
    return oGodBldkHit(og, pjp, hitInfo, target, attacker, fhd, hashVal, b1, b2, mi);
}

static int __fastcall hkGodHitReact(void* fhd, void* cef, int bnb, void* hitInfo, void* ddn,
                                    bool b1, void* target, bool b2, void* mi) {
    if (target) TrackEntity(target);
    if (ShouldBlockPlayerIncomingHit(target)) return 0;
    return oGodHitReact(fhd, cef, bnb, hitInfo, ddn, b1, target, b2, mi);
}

static void __fastcall hkGodHitDirect(void* hjh, void* target, void* mi) {
    if (target) TrackEntity(target);
    if (ShouldBlockPlayerIncomingHit(target)) return;
    oGodHitDirect(hjh, target, mi);
}

static bool __fastcall hkGodHitDirect2(void* pjp, void* target, void* mi) {
    if (target) TrackEntity(target);
    if (ShouldBlockPlayerIncomingHit(target)) return false;
    return oGodHitDirect2(pjp, target, mi);
}

static bool __fastcall hkCombatResolveHit(void* hitCtrl, void* target, void* hitInfo, void* skillCtx,
                                          void* attacker, void* attr1, void* fhd, void* obl,
                                          void* attr2, uint32_t hashVal, bool flag, void* mi) {
    if (target)   TrackEntity(target);
    if (attacker) TrackEntity(attacker);

    if (ShouldBlockPlayerIncomingHit(target))
        return false;

    if (hitInfo && IsPlayerEntity(attacker)) {
        g_lastPlayerHitInfo = hitInfo;
        OverrideHitInfoElement(hitInfo);
    }

    bool res = oCombatResolveHit(hitCtrl, target, hitInfo, skillCtx, attacker, attr1, fhd, obl, attr2, hashVal, flag, mi);

    if (!t_inMultiHit && g_cfg.multi_hit && IsEnemyEntity(target)) {
        t_inMultiHit = true;
        int extra = g_cfg.multi_hit_count - 1;
        for (int i = 0; i < extra && i < 20; ++i)
            oCombatResolveHit(hitCtrl, target, hitInfo, skillCtx, attacker, attr1, fhd, obl, attr2, hashVal, flag, mi);
        t_inMultiHit = false;
    }
    return res;
}

static void __fastcall hkCombatEntityTick(void* self, void* fhd, void* mi) {
    oCombatEntityTick(self, fhd, mi);
    if (!fhd) return;
    g_inBattle       = true;
    g_lastBattleTick = GetTickCount64();
    void* ent = nullptr;
    if (!SafeReadPtr(fhd, 0x38, &ent) || !ent) return;
    TrackEntity(ent);

    if (IsPlayerEntity(ent)) {
        void* pTf = nullptr;
        if (SafeReadPtr(ent, 0x40, &pTf) && pTf) g_playerTransform = pTf;
        return;
    }

    if (IsEnemyEntity(ent)) {
        static const int fightCamps[3] = { 1, 3, 6 };
        if (g_cfg.enemies_fight_each_other) {
            int desiredCamp = fightCamps[((uintptr_t)ent >> 4) % 3];
            SafeWriteInt(fhd, 0x158, desiredCamp);
        } else {
            int curCamp = 0;
            if (SafeReadInt(fhd, 0x158, &curCamp) && (curCamp == 3 || curCamp == 6))
                SafeWriteInt(fhd, 0x158, 1);
        }
    }
}

static void __fastcall hkAjhnApplyHit(void* self, void* target, void* source, int elemType, void* strObj, void* mi) {
    if (target) TrackEntity(target);
    if (source) TrackEntity(source);

    if (ShouldBlockPlayerIncomingHit(target)) return;

    if (g_cfg.element_changer && IsEnemyEntity(target) && (!source || IsPlayerEntity(source))) {
        int de = 200, sp = 0, ve = 0;
        MapSelectedElement(g_cfg.selected_element, de, sp, ve);
        elemType = de;
    }

    oAjhnApplyHit(self, target, source, elemType, strObj, mi);

    if (!t_inMultiHit && g_cfg.multi_hit && IsEnemyEntity(target)) {
        t_inMultiHit = true;
        int extra = g_cfg.multi_hit_count - 1;
        for (int i = 0; i < extra && i < 20; ++i)
            oAjhnApplyHit(self, target, source, elemType, strObj, mi);
        t_inMultiHit = false;
    }
}

static void __fastcall hkAjhnApplyHitAdv(void* self, void* target, void* source, void* hitData,
                                         bool b1, bool b2, bool b3, void* mi) {
    if (target) TrackEntity(target);
    if (source) TrackEntity(source);

    if (ShouldBlockPlayerIncomingHit(target)) return;

    oAjhnApplyHitAdv(self, target, source, hitData, b1, b2, b3, mi);

    if (!t_inMultiHit && g_cfg.multi_hit && IsEnemyEntity(target)) {
        t_inMultiHit = true;
        int extra = g_cfg.multi_hit_count - 1;
        for (int i = 0; i < extra && i < 20; ++i)
            oAjhnApplyHitAdv(self, target, source, hitData, b1, b2, b3, mi);
        t_inMultiHit = false;
    }
}

static bool __fastcall hkDecreaseHpNode(void* self, void* entity, int propModFn, float amount,
                                        float pct, bool ignoreInvinc, bool ignoreLifeLock, void* mi) {
    if (entity) TrackEntity(entity);
    if (IsPlayerEntity(entity) && (g_cfg.god_mode || g_cfg.unhittable || g_cfg.auto_dodge))
        return false;
    return oDecreaseHpNode(self, entity, propModFn, amount, pct, ignoreInvinc, ignoreLifeLock, mi);
}

static bool __fastcall hkDecreaseSpNode(void* self, void* entity, int propModFn, float amount,
                                        float pct, bool ignoreRatio, void* mi) {
    if (entity) TrackEntity(entity);
    if (g_cfg.instant_sp && IsPlayerEntity(entity))
        return false;
    return oDecreaseSpNode(self, entity, propModFn, amount, pct, ignoreRatio, mi);
}

static void __fastcall hkOnBeingHit(void* self, void* hitInfo, void* mi) {
    if (!self) { oOnBeingHit(self, hitInfo, mi); return; }
    void* props = nullptr;
    SafeReadPtr(self, 0x50, &props);
    if (IsPlayerPropsPtr(props)) {
        if (g_cfg.auto_parry) TriggerParryAssist();
        else if (g_cfg.auto_dodge) TriggerDodgeDash();
        if (g_cfg.god_mode || g_cfg.unhittable) return;
    }
    oOnBeingHit(self, hitInfo, mi);
}

static void __fastcall hkBeHit(void* self, void* hitInfo, void* mi) {
    if (!self) { oBeHit(self, hitInfo, mi); return; }
    void* props = nullptr;
    SafeReadPtr(self, 0x50, &props);
    bool isMe = IsPlayerPropsPtr(props);
    if (isMe) {
        if (g_cfg.auto_parry) TriggerParryAssist();
        else if (g_cfg.auto_dodge) TriggerDodgeDash();
        if (g_cfg.god_mode || g_cfg.unhittable) return;
    }
    oBeHit(self, hitInfo, mi);
    int camp = SafeGetFighterCamp(self);
    if (!isMe && IsEnemyCamp(camp) && !t_inMultiHit && g_cfg.multi_hit) {
        t_inMultiHit = true;
        int extra = g_cfg.multi_hit_count - 1;
        for (int i = 0; i < extra && i < 20; ++i)
            oBeHit(self, hitInfo, mi);
        t_inMultiHit = false;
    }
}

// --- Property Modifier Rules (Godmode, Sprint, SP, Ult, Crit, Resist, Damage Mult) ---
static void ApplyPropModRules(bool isPlayer, int prop, int modFunc, double& val1) {
    if (isPlayer) {
        if ((g_cfg.god_mode || g_cfg.unhittable) && prop == 0 /*CurHP*/) {
            if (modFunc == 1 && val1 < 0.0) val1 = 0.0;
        }
        if (g_cfg.no_sprint_cd && (prop == 25 || prop == 569) && modFunc == 1 && val1 < 0.0)
            val1 = 0.0;
        if (g_cfg.instant_sp && prop == 7 && modFunc == 1) {
            if (val1 < 0.0) val1 = 0.0;
            else if (val1 > 0.0) val1 = 120.0;
        }
        if (g_cfg.instant_ult && prop == 59 && modFunc == 1) {
            if (val1 < 0.0) val1 = 0.0;
            else if (val1 > 0.0) val1 = 3000.0;
        }
        if (g_cfg.infinite_assist && (prop == 588 || prop == 25) && modFunc == 1 && val1 < 0.0)
            val1 = 0.0;
        if (g_cfg.always_crit && (prop == 4 || prop == 563) && val1 < 10000.0)
            val1 = 10000.0;
    } else {
        if (g_cfg.dmg_mult_enabled && prop == 0 && modFunc == 1 && val1 < 0.0)
            val1 *= (double)g_cfg.dmg_multiplier;
        if (g_cfg.always_stun && prop == 11 && modFunc == 1 && val1 > 0.0)
            val1 = 100000.0;
        if (g_cfg.always_crit && (prop == 23 || prop == 24 || prop == 564 || prop == 566))
            val1 = 0.0;
    }
}

static double __fastcall hkModifyProp(void* self, int prop, void* nameStr, int modFunc,
                                      double val1, double val2, void* mi) {
    if (self) {
        int camp = 0;
        SafeReadInt(self, 0xB0, &camp);
        TrackFighter(self, camp);
        bool isPlayer = IsPlayerSideFighter(self, camp);
        ApplyPropModRules(isPlayer, prop, modFunc, val1);
    }
    return oModifyProp(self, prop, nameStr, modFunc, val1, val2, mi);
}

static double __fastcall hkPropModKBF(void* self, int prop, void* nameStr, int modFunc,
                                      double val1, double val2, void* mi) {
    if (self) ApplyPropModRules(IsPlayerSideFighter(self, 5), prop, modFunc, val1);
    return oPropModKBF(self, prop, nameStr, modFunc, val1, val2, mi);
}

static double __fastcall hkKbfModProp4(void* self, int prop, void* nameStr, int modFunc, double val1, void* mi) {
    if (self) ApplyPropModRules(IsPlayerPropsPtr(self), prop, modFunc, val1);
    return oKbfModProp4(self, prop, nameStr, modFunc, val1, mi);
}

static double __fastcall hkKbfPropModMain(void* self, int prop, void* nameStr, int modFunc, double val1, void* mi) {
    if (self) {
        bool isPlayer = IsPlayerPropsPtr(self);
        ApplyPropModRules(isPlayer, prop, modFunc, val1);
        if (!isPlayer && prop == 0 /*CurHP*/ && modFunc == 1 /*Add*/ && val1 < 0.0) {
            if (g_cfg.one_shot_kill) {
                val1 = -99999999.0;
            } else if (!t_inMultiHit && g_cfg.multi_hit && g_cfg.multi_hit_count > 1) {
                t_inMultiHit = true;
                int extra = g_cfg.multi_hit_count - 1;
                for (int i = 0; i < extra && i < 20; ++i)
                    oKbfPropModMain(self, prop, nameStr, modFunc, val1, mi);
                t_inMultiHit = false;
            }
        }
    }
    return oKbfPropModMain(self, prop, nameStr, modFunc, val1, mi);
}

static double __fastcall hkKbfPropModInner(void* self, void* ecl, int prop, void* nameStr, int modFunc, double val1, void* mi) {
    if (self) ApplyPropModRules(IsPlayerPropsPtr(self), prop, modFunc, val1);
    return oKbfPropModInner(self, ecl, prop, nameStr, modFunc, val1, mi);
}

// ============================================================
// Invisible (Stealth — Alert nodes + AlertFilter + HatredLine)
// TaskStatus: Failure=1, Success=2
// ============================================================
static int __fastcall hkAlertSetOnUpdate(void* self, void* mi) {
    if (g_cfg.invisible) return 1; // Failure
    return oAlertSetOnUpdate(self, mi);
}
static int __fastcall hkAlertHoldOnUpdate(void* self, void* mi) {
    if (g_cfg.invisible) return 1;
    return oAlertHoldOnUpdate(self, mi);
}
static int __fastcall hkAlertWriteOnUpdate(void* self, void* mi) {
    if (g_cfg.invisible) return 1;
    return oAlertWriteOnUpdate(self, mi);
}
static bool __fastcall hkAlertFilterPass(void* self, void* owner, void* target, void* a, void* b, void* c, void* d, void* mi) {
    if (g_cfg.invisible && IsPlayerEntity(target)) return false;
    return oAlertFilterPass(self, owner, target, a, b, c, d, mi);
}
static void __fastcall hkHatredTickLine(void* self, void* mi) {
    if (g_cfg.invisible) return;
    oHatredTickLine(self, mi);
}

// ============================================================
// Enemy AI + World Cheats + Enemy ESP + Main-Thread Dispatcher
// ============================================================
static void __fastcall hkSetAIActive(void* entity, bool active, int flag, void* mi) {
    if (entity) TrackEntity(entity);
    if ((g_cfg.dumb_enemies || g_cfg.freeze_enemies) && active && IsEnemyEntity(entity))
        active = false;
    oSetAIActive(entity, active, flag, mi);
}

static void ApplyPlayerCombatMods() {
    if (!g_inBattle) return;

    if (g_playerOg && g_gaBase && Offsets::RVA_Og_SetInvinc && (g_cfg.god_mode || g_cfg.unhittable)) {
        ((tOgSetInvincFn)(g_gaBase + Offsets::RVA_Og_SetInvinc))(g_playerOg, 1, nullptr);
    }

    if (g_playerProps && oKbfPropModMain) {
        if ((g_cfg.god_mode || g_cfg.unhittable) && Offsets::RVA_KBF_GetProp && g_gaBase) {
            double maxHp = ((tGetPropFn)(g_gaBase + Offsets::RVA_KBF_GetProp))(g_playerProps, 1 /*MaxHP*/, nullptr, nullptr);
            if (maxHp > 0.0)
                oKbfPropModMain(g_playerProps, 0 /*CurHP*/, nullptr, 3 /*Replace*/, maxHp, nullptr);
        }
        if (g_cfg.instant_sp)
            oKbfPropModMain(g_playerProps, 7 /*CurSP*/, nullptr, 3 /*Replace*/, 120.0, nullptr);
        if (g_cfg.instant_ult)
            oKbfPropModMain(g_playerProps, 59 /*CurIndividualFever*/, nullptr, 3 /*Replace*/, 3000.0, nullptr);
        if (g_cfg.infinite_assist)
            oKbfPropModMain(g_playerProps, 588 /*CurRp*/, nullptr, 3 /*Replace*/, 6.0, nullptr);
        if (g_cfg.no_sprint_cd) {
            oKbfPropModMain(g_playerProps, 25  /*CurEndurance*/, nullptr, 3 /*Replace*/, 100.0, nullptr);
            oKbfPropModMain(g_playerProps, 569 /*Endurance_Battle*/, nullptr, 3 /*Replace*/, 100.0, nullptr);
        }
        if (g_cfg.always_crit) {
            oKbfPropModMain(g_playerProps, 4   /*Crit*/, nullptr, 3 /*Replace*/, 10000.0, nullptr);
            oKbfPropModMain(g_playerProps, 563 /*Crit_Battle*/, nullptr, 3 /*Replace*/, 10000.0, nullptr);
        }
        if (g_cfg.element_changer) {
            int dmgElem = 200, spec = 0, varEl = 0;
            MapSelectedElement(g_cfg.selected_element, dmgElem, spec, varEl);
            double anomRatio = g_cfg.fast_anomaly ? (double)g_cfg.anomaly_multiplier : 2.5;
            double anomPow   = g_cfg.fast_anomaly ? (400.0 * (double)g_cfg.anomaly_multiplier) : 600.0;
            oKbfPropModMain(g_playerProps, 48  /*AddedElementAccumulationRatio*/, nullptr, 3, anomRatio, nullptr);
            oKbfPropModMain(g_playerProps, 578 /*AddedElementAccumulationRatio_Battle*/, nullptr, 3, anomRatio, nullptr);
            int elemProp = 51;
            if (dmgElem == 201) elemProp = 52;
            else if (dmgElem == 202) elemProp = 53;
            else if (dmgElem == 203) elemProp = 54;
            else if (dmgElem == 205) elemProp = 55;
            else if (dmgElem == 204) elemProp = 67;
            oKbfPropModMain(g_playerProps, elemProp, nullptr, 3, 2.0, nullptr);
            oKbfPropModMain(g_playerProps, 50  /*ElementAbnormalPower*/, nullptr, 3, anomPow, nullptr);
            oKbfPropModMain(g_playerProps, 579 /*ElementAbnormalPower_Battle*/, nullptr, 3, anomPow, nullptr);
        } else if (g_cfg.fast_anomaly) {
            oKbfPropModMain(g_playerProps, 48  /*AddedElementAccumulationRatio*/, nullptr, 3, (double)g_cfg.anomaly_multiplier, nullptr);
            oKbfPropModMain(g_playerProps, 578 /*AddedElementAccumulationRatio_Battle*/, nullptr, 3, (double)g_cfg.anomaly_multiplier, nullptr);
        }
    }

    if (g_hackSys && g_gaBase) {
        static bool s_wasInvinc = false;
        bool wantInvinc = (g_cfg.invisible || g_cfg.god_mode || g_cfg.unhittable || g_cfg.auto_dodge);
        if (wantInvinc) {
            s_wasInvinc = true;
            if (Offsets::RVA_Hack_SetInvincible)
                ((tSetInvincFn)(g_gaBase + Offsets::RVA_Hack_SetInvincible))(g_hackSys, true, nullptr);
            if (g_cfg.invisible && Offsets::RVA_Hack_ClearAlert)
                ((tVoidMethodFn)(g_gaBase + Offsets::RVA_Hack_ClearAlert))(g_hackSys, nullptr);
        } else if (s_wasInvinc) {
            s_wasInvinc = false;
            if (Offsets::RVA_Hack_SetInvincible)
                ((tSetInvincFn)(g_gaBase + Offsets::RVA_Hack_SetInvincible))(g_hackSys, false, nullptr);
        }
    }
}

static void ApplyEnemyWorldCheats() {
    if (!g_inBattle) return;
    ULONGLONG now = GetTickCount64();

    static ULONGLONG lastEnum = 0;
    if (now - lastEnum >= 250) {
        lastEnum = now;
        EnumerateSceneEntities();
    }

    Vec3 pPos = { 0.f, 0.f, 0.f };
    bool hasPPos = false;
    if (g_playerTransform && g_gaBase && Offsets::RVA_Transform_GetPosition) {
        pPos = ((tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition))(g_playerTransform, nullptr);
        hasPPos = true;
    } else if (g_playerFighter) {
        hasPPos = SafeReadVec3(g_playerFighter, 0xDC, &pPos);
    }

    Vec3 vacTargetPos = pPos;
    if (hasPPos && g_cfg.mob_vacuum) {
        Vec3 fwd{}, right{};
        GetCameraBasis(fwd, right);
        float lenXZ = sqrtf(fwd.x * fwd.x + fwd.z * fwd.z);
        if (lenXZ > 0.001f) {
            vacTargetPos.x += (fwd.x / lenXZ) * g_cfg.mob_vacuum_dist;
            vacTargetPos.z += (fwd.z / lenXZ) * g_cfg.mob_vacuum_dist;
        }
    }

    static ULONGLONG lastVac = 0;
    bool doVac = hasPPos && g_cfg.mob_vacuum && (now - lastVac >= (ULONGLONG)(g_cfg.mob_vacuum_iv * 1000.0f));
    if (doVac) lastVac = now;

    auto fnGetPos = (g_gaBase && Offsets::RVA_Transform_GetPosition) ? (tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition) : nullptr;
    auto fnSetPos = oTransformSetPos ? oTransformSetPos : ((g_gaBase && Offsets::RVA_Transform_SetPosition) ? (tSetVector3Fn)(g_gaBase + Offsets::RVA_Transform_SetPosition) : nullptr);

    AcquireSRWLockExclusive(&g_entityLock);
    for (auto& te : g_trackedEntities) {
        if (now - te.lastSeen > 10000 || !te.ent || !SafeEntityIsValid(te.ent)) continue;
        if (te.entType != 2 && te.entType != 4) continue;
        if (te.ent == g_controlledMonsterEntity) continue;

        bool wantAIDisable = (g_cfg.dumb_enemies || g_cfg.freeze_enemies);
        if (wantAIDisable && !te.aiDisabled && oSetAIActive) {
            te.aiDisabled = true;
            oSetAIActive(te.ent, false, 0, nullptr);
        } else if (!wantAIDisable && te.aiDisabled && oSetAIActive) {
            te.aiDisabled = false;
            oSetAIActive(te.ent, true, 0, nullptr);
        }

        if (g_cfg.always_crit && te.props && oKbfPropModMain) {
            oKbfPropModMain(te.props, 23  /*BreakResist*/, nullptr, 3, 0.0, nullptr);
            oKbfPropModMain(g_playerProps ? te.props : te.props, 24  /*Defence*/, nullptr, 3, 0.0, nullptr);
            oKbfPropModMain(te.props, 566 /*Defence_Battle*/, nullptr, 3, 0.0, nullptr);
        }

        void* mTf = nullptr;
        SafeReadPtr(te.ent, 0x40, &mTf);

        if (doVac) {
            if (g_cfg.freeze_enemies) {
                te.frozenPos    = vacTargetPos;
                te.hasFrozenPos = true;
            }
            t_inOurFlyWrite = true;
            if (mTf && fnSetPos)
                fnSetPos(mTf, &vacTargetPos, nullptr);
            if (g_gaBase && Offsets::RVA_Fly_TeleportToPos)
                ((tTeleportPosFn)(g_gaBase + Offsets::RVA_Fly_TeleportToPos))(te.ent, &vacTargetPos, 0.0f, nullptr, nullptr);
            t_inOurFlyWrite = false;
        }

        if (g_cfg.freeze_enemies) {
            if (!te.hasFrozenPos && mTf && fnGetPos) {
                te.frozenPos    = fnGetPos(mTf, nullptr);
                te.hasFrozenPos = true;
            }
            if (te.hasFrozenPos && mTf && fnSetPos) {
                t_inOurFlyWrite = true;
                fnSetPos(mTf, &te.frozenPos, nullptr);
                t_inOurFlyWrite = false;
            }
            if (te.animCtrl && oPhysMoveCtrlSetSpd) oPhysMoveCtrlSetSpd(te.animCtrl, 0.0f, nullptr);
            if (te.unityAnim && oAnimatorSetSpeed)  oAnimatorSetSpeed(te.unityAnim, 0.0f, nullptr);
        } else if (te.hasFrozenPos) {
            te.hasFrozenPos = false;
            if (te.animCtrl && oPhysMoveCtrlSetSpd) oPhysMoveCtrlSetSpd(te.animCtrl, 1.0f, nullptr);
            if (te.unityAnim && oAnimatorSetSpeed)  oAnimatorSetSpeed(te.unityAnim, 1.0f, nullptr);
        }

        if (g_cfg.kill_aura && hasPPos && te.props && oKbfPropModMain && (now - te.lastKill >= 200)) {
            if (mTf && fnGetPos) {
                Vec3 mPos = fnGetPos(mTf, nullptr);
                float dx = mPos.x - pPos.x, dy = mPos.y - pPos.y, dz = mPos.z - pPos.z;
                if (dx * dx + dy * dy + dz * dz <= g_cfg.kill_aura_range * g_cfg.kill_aura_range) {
                    te.lastKill = now;
                    double maxHp = 99999999.0;
                    if (Offsets::RVA_KBF_GetProp)
                        maxHp = ((tGetPropFn)(g_gaBase + Offsets::RVA_KBF_GetProp))(te.props, 1 /*MaxHP*/, nullptr, nullptr);
                    if (maxHp <= 0.0) maxHp = 99999999.0;
                    oKbfPropModMain(te.props, 0 /*CurHP*/, nullptr, 1 /*Add*/, -maxHp, nullptr);
                    oKbfPropModMain(te.props, 0 /*CurHP*/, nullptr, 3 /*Replace*/, 0.0, nullptr);
                }
            }
        }
    }

    if (g_playerFighter) {
        for (auto& tf : g_trackedFighters) {
            if (now - tf.lastSeen > 6000 || !IsEnemyCamp(tf.camp) || !tf.ptr) continue;
            if (g_cfg.kill_aura && oModifyProp && (now - tf.lastKill >= 200)) {
                Vec3 mPos{};
                if (SafeReadVec3(tf.ptr, 0xDC, &mPos)) {
                    float dx = mPos.x - pPos.x, dy = mPos.y - pPos.y, dz = mPos.z - pPos.z;
                    float range = g_cfg.kill_aura_range;
                    if (dx * dx + dy * dy + dz * dz <= range * range) {
                        tf.lastKill = now;
                        oModifyProp(tf.ptr, 0 /*CurHP*/, nullptr, 1 /*Add*/, -99999999.0, 0.0, nullptr);
                        oModifyProp(tf.ptr, 0 /*CurHP*/, nullptr, 3 /*Replace*/, 0.0, 0.0, nullptr);
                    }
                }
            }
            if (doVac && oFighterSetPos) {
                t_inOurFlyWrite = true;
                oFighterSetPos(tf.ptr, &vacTargetPos, nullptr);
                t_inOurFlyWrite = false;
            }
        }
    }
    ReleaseSRWLockExclusive(&g_entityLock);
}

static void UpdateEnemyEspCache() {
    if (!g_cfg.enemy_esp || !g_inBattle || !g_gaBase ||
        !Offsets::RVA_Camera_GetMain || !Offsets::RVA_Camera_WorldToScreen || !Offsets::RVA_Transform_GetPosition) {
        AcquireSRWLockExclusive(&g_espLock);
        g_espBoxes.clear();
        ReleaseSRWLockExclusive(&g_espLock);
        return;
    }

    void* cam = ((tGetMainCamFn)(g_gaBase + Offsets::RVA_Camera_GetMain))(nullptr);
    if (!cam) return;

    auto fnW2S    = (tWorldToScreenFn)(g_gaBase + Offsets::RVA_Camera_WorldToScreen);
    auto fnGetPos = (tGetVec3RetFn)(g_gaBase + Offsets::RVA_Transform_GetPosition);
    auto fnGetProp = Offsets::RVA_KBF_GetProp ? (tGetPropFn)(g_gaBase + Offsets::RVA_KBF_GetProp) : nullptr;

    Vec3 pPos = { 0.f, 0.f, 0.f };
    if (g_playerTransform) pPos = fnGetPos(g_playerTransform, nullptr);

    RECT rc{};
    float scrH = 1080.0f;
    if (GetClientRect(GetActiveWindow(), &rc) && (rc.bottom - rc.top) > 100)
        scrH = (float)(rc.bottom - rc.top);

    std::vector<EspBoxData> out;
    ULONGLONG now = GetTickCount64();

    AcquireSRWLockShared(&g_entityLock);
    for (const auto& te : g_trackedEntities) {
        if (now - te.lastSeen > 8000 || (te.entType != 2 && te.entType != 4)) continue;
        if (!te.ent || !SafeEntityIsValid(te.ent)) continue;
        void* mTf = nullptr;
        if (!SafeReadPtr(te.ent, 0x40, &mTf) || !mTf) continue;

        Vec3 feet = fnGetPos(mTf, nullptr);
        Vec3 head = { feet.x, feet.y + 1.9f, feet.z };

        Vec3 sFeet = fnW2S(cam, &feet, nullptr);
        Vec3 sHead = fnW2S(cam, &head, nullptr);
        if (sFeet.z <= 0.1f || sHead.z <= 0.1f) continue;

        float yBot = scrH - sFeet.y;
        float yTop = scrH - sHead.y;
        float boxH = fabsf(yBot - yTop);
        if (boxH < 8.0f) boxH = 8.0f;
        float boxW = boxH * 0.55f;

        EspBoxData box{};
        box.x1       = sHead.x - boxW * 0.5f;
        box.x2       = sHead.x + boxW * 0.5f;
        box.y1       = (yTop < yBot) ? yTop : yBot;
        box.y2       = (yTop < yBot) ? yBot : yTop;
        box.entityId = te.entityId;
        float dx = feet.x - pPos.x, dy = feet.y - pPos.y, dz = feet.z - pPos.z;
        box.distMeters = sqrtf(dx * dx + dy * dy + dz * dz);
        box.hpRatio    = 1.0f;
        box.stunRatio  = 0.0f;
        if (te.props && fnGetProp) {
            double curHp   = fnGetProp(te.props, 0 /*CurHP*/, nullptr, nullptr);
            double maxHp   = fnGetProp(te.props, 1 /*MaxHP*/, nullptr, nullptr);
            double curStun = fnGetProp(te.props, 11 /*CurStun*/, nullptr, nullptr);
            double maxStun = fnGetProp(te.props, 12 /*MaxStun*/, nullptr, nullptr);
            box.curHp = curHp;
            box.maxHp = maxHp;
            if (maxHp > 0.0)   box.hpRatio   = (float)std::clamp(curHp / maxHp, 0.0, 1.0);
            if (maxStun > 0.0) box.stunRatio = (float)std::clamp(curStun / maxStun, 0.0, 1.0);
        }
        out.push_back(box);
    }
    ReleaseSRWLockShared(&g_entityLock);

    AcquireSRWLockExclusive(&g_espLock);
    g_espBoxes.swap(out);
    ReleaseSRWLockExclusive(&g_espLock);
}

static void ApplyLiveSettings();

static void RunMainThreadTasks() {
    static ULONGLONG lastRunTick = 0;
    ULONGLONG now = GetTickCount64();
    if (now - lastRunTick < 8) return; // max once per frame across PushCamState / InLevelMainUpdate / BattleRegion
    lastRunTick = now;

    ApplyLiveSettings();
    UpdatePlayerTransform();
    ApplyFly();
    ApplyPlayerSpeed();
    ApplyTeleportToQuest();

    if (g_cfg.fun_scan_trigger)          QueryMonsterDB();
    if (g_cfg.fun_spawn_only_trigger)    SpawnSelectedEnemy(false);
    if (g_cfg.fun_transform_trigger)     SpawnSelectedEnemy(true);
    if (g_cfg.fun_return_player_trig)    ReturnToPlayer();
    if (g_cfg.fun_rescan_attacks_trig)   RescanSelectedEntityAttacks();
    if (g_cfg.fun_trigger_attack)        DoEntityAction();

    if (g_inBattle && (GetTickCount64() - g_lastBattleTick > 2500)) {
        g_inBattle = false;
        g_controlledMonsterEntity = nullptr;
        g_cfg.fun_transform_active  = false;
        AcquireSRWLockExclusive(&g_entityLock);
        g_trackedEntities.clear();
        g_trackedFighters.clear();
        ReleaseSRWLockExclusive(&g_entityLock);
        g_trackedBees.clear();
        AcquireSRWLockExclusive(&g_espLock);
        g_espBoxes.clear();
        ReleaseSRWLockExclusive(&g_espLock);
        g_playerFighter  = nullptr;
        g_playerProps    = nullptr;
        g_playerAnimCtrl = nullptr;
        g_playerAnimator = nullptr;
        g_playerOg       = nullptr;
    }

    ApplyPlayerCombatMods();
    ApplyAutoParryDodgeTick();
    ApplyEnemyWorldCheats();
    UpdateEnemyEspCache();
}

static void __fastcall hkBehaviorTick(void* self, void* bTree, void* mi) {
    if ((g_cfg.dumb_enemies || g_cfg.freeze_enemies) && IsEnemyBehaviorTree(bTree))
        return;
    oBehaviorTick(self, bTree, mi);
}

static void __fastcall hkBehaviorFixedTick(void* self, void* bTree, void* mi) {
    if ((g_cfg.dumb_enemies || g_cfg.freeze_enemies) && IsEnemyBehaviorTree(bTree))
        return;
    oBehaviorFixedTick(self, bTree, mi);
}

static void __fastcall hkBattleRegionUpdate(void* self, void* mi) {
    oBattleRegionUpdate(self, mi);
    if (!g_battleCtrl) g_battleCtrl = self;
    g_inBattle       = true;
    g_lastBattleTick = GetTickCount64();

    if (g_cfg.instant_win_trig) {
        g_cfg.instant_win_trig = false;
        if (g_battleCtrl && oBattleEnd)
            oBattleEnd(g_battleCtrl, true, nullptr);
        if (g_gaBase && Offsets::RVA_Win_LevelEndStatic)
            ((tLevelEndStatFn)(g_gaBase + Offsets::RVA_Win_LevelEndStatic))(true, true, 0.0f, false, nullptr, nullptr);
        if (g_hadalSettleSys && g_gaBase && Offsets::RVA_Win_HadalBeginEnd)
            ((tBossBeginEndFn)(g_gaBase + Offsets::RVA_Win_HadalBeginEnd))(g_hadalSettleSys, true, nullptr);
        if (g_bossSettleSys && oBossBeginEnd)
            oBossBeginEnd(g_bossSettleSys, true, nullptr);
        if (g_gaBase && Offsets::RVA_Win_RequestDungeonEnd)
            ((tEndDungeonFn)(g_gaBase + Offsets::RVA_Win_RequestDungeonEnd))(true, nullptr, nullptr, nullptr);
        if (g_levelEndNode && oLevelEndInv)
            oLevelEndInv(g_levelEndNode, true, 0, false, 0.0f, false, nullptr);
        if (g_gaBase && Offsets::RVA_InstantWin)
            ((tEndDungeonFn)(g_gaBase + Offsets::RVA_InstantWin))(true, nullptr, nullptr, nullptr);
        DexExplorer::Log(DexExplorer::LogLevel::Hook, "Triggered Instant Win");
    }

    RunMainThreadTasks();
}

static void __fastcall hkFighterSetPos(void* self, const Vec3* pos, void* mi) {
    if (self && pos && !t_inOurFlyWrite) {
        int camp = 0;
        SafeReadInt(self, 0xB0, &camp);
        TrackFighter(self, camp);
        if (IsEnemyCamp(camp)) {
            if (g_cfg.freeze_enemies) return;
            if (g_cfg.mob_vacuum && g_playerFighter) {
                Vec3 pPos{};
                if (SafeReadVec3(g_playerFighter, 0xDC, &pPos)) {
                    oFighterSetPos(self, &pPos, mi);
                    return;
                }
            }
        } else if (g_cfg.noclip && self == g_playerFighter) {
            return;
        }
    }
    oFighterSetPos(self, pos, mi);
}

// ============================================================
// UID Changer (remembers & reverts original UID cleanly)
// ============================================================
static std::string g_uidOriginal;
static bool        g_uidHadOriginal = false;
static bool        g_uidWasOn       = false;
static void*       g_lastUidCtrl    = nullptr;

static void RememberOriginalUid(const wchar_t* ws, int len) {
    if (g_uidHadOriginal || len <= 0 || len > 64) return;
    char buf[192] = {};
    WideCharToMultiByte(CP_UTF8, 0, ws, len, buf, sizeof(buf) - 1, nullptr, nullptr);
    std::string s(buf);
    if (s.find("UID") != std::string::npos) {
        g_uidOriginal = s;
        g_uidHadOriginal = true;
    }
}

static void RestoreOriginalUidView() {
    if (!g_uidHadOriginal || !g_lastUidCtrl) return;
    void* view = nullptr;
    if (!SafeReadPtr(g_lastUidCtrl, 0x318, &view) || !view) return;
    void* uidTxt = nullptr;
    if (!SafeReadPtr(view, 0x70, &uidTxt) || !uidTxt) return;
    void* s = TryMakeIl2CppStringRaw(g_uidOriginal.c_str(), (int)g_uidOriginal.size());
    if (s) TryWriteUidTextViaVtable(uidTxt, s);
    if (oUidUpdateInfo)      TryCallVoidMethodRaw((void*)oUidUpdateInfo, g_lastUidCtrl);
    else if (oUidTipsRefresh) TryCallVoidMethodRaw((void*)oUidTipsRefresh, g_lastUidCtrl);
    g_uidHadOriginal = false;
    g_uidOriginal.clear();
}

static void* MakeCustomUidIl2CppString(bool withPrefix) {
    if (!g_gaBase || !Offsets::RVA_String_FastAlloc) return nullptr;
    std::wstring newUid(g_cfg.custom_uid, g_cfg.custom_uid + strlen(g_cfg.custom_uid));
    std::wstring full = withPrefix ? (L"UID: " + newUid) : newUid;
    void* newStr = ((tFastAllocStrFn)(g_gaBase + Offsets::RVA_String_FastAlloc))((int)full.size(), nullptr);
    if (newStr) memcpy((void*)((uintptr_t)newStr + 0x14), full.c_str(), full.size() * sizeof(wchar_t));
    return newStr;
}

static void __fastcall hkSetText(void* self, void* strObj, void* mi) {
    if (!g_cfg.uid_changer && strObj) {
        int len = 0;
        if (SafeReadInt(strObj, 0x10, &len) && len >= 4 && len < 64)
            RememberOriginalUid((const wchar_t*)((uintptr_t)strObj + 0x14), len);
    }
    if (g_cfg.uid_changer && strObj && g_gaBase && Offsets::RVA_String_FastAlloc) {
        int len = 0;
        if (SafeReadInt(strObj, 0x10, &len) && len >= 4 && len < 64) {
            const wchar_t* ws = (const wchar_t*)((uintptr_t)strObj + 0x14);
            std::wstring s(ws, len);
            if (s.find(L"UID") != std::wstring::npos) {
                if (void* newStr = MakeCustomUidIl2CppString(true)) {
                    oSetText(self, newStr, mi);
                    return;
                }
            }
        }
    }
    oSetText(self, strObj, mi);
}

static void* __fastcall hkUidGetShown(void* self, void* mi) {
    if (g_cfg.uid_changer) {
        if (void* s = MakeCustomUidIl2CppString(true)) return s;
    }
    void* orig = oUidGetShown(self, mi);
    if (!g_cfg.uid_changer && orig && !g_uidHadOriginal) {
        int len = 0;
        if (SafeReadInt(orig, 0x10, &len) && len > 0 && len < 64)
            RememberOriginalUid((const wchar_t*)((uintptr_t)orig + 0x14), len);
    }
    return orig;
}

static void ApplyCustomUidToView(void* ctrl) {
    if (!g_cfg.uid_changer || !ctrl) return;
    void* view = nullptr;
    if (!SafeReadPtr(ctrl, 0x318, &view) || !view) return;
    void* uidTxt = nullptr;
    if (!SafeReadPtr(view, 0x70, &uidTxt) || !uidTxt) return;
    if (void* s = MakeCustomUidIl2CppString(true))
        TryWriteUidTextViaVtable(uidTxt, s);
}

static void __fastcall hkUidUpdateInfo(void* self, void* mi) {
    oUidUpdateInfo(self, mi);
    ApplyCustomUidToView(self);
}
static void __fastcall hkUidTipsRefresh(void* self, void* mi) {
    oUidTipsRefresh(self, mi);
    ApplyCustomUidToView(self);
}
static void __fastcall hkUidTipsUpdate(void* self, void* mi) {
    oUidTipsUpdate(self, mi);
    if (self) g_lastUidCtrl = self;
    if (g_uidWasOn && !g_cfg.uid_changer) {
        g_uidWasOn = false;
        RestoreOriginalUidView();
    } else if (g_cfg.uid_changer) {
        g_uidWasOn = true;
    }
    static ULONGLONG lastUidTick = 0;
    ULONGLONG now = GetTickCount64();
    if (now - lastUidTick >= 250) {
        lastUidTick = now;
        if (g_cfg.uid_changer) ApplyCustomUidToView(self);
    }
}

// ============================================================
// Outfits / Skins Unlock (Proxy PKPBBDALPCF + Agent PFHAKLNCKDF + RoleCard)
// ============================================================
static void* g_skinSwitchCtrl   = nullptr;
static void* g_proxySkinMgr     = nullptr;
static void* g_skinMgr          = nullptr;
static int   g_lastEquipSkinId  = 0;
static int   g_localProxySkinId = 0;
static std::unordered_map<uint32_t, uint32_t> g_agentEquippedSkinId;
static std::unordered_map<uint32_t, void*>    g_agentEquippedSkinObj;

static void __fastcall hkSkinCtrlRefresh(void* self, void* args, void* mi) {
    if (self) g_skinSwitchCtrl = self;
    oSkinCtrlRefresh(self, args, mi);
}
static void __fastcall hkSkinRefreshBtn(void* self, void* mi) {
    if (self) g_skinSwitchCtrl = self;
    oSkinRefreshBtn(self, mi);
}
static int __fastcall hkSkinGetStatus(void* self, uint64_t skinKey, void* mi) {
    if (self) g_proxySkinMgr = self;
    if (g_cfg.unlock_all_skins) return 2; // KKFLLLGJFBI::Owned
    return oSkinGetStatus(self, skinKey, mi);
}
static int __fastcall hkSkinGetStatusInt(void* self, int skinId, void* mi) {
    if (self) g_proxySkinMgr = self;
    if (g_cfg.unlock_all_skins) return 2; // KKFLLLGJFBI::Owned
    return oSkinGetStatusInt(self, skinId, mi);
}
static bool __fastcall hkSkinCheckUnlockInt(void* self, int skinId, bool b, void* mi) {
    if (self) g_proxySkinMgr = self;
    if (g_cfg.unlock_all_skins) return true;
    return oSkinCheckUnlockInt(self, skinId, b, mi);
}
static bool __fastcall hkSkinCheckAvatarUnl(void* self, uint64_t skinKey, void* mi) {
    if (self) g_proxySkinMgr = self;
    if (g_cfg.unlock_all_skins) return true;
    return oSkinCheckAvatarUnl(self, skinKey, mi);
}
static bool __fastcall hkSkinCheckTrialOrUnl(void* self, int skinId, void* mi) {
    if (self) g_proxySkinMgr = self;
    if (g_cfg.unlock_all_skins) return true;
    return oSkinCheckTrialOrUnl(self, skinId, mi);
}
static bool __fastcall hkSkinIsSkinGet(int itemId, void* mi) {
    if (g_cfg.unlock_all_skins) return true;
    return oSkinIsSkinGet(itemId, mi);
}
static bool __fastcall hkSkinIsOwned(void* self, int skinId, void* mi) {
    if (self) g_proxySkinMgr = self;
    if (g_cfg.unlock_all_skins) return true;
    return oSkinIsOwned(self, skinId, mi);
}
static bool __fastcall hkSkinIsOwnedObj(void* self, uint64_t skinKey, void* mi) {
    if (self) g_proxySkinMgr = self;
    if (g_cfg.unlock_all_skins) return true;
    return oSkinIsOwnedObj(self, skinKey, mi);
}
// NADBKOPIJJI checks currently EQUIPPED proxy outfit — returning true for all marks every outfit as equipped!
static bool __fastcall hkSkinIsOwnedObj2(void* self, uint64_t skinKey, void* mi) {
    if (self) g_proxySkinMgr = self;
    if (g_cfg.unlock_all_skins && g_localProxySkinId > 0) {
        int id = (int)(uint32_t)(skinKey & 0xFFFFFFFFULL);
        return (id == g_localProxySkinId);
    }
    return oSkinIsOwnedObj2(self, skinKey, mi);
}
static bool __fastcall hkSkinAllowEquip(void* self, uint64_t skinKey, void* mi) {
    if (g_cfg.unlock_all_skins) return true;
    return oSkinAllowEquip(self, skinKey, mi);
}
static int __fastcall hkSkinGetEquippedProxy(void* self, int partId, void* mi) {
    if (self) g_proxySkinMgr = self;
    if (g_cfg.unlock_all_skins && g_localProxySkinId > 0)
        return g_localProxySkinId;
    return oSkinGetEq1(self, partId, mi);
}
static int __fastcall hkSkinGetEquippedProxy2(void* self, int partId, void* mi) {
    if (self) g_proxySkinMgr = self;
    if (g_cfg.unlock_all_skins && g_localProxySkinId > 0)
        return g_localProxySkinId;
    return oSkinGetEq2(self, partId, mi);
}
static void __fastcall hkSkinChangeSkin(void* self, int skinId, void* mi) {
    if (g_cfg.unlock_all_skins && skinId > 0)
        g_localProxySkinId = skinId;
    oSkinChangeSkinFn(self, skinId, mi);
}
static void __fastcall hkSkinSendSave(void* self, uint64_t skinKey, void* unlockedAndEquippedList, void* mi) {
    if (g_cfg.unlock_all_skins) {
        int sid = (int)(uint32_t)(skinKey & 0xFFFFFFFFULL);
        bool ownedOrig = (g_proxySkinMgr && oSkinIsOwned) ? oSkinIsOwned(g_proxySkinMgr, sid, nullptr) : false;
        if (sid > 0 && !ownedOrig) {
            g_localProxySkinId = sid;
            if (self) SafeWriteInt(self, 0x434, sid);
            return; // Apply locally without server rejection
        }
    }
    oSkinSendSave(self, skinKey, unlockedAndEquippedList, mi);
}
static void __fastcall hkSkinEquipProxyRpc(void* self, int skinId, void* cbAction, void* mi) {
    if (self) g_proxySkinMgr = self;
    if (g_cfg.unlock_all_skins) {
        bool ownedOrig = oSkinIsOwned ? oSkinIsOwned(self, skinId, nullptr) : false;
        if (!ownedOrig) {
            g_localProxySkinId = skinId;
            if (cbAction) TryCallActionInvoke(cbAction);
            return;
        }
    }
    oSkinEquipProxyRpc(self, skinId, cbAction, mi);
}

// Agent Skins (PFHAKLNCKDF + GBMDGBOCCGA)
static bool __fastcall hkSkinMgrIsOwned(void* self, int skinId, void* mi) {
    if (self) g_skinMgr = self;
    if (g_cfg.unlock_all_skins) return true;
    return oSkinMgrIsOwned(self, skinId, mi);
}
static bool __fastcall hkSkinMgrCheck1(void* self, uint32_t a, uint32_t b, int32_t c, void* mi) {
    if (self) g_skinMgr = self;
    if (g_cfg.unlock_all_skins) return true;
    return oSkinMgrCheck1(self, a, b, c, mi);
}
static bool __fastcall hkSkinMgrCheck2(void* self, uint32_t a, void* mi) {
    if (self) g_skinMgr = self;
    if (g_cfg.unlock_all_skins) return true;
    return oSkinMgrCheck2(self, a, mi);
}
static bool __fastcall hkSkinMgrCheck3(void* self, uint32_t a, uint32_t b, void* mi) {
    if (self) g_skinMgr = self;
    if (g_cfg.unlock_all_skins) return true;
    return oSkinMgrCheck3(self, a, b, mi);
}
static bool __fastcall hkSkinMgrCheck4(void* self, void* mi) {
    if (self) g_skinMgr = self;
    if (g_cfg.unlock_all_skins) return true;
    return oSkinMgrCheck4(self, mi);
}
static void* __fastcall hkSkinMgrList(void* self, uint32_t avatarId, bool onlyOwned, bool onlyUnlocked, void* mi) {
    if (self) g_skinMgr = self;
    if (g_cfg.unlock_all_skins) {
        onlyOwned    = false;
        onlyUnlocked = false;
    }
    return oSkinMgrList(self, avatarId, onlyOwned, onlyUnlocked, mi);
}
static void* __fastcall hkSkinMgrFilter(void* self, void* list, bool onlyOwned, bool onlyUnlocked, void* mi) {
    if (self) g_skinMgr = self;
    if (g_cfg.unlock_all_skins) {
        onlyOwned    = false;
        onlyUnlocked = false;
    }
    return oSkinMgrFilter(self, list, onlyOwned, onlyUnlocked, mi);
}
static void __fastcall hkSkinMgrEquip(void* self, void* skinDataObj, void* cbAction, void* mi) {
    if (self) g_skinMgr = self;
    if (g_cfg.unlock_all_skins && skinDataObj) {
        int avatarId = 0, skinId = 0;
        SafeReadInt(skinDataObj, 0x78, &avatarId);
        SafeReadInt(skinDataObj, 0x88, &skinId);
        if (avatarId > 0 && skinId > 0) {
            g_agentEquippedSkinId[(uint32_t)avatarId]  = (uint32_t)skinId;
            g_agentEquippedSkinObj[(uint32_t)avatarId] = skinDataObj;
            g_lastEquipSkinId = skinId;
            bool ownedOrig = oSkinMgrIsOwned ? oSkinMgrIsOwned(self, skinId, nullptr) : false;
            if (!ownedOrig) {
                if (cbAction) TryCallActionInvoke(cbAction);
                return;
            }
        }
    }
    oSkinMgrEquip(self, skinDataObj, cbAction, mi);
}
static void* __fastcall hkSkinMgrGetCur(void* self, uint32_t avatarId, bool b, void* mi) {
    if (self) g_skinMgr = self;
    if (g_cfg.unlock_all_skins) {
        auto it = g_agentEquippedSkinObj.find(avatarId);
        if (it != g_agentEquippedSkinObj.end() && it->second)
            return it->second;
    }
    return oSkinMgrGetCur(self, avatarId, b, mi);
}
static uint32_t __fastcall hkSkinMgrGetId(void* self, uint32_t avatarId, void* mi) {
    if (self) g_skinMgr = self;
    if (g_cfg.unlock_all_skins) {
        auto it = g_agentEquippedSkinId.find(avatarId);
        if (it != g_agentEquippedSkinId.end() && it->second > 0)
            return it->second;
    }
    return oSkinMgrGetId(self, avatarId, mi);
}
static int __fastcall hkSkinMgrGetId2(void* self, int avatarId, bool b, void* mi) {
    if (self) g_skinMgr = self;
    if (g_cfg.unlock_all_skins) {
        auto it = g_agentEquippedSkinId.find((uint32_t)avatarId);
        if (it != g_agentEquippedSkinId.end() && it->second > 0)
            return (int)it->second;
    }
    return oSkinMgrGetId2(self, avatarId, b, mi);
}
static void __fastcall hkSkinInitAvatarData(void* self, int skinConfigId, int avatarConfigId, void* mi) {
    if (g_cfg.unlock_all_skins) {
        auto it = g_agentEquippedSkinId.find((uint32_t)avatarConfigId);
        if (it != g_agentEquippedSkinId.end() && it->second > 0)
            skinConfigId = (int)it->second;
        else if (g_cfg.forced_skin_id > 0)
            skinConfigId = g_cfg.forced_skin_id;
    }
    oSkinInitAvatarData(self, skinConfigId, avatarConfigId, mi);
}
static int __fastcall hkSkinDataGetState(void* self, bool b, void* mi) {
    if (g_cfg.unlock_all_skins) return 1; // HOCLIDLFNGK::Owned
    return oSkinDataGetState(self, b, mi);
}
static void __fastcall hkSkinCardRefresh1(void* self, void* ctx, void* mi) {
    if (g_cfg.unlock_all_skins && ctx) {
        SafeWriteBool(ctx, 0x30, true); // Context.Unlocked = true
        int sid = 0;
        if (SafeReadInt(ctx, 0x34, &sid) && sid > 0) g_lastEquipSkinId = sid;
    }
    oSkinCardRefresh1(self, ctx, mi);
}
static void __fastcall hkSkinCardRefresh2(void* self, void* ctx, void* mi) {
    if (g_cfg.unlock_all_skins && ctx)
        SafeWriteBool(ctx, 0x49, true); // AvatarFormContext.Unlocked = true
    oSkinCardRefresh2(self, ctx, mi);
}
static void __fastcall hkSkinSwitchTo(void* self, int skinId, void* mi) {
    if (self) g_skinSwitchCtrl = self;
    if (skinId > 0) g_lastEquipSkinId = skinId;
    oSkinSwitchTo(self, skinId, mi);
}
static void __fastcall hkSkinOnClickSwitch(void* self, void* mi) {
    if (self) g_skinSwitchCtrl = self;
    oSkinOnClickSwitch(self, mi);
    if (g_cfg.unlock_all_skins && g_lastEquipSkinId > 0 && g_skinSwitchCtrl && oSkinSwitchTo)
        oSkinSwitchTo(g_skinSwitchCtrl, g_lastEquipSkinId, nullptr);
}

// ============================================================
// Unlock All Agents (Role Select + Combat Lineup Select + TeamEdit)
// ============================================================
static bool __fastcall hkAgentIsUnlocked(void* self, void* avatarData, void* mi) {
    if (g_cfg.unlock_all_agents) return false; // AJLIMGMBDPO: true == locked
    return oAgentIsUnlocked(self, avatarData, mi);
}
static bool __fastcall hkAgentIsTrial(void* self, void* avatarData, void* mi) {
    if (g_cfg.unlock_all_agents) return false;
    return oAgentIsTrial(self, avatarData, mi);
}
static bool __fastcall hkAgentCanUse(void* self, void* avatarData, bool b, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oAgentCanUse(self, avatarData, b, mi);
}
static bool __fastcall hkAgentCheck1(void* self, void* avatarData, void* mi) {
    if (g_cfg.unlock_all_agents) return false;
    return oAgentCheck1(self, avatarData, mi);
}
static bool __fastcall hkAgentCheck2(void* self, void* avatarData, void* mi) {
    if (g_cfg.unlock_all_agents) return false;
    return oAgentCheck2(self, avatarData, mi);
}
static bool __fastcall hkAgentCheck3(void* self, void* avatarData, int idx, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oAgentCheck3(self, avatarData, idx, mi);
}
static bool __fastcall hkAgentCheck4(void* self, void* avatarData, int idx, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oAgentCheck4(self, avatarData, idx, mi);
}
static bool __fastcall hkRoleCollectUnowned(void* self, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oRoleCollectUnowned(self, mi);
}
static bool __fastcall hkRoleCanClick(void* self, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oRoleCanClick(self, mi);
}
static void __fastcall hkRoleInitList(void* self, int usage, void* selections, int selectType, int maxCount, bool collectNotOwned, void* mi) {
    if (g_cfg.unlock_all_agents) collectNotOwned = true;
    oRoleInitList(self, usage, selections, selectType, maxCount, collectNotOwned, mi);
}
static void __fastcall hkRoleBuildList(void* self, bool AFAHBOPGOEL, void* HFNMBOMOFFD, void* HHGIJMGENFK,
                                        bool MJHEMPENKDC, int JDKOMCKJANC, void* GEKEAKINOBB, void* BPBGDGFBCGD,
                                        bool CICNEIEFFII, void* mi) {
    if (g_cfg.unlock_all_agents) {
        AFAHBOPGOEL = true;  // Include unowned avatars in Lineup/Role list
        JDKOMCKJANC = 0;     // CEHMMOELJPI::None
        BPBGDGFBCGD = nullptr; // Clear blacklist
        if (self) {
            SafeWritePtr(self, 0x3A0, nullptr); // Clear custom select check handle
            void* ctx = nullptr;
            if (SafeReadPtr(self, 0x388, &ctx) && ctx) {
                SafeWritePtr(ctx, 0x60, nullptr); // avatarLockCheckFunc
                SafeWritePtr(ctx, 0x70, nullptr); // _customSelectCheckHandle
                SafeWritePtr(ctx, 0x90, nullptr); // whitelist
                SafeWritePtr(ctx, 0xA0, nullptr); // unselectableList
                SafeWritePtr(ctx, 0xA8, nullptr); // blacklist
                SafeWriteBool(ctx, 0x103, false); // checkReleaseTime
                SafeWriteInt(ctx, 0x104, 0);      // banSelfOwnedAvatarMode
            }
        }
    }
    oRoleBuildList(self, AFAHBOPGOEL, HFNMBOMOFFD, HHGIJMGENFK, MJHEMPENKDC, JDKOMCKJANC, GEKEAKINOBB, BPBGDGFBCGD, CICNEIEFFII, mi);
}
static void __fastcall hkRoleFilterItem(void* self, void* avatarData, void* p2, void* p3, void* mi) {
    oRoleFilterItem(self, avatarData, p2, p3, mi);
}
static bool __fastcall hkRoleCanUseRole(int roleId, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oRoleCanUseRole(roleId, mi);
}
static int __fastcall hkRoleTrialType(void* self, void* mi) {
    if (g_cfg.unlock_all_agents) return 0; // OLKCFIGGDNI::None (usable)
    return oRoleTrialType(self, mi);
}
static bool __fastcall hkLineupCheckReady(void* self, int slotIdx, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oLineupCheckReady(self, slotIdx, mi);
}
static bool __fastcall hkLineupCheck2(void* self, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oLineupCheck2(self, mi);
}
static void __fastcall hkLineupBeginBattle(void* self, void* data, void* mi) {
    oLineupBeginBattle(self, data, mi);
}
static bool __fastcall hkRoleMissionLock(int avatarId, void* mi) {
    if (g_cfg.unlock_all_agents) return false;
    return oRoleMissionLock(avatarId, mi);
}
static bool __fastcall hkLineupSlotLocked(void* self, int idx, void* mi) {
    if (g_cfg.unlock_all_agents) return false;
    return oLineupSlotLocked(self, idx, mi);
}
static void __fastcall hkTeamEditRefreshAv(void* self, void* avatarItem, bool isLock, void* mi) {
    if (g_cfg.unlock_all_agents) isLock = false;
    oTeamEditRefreshAv(self, avatarItem, isLock, mi);
}
static void __fastcall hkLineupSetLocked(void* self, bool locked, void* mi) {
    if (g_cfg.unlock_all_agents) locked = false;
    oLineupSetLocked(self, locked, mi);
}
static void __fastcall hkLineupSetSel(void* self, bool selectable, void* mi) {
    if (g_cfg.unlock_all_agents) selectable = true;
    oLineupSetSel(self, selectable, mi);
}
static bool __fastcall hkLineupIsSel(void* self, void* mi) {
    if (g_cfg.unlock_all_agents) return true;
    return oLineupIsSel(self, mi);
}
static void __fastcall hkLineupRefreshBtn(void* self, bool showSelect, bool locked, void* mi) {
    if (g_cfg.unlock_all_agents) locked = false;
    oLineupRefreshBtn(self, showSelect, locked, mi);
}

// ============================================================
// Character Stats (Lv60, Talent 6, Skill Lv12, Skin override)
// ============================================================
static int __fastcall hkAgentGetLevel(void* self, void* mi) {
    if (g_cfg.force_lv60_passive6) return 60;
    return oAgentGetLevel(self, mi);
}
static int __fastcall hkAgentGetStar(void* self, void* mi) {
    if (g_cfg.force_talent6) return 6;
    return oAgentGetStar(self, mi);
}
static int __fastcall hkAgentGetSkillLv(void* self, int skillType, void* mi) {
    if (g_cfg.force_skill_lv12) return 12;
    return oAgentGetSkillLv(self, skillType, mi);
}
static int __fastcall hkBuddyGetSkill(void* self, int type, void* mi) {
    if (g_cfg.force_skill_lv12) return 12;
    return oBuddyGetSkill(self, type, mi);
}
static void __fastcall hkAvatarCtor(void* self, int avatarId, int level, int talent, void* skillDict,
                                    bool isBattle, int inRobotId, int showWeaponType, int passiveSkillLevel,
                                    int avatarSkinId, int awakeID, bool awakeEnable, void* initDynamicAccs, void* mi) {
    if (g_cfg.force_lv60_passive6) { level = 60; passiveSkillLevel = 6; }
    if (g_cfg.force_talent6)       { talent = 6; }
    if (g_cfg.unlock_all_skins) {
        auto it = g_agentEquippedSkinId.find((uint32_t)avatarId);
        if (it != g_agentEquippedSkinId.end() && it->second > 0)
            avatarSkinId = (int)it->second;
        else if (g_cfg.forced_skin_id > 0)
            avatarSkinId = g_cfg.forced_skin_id;
    }
    oAvatarCtor(self, avatarId, level, talent, skillDict, isBattle, inRobotId,
                showWeaponType, passiveSkillLevel, avatarSkinId, awakeID, awakeEnable, initDynamicAccs, mi);
}

// ============================================================
// No Sprint / Dash Cooldown + No Skill/EX Cooldowns
// ============================================================
static bool __fastcall hkSkillBtnBasePtrDown(void* self, void* evtData, void* mi) {
    if (self && !g_dashSkillInfo) {
        void* skillInfo = nullptr;
        if (SafeReadPtr(self, 0x3B0, &skillInfo)) g_dashSkillInfo = skillInfo;
    }
    return oSkillBtnBasePtrDown(self, evtData, mi);
}

static bool __fastcall hkEndurIsOut(void* self, void* mi) {
    if (g_cfg.no_sprint_cd) return false;
    return oEndurIsOut(self, mi);
}
static float __fastcall hkEndurGetCur(void* self, void* mi) {
    if (g_cfg.no_sprint_cd && self && g_gaBase && Offsets::RVA_Endurance_GetMax)
        return ((tEndurFloatFn)(g_gaBase + Offsets::RVA_Endurance_GetMax))(self, nullptr);
    return oEndurGetCur(self, mi);
}
static void __fastcall hkEndurSprint(void* self, void* param, void* mi) {
    if (g_cfg.no_sprint_cd && self)
        SafeWriteInt(self, 0x78, 1); // EnduranceFull
    oEndurSprint(self, param, mi);
}
static void __fastcall hkEndurConsume(void* self, uint32_t id, float amt, bool b1, bool b2, void* mi) {
    if (g_cfg.no_sprint_cd) return;
    oEndurConsume(self, id, amt, b1, b2, mi);
}
static bool __fastcall hkBuffCheckGroup(int buffGroup, void* mi) {
    // BuffGroupName::EnduranceOut == 25
    if (g_cfg.no_sprint_cd && buffGroup == 25) return false;
    return oBuffCheckGroup(buffGroup, mi);
}
static int __fastcall hkSkillCdGetState(void* self, uint64_t skillInfoPtr, void* mi) {
    if (g_cfg.no_skill_cd) return 0; // BtnCDState::None (all skills / EX skills)
    void* skillInfo = (void*)(uintptr_t)skillInfoPtr;
    if (g_cfg.no_sprint_cd) {
        void* dashBtn = nullptr;
        if ((g_inLevelMainCtrl && SafeReadPtr(g_inLevelMainCtrl, 0x488, &dashBtn) && self == dashBtn) ||
            (skillInfo && skillInfo == g_dashSkillInfo))
            return 0; // BtnCDState::None
        if (skillInfo && g_gaBase && Offsets::RVA_SkillCD_GetCD) {
            float maxCd = ((tFloatMethodFn)(g_gaBase + Offsets::RVA_SkillCD_GetCD))(skillInfo, nullptr);
            if (maxCd > 0.0f && maxCd <= 2.6f) return 0; // Sprint/Dash 2s CD window
        }
    }
    return oSkillCdGetState(self, skillInfoPtr, mi);
}
static float __fastcall hkSkillCdGetRem1(void* self, void* mi) {
    if (g_cfg.no_skill_cd) return 0.0f;
    float rem = oSkillCdGetRem1(self, mi);
    if (g_cfg.no_sprint_cd && rem > 0.0f && rem <= 2.6f) return 0.0f;
    return rem;
}
static float __fastcall hkSkillCdGetRem2(void* self, void* mi) {
    if (g_cfg.no_skill_cd) return 0.0f;
    float rem = oSkillCdGetRem2(self, mi);
    if (g_cfg.no_sprint_cd && rem > 0.0f && rem <= 2.6f) return 0.0f;
    return rem;
}
static int __fastcall hkCheckSkillCdNode(void* self, void* mi) {
    if ((g_cfg.no_sprint_cd || g_cfg.no_skill_cd) && self) {
        void* go = nullptr;
        if (SafeReadPtr(self, 0x10, &go) && g_playerRootGO && go == g_playerRootGO)
            return 1; // BehaviorDesigner TaskStatus::Failure ("not on CD")
    }
    return oCheckSkillCdNode(self, mi);
}

// ============================================================
// Singleton captures + Settlement + BehaviorManager Fallback
// ============================================================
static bool __fastcall hkBattleEnd(void* self, bool success, void* mi) {
    if (self) g_battleCtrl = self;
    return oBattleEnd(self, success, mi);
}
static bool __fastcall hkBattleIsEnd(void* self, void* mi) {
    if (self) g_battleCtrl = self;
    return oBattleIsEnd(self, mi);
}
static void __fastcall hkHackOnUpdate(void* self, void* mi) {
    if (self) g_hackSys = self;
    oHackOnUpdate(self, mi);
}
static void __fastcall hkAirParryHit(void* self, void* mi) {
    if (self) g_airCombatSys = self;
    oAirParryHit(self, mi);
}
static bool __fastcall hkBossBeginEnd(void* self, bool success, void* mi) {
    if (self) g_bossSettleSys = self;
    return oBossBeginEnd(self, success, mi);
}
static void* __fastcall hkBossPrep(void* self, int resultType, void* mi) {
    if (self) g_bossSettleSys = self;
    return oBossPrep(self, resultType, mi);
}
static bool __fastcall hkHadalPrep(void* self, int reason, bool success, int perfType, void* data, int battleId, void* mi) {
    if (self) g_hadalSettleSys = self;
    return oHadalPrep(self, reason, success, perfType, data, battleId, mi);
}
static bool __fastcall hkLevelEndInv(void* self, bool success, int perfType, bool enableDelay,
                                     float delayTime, bool onlyServer, void* mi) {
    if (self) g_levelEndNode = self;
    return oLevelEndInv(self, success, perfType, enableDelay, delayTime, onlyServer, mi);
}
static void __fastcall hkBehaviorUpdate(void* self, void* mi) {
    oBehaviorUpdate(self, mi);
}
static void __fastcall hkBehaviorFixedUpdate(void* self, void* mi) {
    oBehaviorFixedUpdate(self, mi);
}

static void ApplyLiveSettings() {
    static bool prev_fps_en = false;
    static int  prev_fps    = -1;
    if (g_cfg.fps_unlock != prev_fps_en || (g_cfg.fps_unlock && g_cfg.target_fps != prev_fps)) {
        prev_fps_en = g_cfg.fps_unlock;
        prev_fps    = g_cfg.target_fps;
        if (oSetTargetFPS) oSetTargetFPS(g_cfg.fps_unlock ? g_cfg.target_fps : 60, nullptr);
        if (oSetVSync)     oSetVSync(g_cfg.fps_unlock ? 0 : 1, nullptr);
    }

    if (g_cfg.fov_changer && oSetFOV && g_gaBase && Offsets::RVA_Camera_GetMain) {
        void* cam = ((tGetMainCamFn)(g_gaBase + Offsets::RVA_Camera_GetMain))(nullptr);
        if (cam) oSetFOV(cam, g_cfg.target_fov, nullptr);
    }
}

static void RenderEnemyEspOverlay() {
    if (!g_cfg.enemy_esp || !g_imguiInit) return;
    std::vector<EspBoxData> boxes;
    AcquireSRWLockShared(&g_espLock);
    boxes = g_espBoxes;
    ReleaseSRWLockShared(&g_espLock);
    if (boxes.empty()) return;

    ImDrawList* dl = ImGui::GetBackgroundDrawList();
    if (!dl) return;

    for (const auto& b : boxes) {
        float w = b.x2 - b.x1;
        float h = b.y2 - b.y1;
        if (w < 4.0f || h < 4.0f) continue;

        dl->AddRect(ImVec2(b.x1 - 1.0f, b.y1 - 1.0f), ImVec2(b.x2 + 1.0f, b.y2 + 1.0f), IM_COL32(0, 0, 0, 180), 2.0f, 0, 1.5f);
        dl->AddRect(ImVec2(b.x1, b.y1), ImVec2(b.x2, b.y2), IM_COL32(255, 95, 95, 220), 2.0f, 0, 1.5f);

        // Left HP bar
        float barX1 = b.x1 - 6.0f;
        float barX2 = b.x1 - 2.5f;
        dl->AddRectFilled(ImVec2(barX1, b.y1), ImVec2(barX2, b.y2), IM_COL32(15, 15, 18, 200));
        float fillTop = b.y2 - h * b.hpRatio;
        dl->AddRectFilled(ImVec2(barX1, fillTop), ImVec2(barX2, b.y2), IM_COL32(75, 230, 110, 235));

        // Bottom Stun / Daze bar
        if (b.stunRatio > 0.01f) {
            float sY1 = b.y2 + 2.5f;
            float sY2 = b.y2 + 5.5f;
            dl->AddRectFilled(ImVec2(b.x1, sY1), ImVec2(b.x2, sY2), IM_COL32(15, 15, 18, 200));
            dl->AddRectFilled(ImVec2(b.x1, sY1), ImVec2(b.x1 + w * b.stunRatio, sY2), IM_COL32(255, 200, 60, 235));
        }

        char lbl[96];
        if (b.maxHp > 0.0)
            snprintf(lbl, sizeof(lbl), "%.0fm | %.0f%% HP", b.distMeters, b.hpRatio * 100.0f);
        else
            snprintf(lbl, sizeof(lbl), "%.0fm", b.distMeters);
        dl->AddText(ImVec2(b.x1, b.y1 - 15.0f), IM_COL32(245, 245, 250, 240), lbl);
    }
}

// ============================================================
// DX11 Present + WndProc (Pure Win32/ImGui — ZERO IL2CPP calls here!)
// ============================================================
using tPresent = HRESULT(__stdcall*)(IDXGISwapChain*, UINT, UINT);
static tPresent                oPresent = nullptr;
static ID3D11Device*           g_device = nullptr;
static ID3D11DeviceContext*    g_ctx    = nullptr;
static ID3D11RenderTargetView* g_rtv    = nullptr;
static HWND                    g_hwnd   = nullptr;
static WNDPROC                 oWndProc = nullptr;

static LRESULT CALLBACK hkWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    bool uiVisible = g_imguiInit && (g_cfg.show_menu || g_cfg.show_dex_explorer);

    if (uiVisible && ImGui_ImplWin32_WndProcHandler(hwnd, msg, wp, lp))
        return 1;

    if (g_imguiInit && Menu::IsCapturingHotkey()) {
        bool isKey = (msg == WM_KEYDOWN || msg == WM_KEYUP || msg == WM_CHAR ||
                      msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP || msg == WM_SYSCHAR);
        if (isKey) return 1;
    }

    if (uiVisible) {
        ImGuiIO& io = ImGui::GetIO();
        bool isMouse = (msg >= WM_MOUSEFIRST && msg <= WM_MOUSELAST) ||
                       (msg >= WM_NCMOUSEMOVE && msg <= WM_NCMBUTTONDBLCLK) ||
                       (msg == WM_MOUSEWHEEL) || (msg == WM_MOUSEHWHEEL);
        bool isKey = (msg == WM_KEYDOWN || msg == WM_KEYUP || msg == WM_CHAR ||
                      msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP || msg == WM_SYSCHAR ||
                      msg == WM_IME_CHAR || msg == WM_IME_COMPOSITION);
        if (isMouse && io.WantCaptureMouse) return 1;
        if (isKey && (io.WantTextInput || io.WantCaptureKeyboard)) return 1;
    }

    return CallWindowProcW(oWndProc, hwnd, msg, wp, lp);
}

static void UpdateCursorVisibility() {
    bool uiVisible = g_cfg.show_menu || g_cfg.show_dex_explorer;
    static bool s_lastUiVisible = false;

    CURSORINFO ci;
    ci.cbSize = sizeof(CURSORINFO);
    bool shown = GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING) != 0;

    if (uiVisible) {
        ClipCursor(nullptr);
        if (!shown) ShowCursor(TRUE);
        SetCursor(LoadCursorW(nullptr, (LPCWSTR)(ULONG_PTR)32512));
    } else if (s_lastUiVisible && shown) {
        ShowCursor(FALSE);
    }
    s_lastUiVisible = uiVisible;
}

static HRESULT __stdcall hkPresent(IDXGISwapChain* sc, UINT sync, UINT flags) {
    if (!g_imguiInit) {
        if (SUCCEEDED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&g_device))) {
            g_device->GetImmediateContext(&g_ctx);
            DXGI_SWAP_CHAIN_DESC sd{};
            sc->GetDesc(&sd);
            g_hwnd = sd.OutputWindow;

            ID3D11Texture2D* bb = nullptr;
            sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&bb);
            if (bb) { g_device->CreateRenderTargetView(bb, nullptr, &g_rtv); bb->Release(); }

            oWndProc = (WNDPROC)SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, (LONG_PTR)hkWndProc);

            ImGui::CreateContext();
            Theme::Apply();
            ImGui::GetIO().IniFilename = nullptr;
            ImGui_ImplWin32_Init(g_hwnd);
            ImGui_ImplDX11_Init(g_device, g_ctx);
            IconCache::InitDevice(g_device);
            g_cfg.Load(nullptr);
            DexExplorer::Log(DexExplorer::LogLevel::Info, "seton-zzz initialized");
            g_imguiInit = true;
        }
    }

    if (g_imguiInit) {
        PollHotkeys();
        UpdateCursorVisibility();

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        RenderEnemyEspOverlay();
        DexExplorer::RenderGizmoOverlay();
        Menu::Render();
        if (g_cfg.show_dex_explorer)
            DexExplorer::Render();
        ImGui::Render();
        g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }

    return oPresent(sc, sync, flags);
}

// ============================================================
// SafeHook helpers
// ============================================================
static void SafeHook(uintptr_t rva, void* detour, void** orig) {
    if (rva == 0 || !g_gaBase) return;
    void* target = (void*)(g_gaBase + rva);
    if (MH_CreateHook(target, detour, orig) == MH_OK)
        MH_EnableHook(target);
}

static void SafeHookAbs(void* target, void* detour, void** orig) {
    if (!target) return;
    if (MH_CreateHook(target, detour, orig) == MH_OK)
        MH_EnableHook(target);
}

// ============================================================
// Init / Shutdown
// ============================================================
bool Hooks::Init() {
    g_gaBase = (uintptr_t)GetModuleHandleW(L"GameAssembly.dll");
    if (!g_gaBase || MH_Initialize() != MH_OK) return false;

    // Function pointers called directly (never hooked)
    if (Offsets::RVA_PAJON_GetByType)
        oPajonGetByType = (tGetByIdFn)(g_gaBase + Offsets::RVA_PAJON_GetByType);

    // Core ECS / System captures (never call GetLocalAvatar(null) on main world!)
    SafeHook(Offsets::RVA_ACHND_OnCreate,         (void*)hkAchndOnCreate,     (void**)&oAchndOnCreate);
    SafeHook(Offsets::RVA_ACHND_GetEntity,        (void*)hkAchndGetEntity,    (void**)&oAchndGetEntity);
    SafeHook(Offsets::RVA_PAJON_OnCreate,         (void*)hkPajonOnCreate,     (void**)&oPajonOnCreate);
    SafeHook(Offsets::RVA_EBM_Ctor,               (void*)hkEbmCtor,           (void**)&oEbmCtor);
    SafeHook(Offsets::RVA_EBM_CreateMonster,      (void*)hkEbmCreateMonster,  (void**)&oEbmCreateMonster);

    // Display / Camera / Cursor unlock
    SafeHook(Offsets::RVA_App_SetTargetFrameRate, (void*)hkSetTargetFPS,      (void**)&oSetTargetFPS);
    SafeHook(Offsets::RVA_Quality_SetVSyncCount,  (void*)hkSetVSync,          (void**)&oSetVSync);
    SafeHook(Offsets::RVA_Camera_SetFOV,          (void*)hkSetFOV,            (void**)&oSetFOV);
    SafeHook(Offsets::RVA_Cinemachine_PushState,  (void*)hkPushCamState,      (void**)&oPushCamState);
    SafeHook(Offsets::RVA_Cursor_InLevelMain,     (void*)hkCursorInLevel,     (void**)&oCursorInLevel);
    SafeHook(Offsets::RVA_Cursor_MonsterFantasy,  (void*)hkCursorMonsterFant, (void**)&oCursorMonsterFant);
    SafeHook(Offsets::RVA_Cursor_TriggerShoot,    (void*)hkCursorTriggerShoot,(void**)&oCursorTriggerShoot);
    SafeHook(Offsets::RVA_Cursor_Companion,       (void*)hkCursorCompanion,   (void**)&oCursorCompanion);
    SafeHook(Offsets::RVA_Cursor_HsrTactics,      (void*)hkCursorHsrTactics,  (void**)&oCursorHsrTactics);
    SafeHook(Offsets::RVA_Roulette_CursorBase,    (void*)hkRouletteCursorBase,(void**)&oRouletteCursorBase);
    SafeHook(Offsets::RVA_Roulette_CursorCity,    (void*)hkRouletteCursorCity,(void**)&oRouletteCursorCity);
    SafeHook(Offsets::RVA_InLevelMain_Update,     (void*)hkInLevelMainUpdate, (void**)&oInLevelMainUpdate);

    // Fly / Noclip / Real Speed (without aggressive RVA_Physics_MoveInst!)
    SafeHook(Offsets::RVA_Transform_SetPosition,  (void*)hkTransformSetPos,     (void**)&oTransformSetPos);
    SafeHook(Offsets::RVA_MoveCtrl_SetPosVec,     (void*)hkMoveCtrlSetPosVec,   (void**)&oMoveCtrlSetPosVec);
    SafeHook(Offsets::RVA_MoveCtrl_SetPosVec1,    (void*)hkMoveCtrlSetPosVec1,  (void**)&oMoveCtrlSetPosVec1);
    SafeHook(Offsets::RVA_NPM_SetPos,             (void*)hkNpmSetPos,           (void**)&oNpmSetPos);
    SafeHook(Offsets::RVA_RootMotion_OnAnimMove,  (void*)hkRootMotionAnimMove,  (void**)&oRootMotionAnimMove);
    SafeHook(Offsets::RVA_Entity_GetTimeScale,    (void*)hkGetEntityTimeScale,  (void**)&oGetEntityTimeScale);
    SafeHook(Offsets::RVA_Phys_GetTimeScale2,     (void*)hkGetEntityTimeScale2, (void**)&oGetEntityTimeScale2);
    SafeHook(Offsets::RVA_Physics_MoveStat,       (void*)hkPhysMoveStat,        (void**)&oPhysMoveStat);
    SafeHook(Offsets::RVA_PhysMove_CtrlSetSpeed,  (void*)hkPhysMoveCtrlSetSpeed,(void**)&oPhysMoveCtrlSetSpd);
    SafeHook(Offsets::RVA_Animator_SetSpeed,      (void*)hkAnimatorSetSpeed,    (void**)&oAnimatorSetSpeed);

    // Dialogues & Cutscenes
    SafeHook(Offsets::RVA_Galgame_Update,         (void*)hkGalgameUpdate,     (void**)&oGalgameUpdate);
    SafeHook(Offsets::RVA_TypeText_Update,        (void*)hkTypeTextUpdate,    (void**)&oTypeTextUpdate);
    SafeHook(Offsets::RVA_ChatPlus_Update,        (void*)hkChatPlusUpdate,    (void**)&oChatPlusUpdate);
    SafeHook(Offsets::RVA_MainCity_Update,        (void*)hkMainCityUpdate,    (void**)&oMainCityUpdate);
    SafeHook(Offsets::RVA_Chat_UpdateSkip,        (void*)hkChatUpdateSkip,    (void**)&oChatUpdateSkip);
    SafeHook(Offsets::RVA_Chat_OnNodeRun,         (void*)hkChatOnNodeRun,     (void**)&oChatOnNodeRun);
    SafeHook(Offsets::RVA_Chat_GetCanAutoNext,    (void*)hkGetCanAutoNext,    (void**)&oGetCanAutoNext);
    SafeHook(Offsets::RVA_MainCity_ShowTrans,     (void*)hkShowTrans,         (void**)&oShowTrans);
    SafeHook(Offsets::RVA_CriVideo_Play,          (void*)hkCriVideoPlay,      (void**)&oCriVideoPlay);

    // Combat / Unhittable Godmode / Auto Parry / Auto Dodge / Multi-Hit
    SafeHook(Offsets::RVA_God_TryHit,             (void*)hkGodTryHit,         (void**)&oGodTryHit);
    SafeHook(Offsets::RVA_God_BldkHit,            (void*)hkGodBldkHit,        (void**)&oGodBldkHit);
    SafeHook(Offsets::RVA_God_HitReact,           (void*)hkGodHitReact,       (void**)&oGodHitReact);
    SafeHook(Offsets::RVA_Combat_HitDirect,       (void*)hkGodHitDirect,      (void**)&oGodHitDirect);
    SafeHook(Offsets::RVA_Combat_HitDirect2,      (void*)hkGodHitDirect2,     (void**)&oGodHitDirect2);
    SafeHook(Offsets::RVA_Combat_ResolveHit,      (void*)hkCombatResolveHit,  (void**)&oCombatResolveHit);
    SafeHook(Offsets::RVA_Combat_EntityTick,      (void*)hkCombatEntityTick,  (void**)&oCombatEntityTick);
    SafeHook(Offsets::RVA_AJHN_ApplyHit,          (void*)hkAjhnApplyHit,      (void**)&oAjhnApplyHit);
    SafeHook(Offsets::RVA_AJHN_ApplyHitAdv,       (void*)hkAjhnApplyHitAdv,   (void**)&oAjhnApplyHitAdv);
    SafeHook(Offsets::RVA_LD_DecreaseHp,          (void*)hkDecreaseHpNode,    (void**)&oDecreaseHpNode);
    SafeHook(Offsets::RVA_LD_DecreaseSp,          (void*)hkDecreaseSpNode,    (void**)&oDecreaseSpNode);
    SafeHook(Offsets::RVA_OnBeingHit,             (void*)hkOnBeingHit,        (void**)&oOnBeingHit);
    SafeHook(Offsets::RVA_TakeDamage,             (void*)hkBeHit,             (void**)&oBeHit);
    SafeHook(Offsets::RVA_DamageMultiplier,       (void*)hkModifyProp,        (void**)&oModifyProp);
    SafeHook(Offsets::RVA_PropMod_KBF,            (void*)hkPropModKBF,        (void**)&oPropModKBF);
    SafeHook(Offsets::RVA_KBF_ModifyProp4,        (void*)hkKbfModProp4,       (void**)&oKbfModProp4);
    SafeHook(Offsets::RVA_KBF_PropModMain,        (void*)hkKbfPropModMain,    (void**)&oKbfPropModMain);
    SafeHook(Offsets::RVA_KBF_PropModInner,       (void*)hkKbfPropModInner,   (void**)&oKbfPropModInner);
    SafeHook(Offsets::RVA_Aid_Update,             (void*)hkAidUpdate,         (void**)&oAidUpdate);
    SafeHook(Offsets::RVA_Aid_Dispatch1,          (void*)hkAidDispatch1,      (void**)&oAidDispatch1);
    SafeHook(Offsets::RVA_Aid_Dispatch2,          (void*)hkAidDispatch2,      (void**)&oAidDispatch2);
    SafeHook(Offsets::RVA_Aid_BtnCheck,           (void*)hkAidBtnCheck,       (void**)&oAidBtnCheck);
    SafeHook(Offsets::RVA_AidAttack_Trigger1,     (void*)hkAidTrigger1,       (void**)&oAidTrigger1);
    SafeHook(Offsets::RVA_AidAttack_Trigger2,     (void*)hkAidTrigger2,       (void**)&oAidTrigger2);
    SafeHook(Offsets::RVA_AidAttack_Trigger3,     (void*)hkAidTrigger3,       (void**)&oAidTrigger3);
    SafeHook(Offsets::RVA_AidAttack_BEEE_Update1, (void*)hkBeeUpdate1,        (void**)&oBeeUpdate1);
    SafeHook(Offsets::RVA_AidAttack_BEEE_Update2, (void*)hkBeeUpdate2,        (void**)&oBeeUpdate2);

    // No Sprint & No Skill Cooldowns
    SafeHook(Offsets::RVA_SkillBtnBase_PtrDown,   (void*)hkSkillBtnBasePtrDown,(void**)&oSkillBtnBasePtrDown);
    SafeHook(Offsets::RVA_Endurance_IsOut,        (void*)hkEndurIsOut,        (void**)&oEndurIsOut);
    SafeHook(Offsets::RVA_Endurance_GetCur,       (void*)hkEndurGetCur,       (void**)&oEndurGetCur);
    SafeHook(Offsets::RVA_Endurance_Sprint,       (void*)hkEndurSprint,       (void**)&oEndurSprint);
    SafeHook(Offsets::RVA_Endurance_Consume,      (void*)hkEndurConsume,      (void**)&oEndurConsume);
    SafeHook(Offsets::RVA_Buff_CheckGroup,        (void*)hkBuffCheckGroup,    (void**)&oBuffCheckGroup);
    SafeHook(Offsets::RVA_SkillCD_GetState,       (void*)hkSkillCdGetState,   (void**)&oSkillCdGetState);
    SafeHook(Offsets::RVA_SkillCD_GetRem,         (void*)hkSkillCdGetRem1,    (void**)&oSkillCdGetRem1);
    SafeHook(Offsets::RVA_SkillCD_GetRem2,        (void*)hkSkillCdGetRem2,    (void**)&oSkillCdGetRem2);
    SafeHook(Offsets::RVA_Skill_CheckCD_Node,     (void*)hkCheckSkillCdNode,  (void**)&oCheckSkillCdNode);

    // Full Element Changer + Fast Anomaly
    SafeHook(Offsets::RVA_HitInfo_GetElem,        (void*)hkHitInfoGetElem,    (void**)&oHitInfoGetElem);
    SafeHook(Offsets::RVA_HitInfo_GetSpecText,    (void*)hkHitInfoGetSpecText,(void**)&oHitInfoGetSpecText);
    SafeHook(Offsets::RVA_ElementChanger,         (void*)hkDmgTextSpawn,      (void**)&oDmgTextSpawn);
    SafeHook(Offsets::RVA_Element_VariantMap,     (void*)hkVariantMap,        (void**)&oVariantMap);
    SafeHook(Offsets::RVA_Elem_FFP_Get,           (void*)hkElemFfpGet,        (void**)&oElemFfpGet);
    SafeHook(Offsets::RVA_Elem_Var1_Get,          (void*)hkElemVar1Get,       (void**)&oElemVar1Get);
    SafeHook(Offsets::RVA_Elem_Var2_Get,          (void*)hkElemVar2Get,       (void**)&oElemVar2Get);
    SafeHook(Offsets::RVA_Elem_ApplyAttr,         (void*)hkElemApplyAttr,     (void**)&oElemApplyAttr);
    SafeHook(Offsets::RVA_Elem_AttackParam1,      (void*)hkElemAtkGet1,       (void**)&oElemAtkGet1);
    SafeHook(Offsets::RVA_Elem_AttackParam2,      (void*)hkElemAtkSet1,       (void**)&oElemAtkSet1);
    SafeHook(Offsets::RVA_Elem_Check1,            (void*)hkElemChkGet1,       (void**)&oElemChkGet1);
    SafeHook(Offsets::RVA_Elem_Check2,            (void*)hkElemChkSet1,       (void**)&oElemChkSet1);
    SafeHook(Offsets::RVA_Elem_DmgMod1,           (void*)hkElemDmgMod1,       (void**)&oElemDmgMod1);
    SafeHook(Offsets::RVA_Elem_DmgMod2,           (void*)hkElemDmgMod2,       (void**)&oElemDmgMod2);
    SafeHook(Offsets::RVA_Elem_DciMod1,           (void*)hkDciMod1,           (void**)&oElemDciMod1);
    SafeHook(Offsets::RVA_Elem_DciMod2,           (void*)hkDciMod2,           (void**)&oElemDciMod2);

    // Invisible / Scoped Enemy AI / World / Quest / Settlement
    SafeHook(Offsets::RVA_Alert_SetOnUpdate,      (void*)hkAlertSetOnUpdate,  (void**)&oAlertSetOnUpdate);
    SafeHook(Offsets::RVA_Alert_HoldOnUpdate,     (void*)hkAlertHoldOnUpdate, (void**)&oAlertHoldOnUpdate);
    SafeHook(Offsets::RVA_Alert_WriteOnUpdate,    (void*)hkAlertWriteOnUpdate,(void**)&oAlertWriteOnUpdate);
    SafeHook(Offsets::RVA_Alert_FilterPass,       (void*)hkAlertFilterPass,   (void**)&oAlertFilterPass);
    SafeHook(Offsets::RVA_Hatred_TickLine,        (void*)hkHatredTickLine,    (void**)&oHatredTickLine);
    SafeHook(Offsets::RVA_AI_SetActive,           (void*)hkSetAIActive,       (void**)&oSetAIActive);
    SafeHook(Offsets::RVA_Behavior_Tick,          (void*)hkBehaviorTick,      (void**)&oBehaviorTick);
    SafeHook(Offsets::RVA_Behavior_FixedTick,     (void*)hkBehaviorFixedTick, (void**)&oBehaviorFixedTick);
    SafeHook(Offsets::RVA_DumbEnemies,            (void*)hkBehaviorUpdate,    (void**)&oBehaviorUpdate);
    SafeHook(Offsets::RVA_DumbEnemies_Fixed,      (void*)hkBehaviorFixedUpdate,(void**)&oBehaviorFixedUpdate);
    SafeHook(Offsets::RVA_BattleRegion_Update,    (void*)hkBattleRegionUpdate,(void**)&oBattleRegionUpdate);
    SafeHook(Offsets::RVA_MobVacuum,              (void*)hkFighterSetPos,     (void**)&oFighterSetPos);
    SafeHook(Offsets::RVA_QuestMgr_GetActivePos,  (void*)hkGetTrackTargetPos, (void**)&oGetTrackTargetPos);
    SafeHook(Offsets::RVA_Win_BossBeginEnd,       (void*)hkBossBeginEnd,      (void**)&oBossBeginEnd);
    SafeHook(Offsets::RVA_Win_BossPrep,           (void*)hkBossPrep,          (void**)&oBossPrep);
    SafeHook(Offsets::RVA_Win_HadalPrep,          (void*)hkHadalPrep,         (void**)&oHadalPrep);
    SafeHook(Offsets::RVA_Win_LDLevelEnd,         (void*)hkLevelEndInv,       (void**)&oLevelEndInv);
    SafeHook(Offsets::RVA_Win_BattleEnd,          (void*)hkBattleEnd,         (void**)&oBattleEnd);
    SafeHook(Offsets::RVA_Win_BattleIsEnd,        (void*)hkBattleIsEnd,       (void**)&oBattleIsEnd);
    SafeHook(Offsets::RVA_Hack_OnUpdate,          (void*)hkHackOnUpdate,      (void**)&oHackOnUpdate);
    SafeHook(Offsets::RVA_AirCombat_ParryHit,     (void*)hkAirParryHit,       (void**)&oAirParryHit);

    // Unlock All Agents + Combat Lineup Unlock + Character Modifiers
    SafeHook(Offsets::RVA_Avatar_Level,           (void*)hkAvatarCtor,        (void**)&oAvatarCtor);
    SafeHook(Offsets::RVA_Avatar_SkinUnlock,      (void*)hkSkinInitAvatarData,(void**)&oSkinInitAvatarData);
    SafeHook(Offsets::RVA_Avatar_SkillLevel,      (void*)hkBuddyGetSkill,     (void**)&oBuddyGetSkill);
    SafeHook(Offsets::RVA_Agent_GetLevel,         (void*)hkAgentGetLevel,     (void**)&oAgentGetLevel);
    SafeHook(Offsets::RVA_Agent_GetStar,          (void*)hkAgentGetStar,      (void**)&oAgentGetStar);
    SafeHook(Offsets::RVA_Agent_GetSkillLv,       (void*)hkAgentGetSkillLv,   (void**)&oAgentGetSkillLv);
    SafeHook(Offsets::RVA_Agent_IsUnlocked,       (void*)hkAgentIsUnlocked,   (void**)&oAgentIsUnlocked);
    SafeHook(Offsets::RVA_Agent_IsTrial,          (void*)hkAgentIsTrial,      (void**)&oAgentIsTrial);
    SafeHook(Offsets::RVA_Agent_CanUse,           (void*)hkAgentCanUse,       (void**)&oAgentCanUse);
    SafeHook(Offsets::RVA_Agent_Check1,           (void*)hkAgentCheck1,       (void**)&oAgentCheck1);
    SafeHook(Offsets::RVA_Agent_Check2,           (void*)hkAgentCheck2,       (void**)&oAgentCheck2);
    SafeHook(Offsets::RVA_Agent_Check3,           (void*)hkAgentCheck3,       (void**)&oAgentCheck3);
    SafeHook(Offsets::RVA_Agent_Check4,           (void*)hkAgentCheck4,       (void**)&oAgentCheck4);
    SafeHook(Offsets::RVA_RoleSelect_CollectUnowned,(void*)hkRoleCollectUnowned,(void**)&oRoleCollectUnowned);
    SafeHook(Offsets::RVA_RoleSelect_CanClick,    (void*)hkRoleCanClick,      (void**)&oRoleCanClick);
    SafeHook(Offsets::RVA_RoleSelect_InitList,    (void*)hkRoleInitList,      (void**)&oRoleInitList);
    SafeHook(Offsets::RVA_RoleSel_BuildList,      (void*)hkRoleBuildList,     (void**)&oRoleBuildList);
    SafeHook(Offsets::RVA_RoleSel_FilterItem,     (void*)hkRoleFilterItem,    (void**)&oRoleFilterItem);
    SafeHook(Offsets::RVA_RoleSel_CanUseRole,     (void*)hkRoleCanUseRole,    (void**)&oRoleCanUseRole);
    SafeHook(Offsets::RVA_RoleSel_TrialType,      (void*)hkRoleTrialType,     (void**)&oRoleTrialType);
    SafeHook(Offsets::RVA_RoleSelect_MissionLock, (void*)hkRoleMissionLock,   (void**)&oRoleMissionLock);
    SafeHook(Offsets::RVA_Lineup_SlotLocked,      (void*)hkLineupSlotLocked,  (void**)&oLineupSlotLocked);
    SafeHook(Offsets::RVA_Lineup_CheckReady,      (void*)hkLineupCheckReady,  (void**)&oLineupCheckReady);
    SafeHook(Offsets::RVA_Lineup_Check2,          (void*)hkLineupCheck2,      (void**)&oLineupCheck2);
    SafeHook(Offsets::RVA_Lineup_BeginBattle,     (void*)hkLineupBeginBattle, (void**)&oLineupBeginBattle);
    SafeHook(Offsets::RVA_TeamEdit_RefreshAv,     (void*)hkTeamEditRefreshAv, (void**)&oTeamEditRefreshAv);
    SafeHook(Offsets::RVA_Lineup_WidgetSetLocked, (void*)hkLineupSetLocked,   (void**)&oLineupSetLocked);
    SafeHook(Offsets::RVA_Lineup_WidgetSetSel,    (void*)hkLineupSetSel,      (void**)&oLineupSetSel);
    SafeHook(Offsets::RVA_Lineup_WidgetIsSel,     (void*)hkLineupIsSel,       (void**)&oLineupIsSel);
    SafeHook(Offsets::RVA_Lineup_WidgetRefreshBtn,(void*)hkLineupRefreshBtn,  (void**)&oLineupRefreshBtn);

    // Outfits (Proxy + Agents)
    SafeHook(Offsets::RVA_Skin_GetStatus,         (void*)hkSkinGetStatus,     (void**)&oSkinGetStatus);
    SafeHook(Offsets::RVA_Skin_GetStatusInt,      (void*)hkSkinGetStatusInt,  (void**)&oSkinGetStatusInt);
    SafeHook(Offsets::RVA_Skin_CheckUnlockInt,    (void*)hkSkinCheckUnlockInt,(void**)&oSkinCheckUnlockInt);
    SafeHook(Offsets::RVA_Skin_CheckAvatarUnlock, (void*)hkSkinCheckAvatarUnl,(void**)&oSkinCheckAvatarUnl);
    SafeHook(Offsets::RVA_Skin_CheckTrialOrUnlock,(void*)hkSkinCheckTrialOrUnl,(void**)&oSkinCheckTrialOrUnl);
    SafeHook(Offsets::RVA_Skin_IsSkinGet,         (void*)hkSkinIsSkinGet,     (void**)&oSkinIsSkinGet);
    SafeHook(Offsets::RVA_Skin_IsOwned,           (void*)hkSkinIsOwned,       (void**)&oSkinIsOwned);
    SafeHook(Offsets::RVA_Skin_IsOwnedObj,        (void*)hkSkinIsOwnedObj,    (void**)&oSkinIsOwnedObj);
    SafeHook(Offsets::RVA_Skin_IsOwnedObj2,       (void*)hkSkinIsOwnedObj2,   (void**)&oSkinIsOwnedObj2);
    SafeHook(Offsets::RVA_Skin_AllowEquip,        (void*)hkSkinAllowEquip,    (void**)&oSkinAllowEquip);
    SafeHook(Offsets::RVA_Skin_ChangeSkin,        (void*)hkSkinChangeSkin,    (void**)&oSkinChangeSkinFn);
    SafeHook(Offsets::RVA_Skin_SendSave,          (void*)hkSkinSendSave,      (void**)&oSkinSendSave);
    SafeHook(Offsets::RVA_Skin_EquipProxyRpc,     (void*)hkSkinEquipProxyRpc, (void**)&oSkinEquipProxyRpc);
    SafeHook(Offsets::RVA_Skin_GetEquippedProxy,  (void*)hkSkinGetEquippedProxy, (void**)&oSkinGetEq1);
    SafeHook(Offsets::RVA_Skin_GetEquippedProxy2, (void*)hkSkinGetEquippedProxy2,(void**)&oSkinGetEq2);
    SafeHook(Offsets::RVA_Skin_MgrIsOwned,        (void*)hkSkinMgrIsOwned,    (void**)&oSkinMgrIsOwned);
    SafeHook(Offsets::RVA_Skin_MgrFilter,         (void*)hkSkinMgrFilter,     (void**)&oSkinMgrFilter);
    SafeHook(Offsets::RVA_Skin_MgrList,           (void*)hkSkinMgrList,       (void**)&oSkinMgrList);
    SafeHook(Offsets::RVA_Skin_MgrEquip,          (void*)hkSkinMgrEquip,      (void**)&oSkinMgrEquip);
    SafeHook(Offsets::RVA_Skin_MgrGetCur,         (void*)hkSkinMgrGetCur,     (void**)&oSkinMgrGetCur);
    SafeHook(Offsets::RVA_Skin_MgrGetId,          (void*)hkSkinMgrGetId,      (void**)&oSkinMgrGetId);
    SafeHook(Offsets::RVA_Skin_MgrGetId2,         (void*)hkSkinMgrGetId2,     (void**)&oSkinMgrGetId2);
    SafeHook(Offsets::RVA_Skin_MgrCheck1,         (void*)hkSkinMgrCheck1,     (void**)&oSkinMgrCheck1);
    SafeHook(Offsets::RVA_Skin_MgrCheck2,         (void*)hkSkinMgrCheck2,     (void**)&oSkinMgrCheck2);
    SafeHook(Offsets::RVA_Skin_MgrCheck3,         (void*)hkSkinMgrCheck3,     (void**)&oSkinMgrCheck3);
    SafeHook(Offsets::RVA_Skin_MgrCheck4,         (void*)hkSkinMgrCheck4,     (void**)&oSkinMgrCheck4);
    SafeHook(Offsets::RVA_Skin_DataGetState,      (void*)hkSkinDataGetState,  (void**)&oSkinDataGetState);
    SafeHook(Offsets::RVA_Skin_CardRefresh1,      (void*)hkSkinCardRefresh1,  (void**)&oSkinCardRefresh1);
    SafeHook(Offsets::RVA_Skin_CardRefresh2,      (void*)hkSkinCardRefresh2,  (void**)&oSkinCardRefresh2);
    SafeHook(Offsets::RVA_Skin_OnClickSwitch,     (void*)hkSkinOnClickSwitch, (void**)&oSkinOnClickSwitch);
    SafeHook(Offsets::RVA_Skin_SwitchTo,          (void*)hkSkinSwitchTo,      (void**)&oSkinSwitchTo);
    SafeHook(Offsets::RVA_SkinCtrl_Refresh,       (void*)hkSkinCtrlRefresh,   (void**)&oSkinCtrlRefresh);
    SafeHook(Offsets::RVA_Skin_RefreshBtnState,   (void*)hkSkinRefreshBtn,    (void**)&oSkinRefreshBtn);

    // Monster DB / TextMap / Spawner captures
    SafeHook(Offsets::RVA_TextMapGet,             (void*)hkTextMapGet,        (void**)&oTextMapGet);
    SafeHook(Offsets::RVA_UILocText_ForceRefresh, (void*)hkLocTextForceRefresh,(void**)&oLocTextForceRefresh);
    SafeHook(Offsets::RVA_MonsterCardDB_GetAll,   (void*)hkMonsterCardGetAll, (void**)&oMonsterCardGetAll);
    SafeHook(Offsets::RVA_MonsterCardDB_GetById,  (void*)hkMonsterCardGetById,(void**)&oMonsterCardGetById);
    SafeHook(Offsets::RVA_MonsterCardDB_GetByCard,(void*)hkMonsterCardGetByCard,(void**)&oMonsterCardGetByCard);
    SafeHook(Offsets::RVA_MonsterCardDB_Init,     (void*)hkMonsterCardInit,   (void**)&oMonsterCardInit);
    SafeHook(Offsets::RVA_MonsterDB_GetAll,       (void*)hkMonsterDBGetAll,   (void**)&oMonsterDBGetAll);
    SafeHook(Offsets::RVA_MonsterDB_GetById,      (void*)hkMonsterDBGetById,  (void**)&oMonsterDBGetById);
    SafeHook(Offsets::RVA_MonsterDB_GetByKey,     (void*)hkMonsterDBGetByKey, (void**)&oMonsterDBGetByKey);
    SafeHook(Offsets::RVA_MonsterDB_Init,         (void*)hkMonsterDBInit,     (void**)&oMonsterDBInit);
    SafeHook(Offsets::RVA_Monster_CreateSync,     (void*)hkCreateMonsterSync, (void**)&oCreateMonsterSync);
    SafeHook(Offsets::RVA_Monster_CreateSyncStart,(void*)hkCreateSyncStart,   (void**)&oCreateSyncStart);
    SafeHook(Offsets::RVA_Monster_Create,         (void*)hkCreateMonsterNode, (void**)&oCreateMonsterNode);
    SafeHook(Offsets::RVA_Monster_CreateStart,    (void*)hkCreateNodeStart,   (void**)&oCreateNodeStart);

    // UID Changer
    SafeHook(Offsets::RVA_UID_Getter,             (void*)hkSetText,           (void**)&oSetText);
    SafeHook(Offsets::RVA_UID_GetShown,           (void*)hkUidGetShown,       (void**)&oUidGetShown);
    SafeHook(Offsets::RVA_UID_UpdateInfo,         (void*)hkUidUpdateInfo,     (void**)&oUidUpdateInfo);
    SafeHook(Offsets::RVA_UID_TipsUpdate,         (void*)hkUidTipsUpdate,     (void**)&oUidTipsUpdate);
    SafeHook(Offsets::RVA_UID_TipsRefresh,        (void*)hkUidTipsRefresh,    (void**)&oUidTipsRefresh);

    // Dex Explorer IL2CPP init
    DexExplorer::Init(g_gaBase);

    // CE-style Speedhack
    {
        HMODULE hKernel = GetModuleHandleW(L"kernel32.dll");
        HMODULE hNt     = GetModuleHandleW(L"ntdll.dll");
        void* pQPC   = GetProcAddress(hKernel, "QueryPerformanceCounter");
        if (!pQPC && hNt) pQPC = GetProcAddress(hNt, "NtQueryPerformanceCounter");
        void* pGTC64 = GetProcAddress(hKernel, "GetTickCount64");
        SafeHookAbs(pQPC,   (void*)hkQPC,   (void**)&oQPC);
        SafeHookAbs(pGTC64, (void*)hkGTC64, (void**)&oGTC64);
    }

    // DX11 Present hook
    WNDCLASSEXW wc{ sizeof(wc), CS_CLASSDC, DefWindowProcW, 0, 0,
                    GetModuleHandleW(nullptr), nullptr, nullptr, nullptr,
                    nullptr, L"ZZZDummyWnd", nullptr };
    RegisterClassExW(&wc);
    HWND tmp = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW,
                               0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount                        = 1;
    sd.BufferDesc.Width                   = 100;
    sd.BufferDesc.Height                  = 100;
    sd.BufferDesc.Format                  = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator   = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage                        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow                       = tmp;
    sd.SampleDesc.Count                   = 1;
    sd.Windowed                           = TRUE;

    IDXGISwapChain* sc  = nullptr;
    ID3D11Device*   dev = nullptr;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, nullptr);
    if (FAILED(hr))
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
            nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, nullptr, nullptr);

    if (SUCCEEDED(hr) && sc && dev) {
        void** vtable = *(void***)sc;
        MH_CreateHook(vtable[8], (void*)hkPresent, (void**)&oPresent);
        MH_EnableHook(vtable[8]);
        sc->Release();
        dev->Release();
    }

    DestroyWindow(tmp);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return true;
}

void Hooks::Shutdown() {
    if (g_cfg.save_on_exit) g_cfg.Save(nullptr);
    if (g_noclipDisabledGO && g_gaBase && Offsets::RVA_Fly_SetCollision)
        ((tSetCollisionFn)(g_gaBase + Offsets::RVA_Fly_SetCollision))(g_noclipDisabledGO, true, nullptr);

    MH_DisableHook(MH_ALL_HOOKS);
    MH_Uninitialize();
    if (oWndProc && g_hwnd)
        SetWindowLongPtrW(g_hwnd, GWLP_WNDPROC, (LONG_PTR)oWndProc);
    if (g_imguiInit) {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
    if (g_rtv)    g_rtv->Release();
    if (g_ctx)    g_ctx->Release();
    if (g_device) g_device->Release();
}
