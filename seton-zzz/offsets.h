#pragma once
#include <cstdint>

// ============================================================
// ZZZ Offsets Header (Auto-updatable by zzz_ai_v2)
// Build: PE_TS_0x6AF9C756 | Hash: 1b13bb30a36ae1565e86d9d4cd5c7888
// ============================================================
namespace Offsets {

    // ----------------------------------------------------------------
    // Verified from dump_enhanced.json (build PE_TS_0x6AB923E1 / v7.1)
    // ----------------------------------------------------------------
    constexpr uintptr_t RVA_App_GetTargetFrameRate    = 0x2086A7A0; // UnityEngine.Application::get_targetFrameRate
    constexpr uintptr_t RVA_App_SetTargetFrameRate    = 0x2086A7B0; // UnityEngine.Application::set_targetFrameRate
    constexpr uintptr_t RVA_Quality_SetVSyncCount     = 0x204C66A0; // UnityEngine.QualitySettings::set_vSyncCount
    constexpr uintptr_t RVA_Camera_GetFOV             = 0x203E7D20; // UnityEngine.Camera::get_fieldOfView
    constexpr uintptr_t RVA_Camera_SetFOV             = 0x203E7D30; // UnityEngine.Camera::set_fieldOfView
    constexpr uintptr_t RVA_Cinemachine_PushState     = 0x20EAF070; // CinemachineBrain::PushStateToUnityCamera (FOV + late lock)
    constexpr uintptr_t RVA_Camera_GetMain            = 0x203E92B0; // UnityEngine.Camera::get_main
    constexpr uintptr_t RVA_Component_GetTransform    = 0x1FF5E100; // UnityEngine.Component::get_transform
    constexpr uintptr_t RVA_Transform_GetPosition     = 0x202E7A30; // UnityEngine.Transform::get_position
    constexpr uintptr_t RVA_Transform_SetPosition     = 0x202E7A90; // UnityEngine.Transform::set_position
    constexpr uintptr_t RVA_Transform_GetForward      = 0x202E8270; // UnityEngine.Transform::get_forward
    constexpr uintptr_t RVA_Transform_GetRight        = 0x202E7EF0; // UnityEngine.Transform::get_right
    constexpr uintptr_t RVA_Chat_SkipStoryPlay        = 0x1B121540; // MoleMole.UIBaseChatPlayController::SkipStoryPlay
    constexpr uintptr_t RVA_ChatPlus_SkipStoryPlay    = 0x193DB420; // MoleMole.UIChatPlusPageController::SkipStoryPlay
    constexpr uintptr_t RVA_ChatPlus_Update           = 0x193DA020; // MoleMole.UIChatPlusPageController::Update
    constexpr uintptr_t RVA_MainCity_SkipStoryPlay    = 0x18643AA0; // MoleMole.UIMainCityChatPlayWidgetController::SkipStoryPlay
    constexpr uintptr_t RVA_MainCity_Update           = 0x186459F0; // MoleMole.UIMainCityChatPlayWidgetController::Update
    constexpr uintptr_t RVA_Buddy_GetSkillLevelByType = 0x13196C60; // MoleMole.InLevelBuddyDataItem::GetSkillLevelByType
    constexpr uintptr_t RVA_Avatar_SkinUnlock         = 0x13195420; // MoleMole.InLevelAvatarDataItem::InitAvatarSkinData
    constexpr uintptr_t RVA_Avatar_InitDataItem       = 0x131953D0; // MoleMole.InLevelAvatarDataItem::InitAvatarDataItem

    // ----------------------------------------------------------------
    // Populate via IDA Pro / zzz_ai_v2  (0x0 = safely skipped by SafeHook)
    // ----------------------------------------------------------------

    // --- Time / Physics ---
    // NOT USED: speedhack is implemented via QueryPerformanceCounter + GetTickCount64 hooks
    // (CE-style: multiply returned tick delta by game_speed each frame — no RVA needed)
    constexpr uintptr_t RVA_Time_SetTimeScale         = 0x0; // Not used — CE-style QPC/GTC64 speedhack instead

    // --- Combat (FGMEMAHOLPB Fighter architecture — verified via dump_enhanced.json + IDA Pro) ---
    // FGMEMAHOLPB::GNDDKFAPJOH(GKMDNEFCPIN hitInfo) — BeHit / TakeDamage
    //   +0xB0 = CampType (5 = TeamMember, 1 = TeamEvil), +0xDC = Vector3 pos
    constexpr uintptr_t RVA_OnBeingHit                = 0x1572E8D0; // FGMEMAHOLPB::IKAEHCJEGFG(GKMDNEFCPIN)
    constexpr uintptr_t RVA_TakeDamage                = 0x1572C580; // FGMEMAHOLPB::GNDDKFAPJOH(GKMDNEFCPIN)
    constexpr uintptr_t RVA_MultiHit                  = 0x1572C580; // Same hook: repeats oBeHit when CampType==1/6
    // CurEndurance (25) drain blocked in FGMEMAHOLPB/KBFJIEKNCHF::IKLEJJHOPEC
    constexpr uintptr_t RVA_SprintCooldown            = 0x15732730; // FGMEMAHOLPB::IKLEJJHOPEC (No Sprint/Dash CD)
    // FGMEMAHOLPB::IKLEJJHOPEC(BaseProperty, string, PropertyModifyFunction, double, double)
    //   BaseProperty: CurHP=0, CurSP=7, CurStun=11, CurEndurance=25, CurIndividualFever=59, CurRp=588
    //   PropertyModifyFunction: Add=1, Mul=2, Replace=3
    constexpr uintptr_t RVA_DamageMultiplier          = 0x15732730; // FGMEMAHOLPB::IKLEJJHOPEC (Property Modifier)
    constexpr uintptr_t RVA_PropMod_KBF               = 0x14AB8780; // KBFJIEKNCHF::IKLEJJHOPEC (Underlying prop modifier)
    constexpr uintptr_t RVA_SpecialEnergy             = 0x15732730; // CurSP (7) via IKLEJJHOPEC
    constexpr uintptr_t RVA_UltimateDecibel           = 0x15732730; // CurIndividualFever (59) via IKLEJJHOPEC
    constexpr uintptr_t RVA_AlwaysStun                = 0x15732730; // CurStun (11) via IKLEJJHOPEC
    constexpr uintptr_t RVA_InfiniteAssist            = 0x15732730; // CurRp (588) / CurEndurance (25) via IKLEJJHOPEC
    constexpr uintptr_t RVA_AirCombat_ParryHit        = 0x15EDF950; // HighLightAirCombatSubSystem::OnParryBeingHit
    constexpr uintptr_t RVA_AirCombat_ParryBtn        = 0x15EDECE0; // HighLightAirCombatSubSystem::OnParryAidBtnClicked
    // UIInLevelDamageTextContainerChildWindowController::FLEFCJCHHLH (spawns damage text + reads +0x37D/+0x380 + hitInfo+0xFC)
    constexpr uintptr_t RVA_ElementChanger            = 0x1A77A120; // UIInLevelDamageTextContainerChildWindowController::FLEFCJCHHLH
    constexpr uintptr_t RVA_AJHN_ApplyHit             = 0x151861F0; // AJHNCLKBPII::NONMCHCKNPL(Entity target, Entity source, DamageElementType, string)
    constexpr uintptr_t RVA_AJHN_ApplyHitAdv          = 0x15189A60; // AJHNCLKBPII::FHBCEDBPPBN(Entity target, Entity source, PJPPLJDJMCI, bool, bool, bool)
    constexpr uintptr_t RVA_LD_DecreaseHp             = 0x16E51F00; // LD_DecreaseHpNode::Invoke(Entity, PropModFn, float, float, bool, bool)
    constexpr uintptr_t RVA_LD_DecreaseSp             = 0x16E521E0; // LD_DecreaseSpNode::Invoke(Entity, PropModFn, float, float, bool)
    constexpr uintptr_t RVA_KBF_ModifyProp4           = 0x14AB4830; // KBFJIEKNCHF::HFCFILHCDLM(BaseProperty, string, PropertyModifyFunction, double)
    constexpr uintptr_t RVA_KBF_GetProp               = 0x14ABC7A0; // KBFJIEKNCHF::EONMOJMOLAE(BaseProperty, string) -> double
    constexpr uintptr_t RVA_Entity_GetCamp            = 0x12C5F380; // CJIJEOOILCE::LDNDFPNGOJC(Entity) -> CampType
    constexpr uintptr_t RVA_Entity_GetProps           = 0x1DCACBB0; // EDOAHBGKLCJ.LKLGLFPJJIF::HPEPKOHECNE(Entity) -> KBFJIEKNCHF*
    constexpr uintptr_t RVA_Element_VariantMap        = 0x1921ABF0; // BFNAJKJCFFJ::JNKLNAOCDHL(int, EVariantElement, DamageElementType)

    // --- Noclip / Fly ---
    constexpr uintptr_t RVA_Noclip_DetectCollisions   = 0x0; // Not used — uses GameObjectX::SetCollisionRecursively
    constexpr uintptr_t RVA_GetLocalAvatar            = 0x11845010; // LDGetLocalAvatarNode::GetLocalAvatar() -> Entity* (+0x40 = _rootTransform, +0x48 = _root)
    constexpr uintptr_t RVA_Fly_TeleportToPos         = 0x11829DB0; // GraphLogicUtil::TeleportToPos(Entity, Vector3, float, Action)
    constexpr uintptr_t RVA_Fly_SetCollision          = 0x205AEBE0; // Foundation.GameObjectX::SetCollisionRecursively(GameObject, bool)

    // --- Avatar / Character ---
    // InLevelAvatarDataItem::.ctor(int id, int level, int talent, Dict<Skill,byte>, bool, int, ShowWeapon, int passiveLv, int skinId, ...)
    constexpr uintptr_t RVA_Avatar_Level              = 0x13194F40; // InLevelAvatarDataItem::.ctor (Force Lv60 + Passive 6 + Talent 6)
    constexpr uintptr_t RVA_Avatar_Talent             = 0x13194F40; // Same ctor (R9D = talent)
    constexpr uintptr_t RVA_Avatar_SkillLevel         = 0x13196C60; // InLevelBuddyDataItem::GetSkillLevelByType (returns 12)

    // --- Enemy AI / Fighter Ticks ---
    constexpr uintptr_t RVA_DumbEnemies               = 0x1FDF4470; // BehaviorDesigner.Runtime.BehaviorManager::Update
    constexpr uintptr_t RVA_DumbEnemies_Fixed         = 0x1FDF47E0; // BehaviorDesigner.Runtime.BehaviorManager::FixedUpdate
    constexpr uintptr_t RVA_AI_SetActive              = 0x1182A300; // GraphLogicUtil::SetAIActive(Entity, bool, EPDGEEMFKLI)
    constexpr uintptr_t RVA_BattleRegion_Update       = 0x159FC1F0; // MoleMole.BattleRegionSubsystem::OnUpdate (per-frame battle tick)
    constexpr uintptr_t RVA_FreezeEnemies             = 0x157366D0; // FGMEMAHOLPB::LNIHDHOOLIO (set_Position)

    // --- World / Misc ---
    constexpr uintptr_t RVA_AutoDialogue              = 0x193DA020; // UIChatPlusPageController::Update (also MainCity @ 0x186459F0)
    constexpr uintptr_t RVA_Chat_GetCanAutoNext       = 0x1B1216B0; // UIBaseChatPlayController::GetCanAutoNext
    constexpr uintptr_t RVA_Chat_UpdateSkip           = 0x1B121660; // UIBaseChatPlayController::UpdateSkipState(node)
    constexpr uintptr_t RVA_Chat_StartSkip            = 0x1B1213F0; // UIBaseChatPlayController::StartSkipChat()
    constexpr uintptr_t RVA_Chat_OnNodeRun            = 0x1B1213A0; // UIBaseChatPlayController::OnNodeRun(node)
    constexpr uintptr_t RVA_TypeText_Skip             = 0x1B145C30; // TypeTextComponent::SkipTypeText()
    constexpr uintptr_t RVA_Galgame_SkipUI            = 0x1D39A420; // UIGalgamePageController::OnClickSkipUI()
    constexpr uintptr_t RVA_MainCity_StartSkip        = 0x18643470; // UIMainCityChatPlayWidgetController::StartSkipChat
    constexpr uintptr_t RVA_MainCity_ShowTrans        = 0x18647540; // UIMainCityChatPlayWidgetController::ShowTransition
    constexpr uintptr_t RVA_MainCity_GetOptBtn        = 0x186473C0; // UIMainCityChatPlayWidgetController::EELIADJCFCK(int)
    constexpr uintptr_t RVA_UIBtn_GetBase             = 0x12EFF520; // EBCLJGKEICM::EJEGPMMBOLC()
    constexpr uintptr_t RVA_UIBtn_Click               = 0x1C7E11C0; // FOKFPOHPJFF::EMAJJEHKOAC(UIButtonBase, bool)
    constexpr uintptr_t RVA_ChatPlus_StartSkip        = 0x193DB620; // UIChatPlusPageController::StartSkipChat
    constexpr uintptr_t RVA_CriVideo_Play             = 0x1950FA00; // CriWareVideoPlayer::Play (Cutscene skip)
    constexpr uintptr_t RVA_CriVideo_Stop             = 0x19510B00; // CriWareVideoPlayer::Stop
    constexpr uintptr_t RVA_CriVideo_Finish           = 0x1950F860; // CriWareVideoPlayer::Callback_PlayFinish
    constexpr uintptr_t RVA_MobVacuum                 = 0x157366D0; // FGMEMAHOLPB::LNIHDHOOLIO (set_Position)
    constexpr uintptr_t RVA_KillAura                  = 0x159FC1F0; // Uses BattleRegionSubsystem::OnUpdate + KBFJIEKNCHF (CurHP=0)
    constexpr uintptr_t RVA_InstantWin                = 0x151C7D40; // ExitDonjonUtils::EndBigSceneDungeon(bool success, Action, Action)
    constexpr uintptr_t RVA_Win_BossBeginEnd          = 0x13316990; // BossBattleSettlementSubsystem::BeginDungeonEnd(bool)
    constexpr uintptr_t RVA_Win_BossPrep              = 0x133172F0; // BossBattleSettlementSubsystem::PrepareBeforeSettle(FBGBMJOGMKH)
    constexpr uintptr_t RVA_Win_HadalPrep             = 0x15118A70; // HadalSettlementSubsystem::TryPrepareSettlement
    constexpr uintptr_t RVA_Win_HadalBeginEnd         = 0x15118EB0; // HadalSettlementSubsystem::BeginDungeonEnd(bool)
    constexpr uintptr_t RVA_Win_LDLevelEnd            = 0x1C2D5850; // LDLevelEndNode::Invoke
    constexpr uintptr_t RVA_RoleSelect_CollectUnowned = 0x1A1AE6C0; // UIRoleSelectPageContext::get_collectNotOwnedAvatars()
    constexpr uintptr_t RVA_RoleSelect_CanClick       = 0x1A2A4620; // UIRoleSelectPageController::CheckRoleBtnCanClick()

    // --- Real Combat Pipeline (OGBEGJDPEFG + KBFJIEKNCHF::FIHAPPLPPOA / HFCFILHCDLM) ---
    constexpr uintptr_t RVA_Combat_ResolveHit         = 0x0C98F990; // OGBEGJDPEFG::BIGIAFLOEOC(static: PJPPLJDJMCI, Entity target, GKMDNEFCPIN hitInfo, OGINGNBBIHJ, Entity attacker, ...)
    constexpr uintptr_t RVA_Combat_HitDirect          = 0x0C972CB0; // OGBEGJDPEFG::CCBJDJCEJAD(HJHDHIOGGAI, Entity)
    constexpr uintptr_t RVA_Combat_HitDirect2         = 0x11696CD0; // OGBEGJDPEFG::MAAAKJIDBIN(PJPPLJDJMCI, Entity)
    constexpr uintptr_t RVA_Combat_TryHit             = 0x0C968750; // OGBEGJDPEFG::FHMGDHLHHIB(PJPPLJDJMCI, Entity, bool, bool, bool)
    constexpr uintptr_t RVA_Combat_EntityTick         = 0x1413F3B0; // OGBEGJDPEFG.<>c::NJMDHEFLNJM(FHDIMDAKGBK) [per-frame live entity]
    constexpr uintptr_t RVA_Fighter_GetCamp           = 0x15732450; // FGMEMAHOLPB::GLICMBBGIEE() -> CampType
    constexpr uintptr_t RVA_KBF_PropModMain           = 0x14ABBD30; // KBFJIEKNCHF::FIHAPPLPPOA(BaseProperty, string, PropertyModifyFunction, double) [178 XREFs]
    constexpr uintptr_t RVA_KBF_PropModInner          = 0x14AB4A80; // KBFJIEKNCHF::HFCFILHCDLM(ECLBGHDMHCO, BaseProperty, string, PropertyModifyFunction, double)
    constexpr uintptr_t RVA_HitInfo_GetElem           = 0x145CA4F0; // GKMDNEFCPIN::MCPHBLNJKJH() -> DamageElementType
    constexpr uintptr_t RVA_HitInfo_GetSpecText       = 0x145F0130; // GKMDNEFCPIN::NMPFOLHLEEJ() -> SpecialDamageTextType
    constexpr uintptr_t RVA_Physics_MoveInst          = 0x13AE7700; // DFGPDHNCOOA::LFEFOKGGONN(float dt, NPMDJLIFFLE, CDPDIGIMILA, NGJAIKMBGIP)
    constexpr uintptr_t RVA_Physics_MoveStat          = 0x15FF83E0; // HEIBPCOLCEM::KIJOFENHPBD(float dt, NPMDJLIFFLE, CDPDIGIMILA, NGJAIKMBGIP)
    constexpr uintptr_t RVA_Entity_GetTimeScale       = 0x1E198510; // PPHFLDELMPF::KEIFOLELGLN(uint entityId) -> float
    constexpr uintptr_t RVA_Entity_GetID              = 0x1E41E370; // EcsEntity::get_entityID() -> uint
    constexpr uintptr_t RVA_Hack_SetInvincible        = 0x1510CE10; // HackControllableSubsystem::SetLocalAvatarInvincible(bool)
    constexpr uintptr_t RVA_Hack_ClearAlert           = 0x1510EC10; // HackControllableSubsystem::ClearMonsterAlertValueForInvincibleAvatar()
    constexpr uintptr_t RVA_Skin_AllowEquip           = 0x18D9AF90; // AKGLDEFIDDO::GLPGIFBEHHL(JFIPBFFKEPK) -> bool
    constexpr uintptr_t RVA_MonsterDB_EntryGetId      = 0x1D812D30; // PGLLFHGKHHF::MBILOJAMLHB() -> int
    constexpr uintptr_t RVA_MonsterDB_EntryGetName    = 0x1D8135D0; // PGLLFHGKHHF::OHDMOBOMHII() -> string
    constexpr uintptr_t RVA_Win_RequestDungeonEnd     = 0x151C86A0; // ExitDonjonUtils::RequestBigSceneDungeonEnd(bool, Action, Generic)
    constexpr uintptr_t RVA_MainCity_FinishChat       = 0x1A30FB70; // UIMainCityPageController::OnFinishChat()
    constexpr uintptr_t RVA_InLevel_FinishChat        = 0x1B2DDDE0; // UIInLevelMainPageController::OnFinishChat()
    constexpr uintptr_t RVA_Animator_SetSpeed         = 0x212EE240; // UnityEngine.Animator::set_speed(float)

    // --- Unlock All (Agents / Outfits) ---
    constexpr uintptr_t RVA_Agent_IsUnlocked          = 0x149FE530; // OGILPMBLOPO::AJLIMGMBDPO(OMAEGAOCBAK) -> true = LOCKED!
    constexpr uintptr_t RVA_Agent_IsTrial             = 0x149FC8B0; // OGILPMBLOPO::PGEINGDDCIH(OMAEGAOCBAK)
    constexpr uintptr_t RVA_Agent_CanUse              = 0x149FCD40; // OGILPMBLOPO::PHGDIMBJHGI(OMAEGAOCBAK, bool)
    constexpr uintptr_t RVA_Agent_Check1              = 0x149FC0E0; // OGILPMBLOPO::PLLDOPDELMM(OMAEGAOCBAK)
    constexpr uintptr_t RVA_Agent_Check2              = 0x149FC810; // OGILPMBLOPO::NLOLLAJLKGD(OMAEGAOCBAK)
    constexpr uintptr_t RVA_Agent_Check3              = 0x149FDA40; // OGILPMBLOPO::HJEONDPLLJD(OMAEGAOCBAK, int)
    constexpr uintptr_t RVA_Agent_GetLevel            = 0x17A252D0; // OMAEGAOCBAK::get_Level()
    constexpr uintptr_t RVA_Agent_GetStar             = 0x17A25310; // OMAEGAOCBAK::get_Star()
    constexpr uintptr_t RVA_Agent_GetSkillLv          = 0x17A27FB0; // OMAEGAOCBAK::KKOEAKKHDLE(EAvatarSkillType)
    constexpr uintptr_t RVA_Skin_IsSingle             = 0x114E8690; // BIKEIOMLFEL::PKGLCEAFOBO
    constexpr uintptr_t RVA_Skin_IsMulti              = 0x114E8530; // BIKEIOMLFEL::ANABBLGIGDN
    constexpr uintptr_t RVA_Skin_IsSkinGet            = 0x1BE11750; // UIActivityPinkRowWidgetController::IsSkinGet(int)
    constexpr uintptr_t RVA_Skin_IsOwned              = 0x1DED5D60; // PKPBBDALPCF::KNLKOBKHEEI(int skinID)
    constexpr uintptr_t RVA_Skin_IsOwnedObj           = 0x1DED5E80; // PKPBBDALPCF::KPMDFHLBJHJ(JFIPBFFKEPK)
    constexpr uintptr_t RVA_Skin_IsOwnedObj2          = 0x1DED3010; // PKPBBDALPCF::NADBKOPIJJI(JFIPBFFKEPK)
    constexpr uintptr_t RVA_Skin_SwitchTo             = 0x1B798310; // UIPlayerSkinSwitchWidgetController::SwitchToSkin(int skinID)
    constexpr uintptr_t RVA_Skin_OnClickSwitch        = 0x1B79B040; // UIPlayerSkinSwitchWidgetController::OnClickPreviewOrSwitchSkin()
    constexpr uintptr_t RVA_Skin_MgrIsOwned           = 0x1B8BFA60; // PFHAKLNCKDF::ABALIFBDANK(int skinId) -> bool
    constexpr uintptr_t RVA_Skin_MgrFilter            = 0x1B8BE150; // PFHAKLNCKDF::GFBAPJGPOJA(list, bool onlyOwned, bool onlyUnlocked)
    constexpr uintptr_t RVA_Skin_DataGetState         = 0x157603D0; // GBMDGBOCCGA::BJKKPIHLBKI(bool) -> HOCLIDLFNGK (1 = Owned)
    constexpr uintptr_t RVA_RoleSelect_InitList       = 0x149FBE40; // OGILPMBLOPO::OJJJGFLLELB(usage, sel, type, int, bool collectNotOwned)
    constexpr uintptr_t RVA_RoleSelect_MissionLock    = 0x1631B0F0; // MGEKLMJOFOC::IEKHADCMOHH(int avatarId) -> bool
    constexpr uintptr_t RVA_UID_TipsUpdate            = 0x1C028820; // UIFormalVersionTipsPopWindowController::Update()
    constexpr uintptr_t RVA_UID_TipsRefresh           = 0x1C029120; // UIFormalVersionTipsPopWindowController::CNKLEDENPBI()

    // --- Verified v14 Enums/XREFs: Sprint 2s CD, Full Element, Battle Win, UID ---
    constexpr uintptr_t RVA_Endurance_IsOut           = 0x19CFAC90; // IANICNCEMML::FDOFKCMFILK() -> bool (BuffGroupName::EnduranceOut)
    constexpr uintptr_t RVA_Endurance_GetCur          = 0x19CFA690; // IANICNCEMML::LLKOEAHDJMF() -> float
    constexpr uintptr_t RVA_Endurance_GetMax          = 0x19CFAAC0; // IANICNCEMML::EAIOHBFCHHA() -> float
    constexpr uintptr_t RVA_Endurance_Sprint          = 0x19CF98A0; // IANICNCEMML::OJMHJOPDOPO(PJPPLJDJMCI)
    constexpr uintptr_t RVA_Elem_FFP_Get              = 0x17EA3DD0; // LEOOINDNNDC::CBAGICKKNEA() -> FFPDONFPEEE
    constexpr uintptr_t RVA_Elem_Var1_Get             = 0x135F71F0; // LIHCPIBGFJD::PJKKBFHCFIJ() -> EVariantElement
    constexpr uintptr_t RVA_Elem_Var2_Get             = 0x12E688F0; // LMPCMNNFLHO::NFEAMFOMEOB() -> EVariantElement
    constexpr uintptr_t RVA_Elem_ApplyAttr            = 0x174135D0; // IBGFADKGGJE::KKMAAOOIAGI(Entity, DamageElementType, EVariantElement, float, int)
    constexpr uintptr_t RVA_Win_BattleEnd             = 0x13FF4CC0; // BDOOHAEFIKA::BEDOMMIBKKG(bool success)
    constexpr uintptr_t RVA_Win_BattleIsEnd           = 0x13FEE440; // BDOOHAEFIKA::LLBNHHLECFK()
    constexpr uintptr_t RVA_Win_LevelEndStatic        = 0x15F1A420; // LJNDAKGPLGB::ILDOKOBADNI(bool, bool, float, bool, Generic)
    constexpr uintptr_t RVA_UID_GetShown              = 0x1C029840; // UIFormalVersionTipsPopWindowController::GetShownUidText()
    constexpr uintptr_t RVA_UID_UpdateInfo            = 0x1C028270; // UIFormalVersionTipsPopWindowController::UpdateVersionInfo()

    // --- Database Enemy Transform (Daily Coffee removed) ---
    constexpr uintptr_t RVA_MonsterDB_GetAll          = 0x18F8C3E0; // DCBJJPCMBEN::HEOCKCBIPIM()
    constexpr uintptr_t RVA_MonsterDB_GetById         = 0x18F8C180; // DCBJJPCMBEN::KEPAGLBPLBM(int)
    constexpr uintptr_t RVA_Monster_Create            = 0x1B920670; // LDCreateMonsterNode::Invoke(int, string, CampType, MonsterIDType)
    constexpr uintptr_t RVA_Monster_CreateSync        = 0x13161AA0; // LDCreateMonsterSyncNode::CreateMonster(Flow, int, string, CampType, int, bool)
    constexpr uintptr_t RVA_Monster_WaveCreate        = 0x13D09190; // LDWaveMonster::CreateMonster
    constexpr uintptr_t RVA_Ability_Trigger           = 0x1C2DFF70; // LDTriggerEntityAbility::Invoke
    constexpr uintptr_t RVA_Hack_SwitchTo             = 0x15109C40; // HackControllableSubsystem::SwitchToControllable(Entity)
    constexpr uintptr_t RVA_Hack_OnUpdate             = 0x15108E00; // HackControllableSubsystem::OnUpdate()

    // --- UnityEngine / Dex Explorer RVAs ---
    constexpr uintptr_t RVA_Object_FindAll            = 0x202E3E30; // UnityEngine.Object::FindObjectsOfTypeAll(Type)
    constexpr uintptr_t RVA_Object_FindObjects        = 0x202E3D10; // UnityEngine.Object::FindObjectsOfType(Type)
    constexpr uintptr_t RVA_Object_GetName            = 0x202E2480; // UnityEngine.Object::get_name()
    constexpr uintptr_t RVA_Object_SetName            = 0x202DCD40; // UnityEngine.Object::set_name(string)
    constexpr uintptr_t RVA_Object_Instantiate        = 0x202E2CE0; // UnityEngine.Object::Instantiate(Object)
    constexpr uintptr_t RVA_Object_Destroy            = 0x202E3C40; // UnityEngine.Object::Destroy(Object)
    constexpr uintptr_t RVA_GO_GetTransform           = 0x203F55C0; // UnityEngine.GameObject::get_transform()
    constexpr uintptr_t RVA_GO_SetActive              = 0x203F5610; // UnityEngine.GameObject::SetActive(bool)
    constexpr uintptr_t RVA_GO_GetActiveSelf          = 0x203F5620; // UnityEngine.GameObject::get_activeSelf()
    constexpr uintptr_t RVA_GO_GetActiveHier          = 0x203F5630; // UnityEngine.GameObject::get_activeInHierarchy()
    constexpr uintptr_t RVA_GO_GetLayer               = 0x203F55D0; // UnityEngine.GameObject::get_layer()
    constexpr uintptr_t RVA_GO_SetLayer               = 0x203F55E0; // UnityEngine.GameObject::set_layer(int)
    constexpr uintptr_t RVA_GO_GetTag                 = 0x203F5680; // UnityEngine.GameObject::get_tag()
    constexpr uintptr_t RVA_GO_SetTag                 = 0x203F5690; // UnityEngine.GameObject::set_tag(string)
    constexpr uintptr_t RVA_GO_GetComponents          = 0x203F50F0; // UnityEngine.GameObject::GetComponents(Type)
    constexpr uintptr_t RVA_Transform_GetLocalPos     = 0x202E4AF0; // UnityEngine.Transform::get_localPosition()
    constexpr uintptr_t RVA_Transform_SetLocalPos     = 0x202E4BB0; // UnityEngine.Transform::set_localPosition(Vector3)
    constexpr uintptr_t RVA_Transform_GetEuler        = 0x202E7B70; // UnityEngine.Transform::get_eulerAngles()
    constexpr uintptr_t RVA_Transform_SetEuler        = 0x202E7CB0; // UnityEngine.Transform::set_eulerAngles(Vector3)
    constexpr uintptr_t RVA_Transform_GetLocalScale   = 0x202E84B0; // UnityEngine.Transform::get_localScale()
    constexpr uintptr_t RVA_Transform_SetLocalScale   = 0x202E8510; // UnityEngine.Transform::set_localScale(Vector3)
    constexpr uintptr_t RVA_Transform_GetParent       = 0x202E6450; // UnityEngine.Transform::get_parent()
    constexpr uintptr_t RVA_Transform_GetChildCount   = 0x202EA010; // UnityEngine.Transform::get_childCount()
    constexpr uintptr_t RVA_Transform_GetChild        = 0x202EA2B0; // UnityEngine.Transform::GetChild(int)
    constexpr uintptr_t RVA_Camera_WorldToScreen      = 0x203E8BC0; // UnityEngine.Camera::WorldToScreenPoint(Vector3)
    constexpr uintptr_t RVA_Behaviour_GetEnabled      = 0x1FD52290; // UnityEngine.Behaviour::get_enabled()
    constexpr uintptr_t RVA_Behaviour_SetEnabled      = 0x1FD522A0; // UnityEngine.Behaviour::set_enabled(bool)
    constexpr uintptr_t RVA_SceneMgr_GetCount         = 0x1FF6B740; // SceneManager::get_sceneCount()

    // --- Visuals ---
    constexpr uintptr_t RVA_UID_Getter                = 0x213C6AC0; // UnityEngine.UI.Text::set_text
    constexpr uintptr_t RVA_String_FastAlloc          = 0x1DE84000; // System.String::FastAllocateString

    // ================================================================
    // FUN TAB — Entity Transformer + Teleport to Quest
    // Find via IDA Pro: search MoleMole.EntityManager / MoleMole.SceneEntityModule
    //   then XREFs → GetEntityList, GetCount, GetByIndex, then entity->GetName()
    // ================================================================

    // --- Entity scanning ---
    // MoleMole.EntityManager singleton getter (search "EntityManager" in dump, find get_instance)
    constexpr uintptr_t RVA_EntityManager_GetInst     = 0x0; // EntityManager::get_Instance or Singleton

    // EntityManager::GetAllEntityList (returns List<BaseEntity> or similar)
    constexpr uintptr_t RVA_EntityManager_GetList     = 0x0; // GetAllEntityList / GetEntityList

    // EntityManager::GetEntityCount
    constexpr uintptr_t RVA_EntityManager_GetCount    = 0x0; // Count of live entities

    // BaseEntity / MonsterEntity name getter (entity->get_Name or entity->_configId)
    constexpr uintptr_t RVA_Entity_GetName            = 0x0; // e.g. MoleMole.BaseEntity::get_Name

    // BaseEntity Transform getter (entity->get_Transform)
    constexpr uintptr_t RVA_Entity_GetTransform       = 0x0; // MoleMole.BaseEntity::get_Transform

    // --- Entity type discriminator ---
    // MoleMole.MonsterEntity class check (IsInstance / GetType check via entity base vtable)
    constexpr uintptr_t RVA_MonsterEntity_GetType     = 0x0; // MonsterEntity type tag getter

    // --- Entity attack / ability trigger ---
    // MoleMole.BaseEntity::TriggerAction or ability trigger (search "TriggerAbility", "DoSkill")
    constexpr uintptr_t RVA_Entity_TriggerAbility     = 0x0; // TriggerAbility(abilityId, params)
    constexpr uintptr_t RVA_Entity_GetAbilityList     = 0x0; // GetAbilityList / ability name array

    // --- Avatar swap / transform ---
    // Switch player avatar model/data to match a target entity config
    // Found in dump: MoleMole.UIInLevelSwitchBtnPanelChildWindowController::SwitchAvatar
    // Verified: disassemble(GameAssembly.dll+0x176D4CD0) → typical IL2CPP managed method prologue
    constexpr uintptr_t RVA_AvatarSwitch              = 0x1C9C0150; // UIInLevelSwitchBtnPanelChildWindowController::SwitchAvatar (dump-verified)

    // --- Quest / teleport ---
    // MoleMole.UIUrbanMapTrackLineWidgetContext::GetTrackTargetWorldPositionInBigScene (returns Vector3)
    constexpr uintptr_t RVA_QuestMgr_GetActivePos     = 0x1A49E960; // GetTrackTargetWorldPositionInBigScene

    // MoleMole.QuestManager singleton getter
    constexpr uintptr_t RVA_QuestMgr_GetInst          = 0x0; // QuestManager::get_Instance


    // --- v4: dialogue auto-advance & finish (UIGalgamePageController / ChatPlus / MainCity) ---
    constexpr uintptr_t RVA_AvatarData_Ctor          = 0x17A25330; // OMAEGAOCBAK::.ctor(ulong, int, NCADIOKJGCI, int)
    constexpr uintptr_t RVA_AvatarData_NBDJJ         = 0x17A27DD0; // OMAEGAOCBAK::NBDJJAPGLCL() -> bool
    constexpr uintptr_t RVA_AvatarData_FJAHH         = 0x17A29A70; // OMAEGAOCBAK::FJAHHNAFOED() -> bool
    constexpr uintptr_t RVA_AvatarData_OEEJL         = 0x17A29C60; // OMAEGAOCBAK::OEEJLPMPNIP() -> bool
    constexpr uintptr_t RVA_AvatarData_BHLNG         = 0x17A2A140; // OMAEGAOCBAK::BHLNGLOHAAK() -> bool
    constexpr uintptr_t RVA_AvatarData_KDJGG         = 0x17A2A150; // OMAEGAOCBAK::KDJGGJFIGFM() -> bool
    constexpr uintptr_t RVA_AvatarData_DELHL         = 0x17A2A170; // OMAEGAOCBAK::DELHLLOGINH() -> bool
    constexpr uintptr_t RVA_Agent_Check4             = 0x149FDB20; // OGILPMBLOPO::KIEOMMFHKBO(OMAEGAOCBAK, int)
    constexpr uintptr_t RVA_Lineup_SlotLocked        = 0x199BD7E0; // UILineupSelectPageController::IsSlotLocked(int)
    constexpr uintptr_t RVA_Lineup_SelectRole        = 0x199BF720; // UILineupSelectPageController::SelectRole(int, OMAEGAOCBAK)
    constexpr uintptr_t RVA_TeamEdit_RefreshAv       = 0x13E22AF0; // UITeamEditIconWidgetController::RefreshAvatar(OMAEGAOCBAK, bool isLock)
    constexpr uintptr_t RVA_OILE_Check1              = 0x148AD330; // OILEOCPADGB::DHBLDMOKLFF(int)
    constexpr uintptr_t RVA_OILE_Check2              = 0x148AD9E0; // OILEOCPADGB::LDBCANEMAHJ(int)
    constexpr uintptr_t RVA_OILE_Check3              = 0x148AE110; // OILEOCPADGB::LOPMBFJMIGC(int)
    constexpr uintptr_t RVA_OILE_Check4              = 0x148AF370; // OILEOCPADGB::FHBJMGCBCOJ(int)
    constexpr uintptr_t RVA_OILE_Check5              = 0x148B0500; // OILEOCPADGB::EJBMKOGLEPD(int)
    constexpr uintptr_t RVA_OILE_Check6              = 0x148AF600; // OILEOCPADGB::GGIENNPOHOL(int)
    constexpr uintptr_t RVA_OILE_CheckTeam           = 0x148B0DF0; // OILEOCPADGB::OMNPKDNMPAL(int, int)

    constexpr uintptr_t RVA_Galgame_Update           = 0x1D395270; // UIGalgamePageController::Update (instance capture)
    constexpr uintptr_t RVA_Galgame_PlayExit         = 0x1D397760; // UIGalgamePageController::PlayExit()
    constexpr uintptr_t RVA_Galgame_StopPerform      = 0x1D398C70; // UIGalgamePageController::StopPerformRecord(bool)
    constexpr uintptr_t RVA_Galgame_TalkNext         = 0x1D399B60; // OnClickTalkUI(bool isAutoClick)
    constexpr uintptr_t RVA_Galgame_ChatNextBtn      = 0x1D39A1C0; // OnClickChatNextBtn
    constexpr uintptr_t RVA_Galgame_NarratorNext     = 0x1D39A170; // OnClickNarratorNextBtn
    constexpr uintptr_t RVA_Galgame_AutoPlayToggle   = 0x1D399010; // OnClickChangeAutoPlayState
    constexpr uintptr_t RVA_Galgame_AutoPlayOutside  = 0x1D3997F0; // OnClickChangeAutoPlayStateFromOutside()
    constexpr uintptr_t RVA_ChatPlus_Finish          = 0x193DBCB0; // UIChatPlusPageController::Finish()
    constexpr uintptr_t RVA_MainCityChat_Finish      = 0x186461A0; // UIMainCityChatPlayWidgetController::Finish()
    constexpr uintptr_t RVA_BaseChat_Finish          = 0x1B121340; // UIBaseChatPlayController::Finish()
    constexpr uintptr_t RVA_TypeText_Update          = 0x1B145520; // MoleMole.TypeTextComponent::Update
    constexpr uintptr_t RVA_TypeText_IsSkippable     = 0x1B145E50; // TypeTextComponent::IsSkippable() -> bool

    // --- v4: possession (proper public API, dump-verified) ---
    constexpr uintptr_t RVA_Hack_SwitchManual        = 0x1510FF50; // SwitchToControllableManually(Entity, Action)
    constexpr uintptr_t RVA_Hack_ExitManual          = 0x1510FFB0; // HackControllableSubsystem::ExitControllableManually(Action)

    // --- v5: outfits / skin equip ---
    constexpr uintptr_t RVA_SkinRsp_Patch            = 0x0;        // b__0 disabled; use PKPBBDALPCF/PFHAKLNCKDF/GBMDGBOCCGA/RoleCard hooks
    constexpr uintptr_t RVA_SkinCtrl_Refresh         = 0x1B799F30; // OnRefreshPlayerSkinSwitchTab
    constexpr uintptr_t RVA_Skin_GetStatus           = 0x1DED8990; // PKPBBDALPCF::LBAOGNMHNIE(JFIPBFFKEPK) -> KKFLLLGJFBI (Owned=2)
    constexpr uintptr_t RVA_Skin_CheckUnlockInt      = 0x1DED59A0; // PKPBBDALPCF::NOAKLJENDCA(int, bool) -> bool
    constexpr uintptr_t RVA_Skin_CheckAvatarUnlock   = 0x1DED9B30; // PKPBBDALPCF::KKLDPJCMICP(JFIPBFFKEPK) -> bool
    constexpr uintptr_t RVA_Skin_CheckTrialOrUnlock  = 0x1DEDB710; // PKPBBDALPCF::LPGCOJFONMM(int) -> bool
    constexpr uintptr_t RVA_Skin_MgrCheck1           = 0x1B8BD130; // PFHAKLNCKDF::BNPEEOPNNGP
    constexpr uintptr_t RVA_Skin_MgrCheck2           = 0x1B8BF530; // PFHAKLNCKDF::HALFLPPAFEJ
    constexpr uintptr_t RVA_Skin_CardRefresh1        = 0x1A1988A0; // UIPlayerSkinSwitchRoleCardWidgetController::RefreshByUIContext(Context)
    constexpr uintptr_t RVA_Skin_CardRefresh2        = 0x1A198B90; // UIPlayerSkinSwitchRoleCardWidgetController::RefreshByUIContext(AvatarForm)
    constexpr uintptr_t RVA_Skin_RefreshBtnState     = 0x1B79A870; // UIPlayerSkinSwitchWidgetController::RefreshBtnState()

    // --- v5: Monster Card DB + Localization + Transform/Spawn ---
    constexpr uintptr_t RVA_MonsterCardDB_GetAll     = 0x15727A90; // FGAMPOOFKBC::HEOCKCBIPIM() -> MKMNBLIPHGA[]
    constexpr uintptr_t RVA_MonsterCardDB_GetById    = 0x157280A0; // FGAMPOOFKBC::KEPAGLBPLBM(int) -> MKMNBLIPHGA
    constexpr uintptr_t RVA_MonsterCard_GetTitle     = 0x1D556020; // PACEBPFEDGI::PFNJFDDKIBF() -> string
    constexpr uintptr_t RVA_MonsterCard_GetName2     = 0x1D557610; // PACEBPFEDGI::HMHEPNDKJNN() -> string
    constexpr uintptr_t RVA_MonsterCard_GetName3     = 0x1D5588F0; // PACEBPFEDGI::COHJJFEKAGB() -> string
    constexpr uintptr_t RVA_MonsterCard_GetId1       = 0x1D555C20; // PACEBPFEDGI::BCEFPMMIKPN() -> int
    constexpr uintptr_t RVA_MonsterCard_GetId2       = 0x1D556140; // PACEBPFEDGI::GCBPCEEKCKB() -> int
    constexpr uintptr_t RVA_MonsterDB_EntryGetName2  = 0x1D8136F0; // PGLLFHGKHHF::LEHGOEDHENA() -> string
    constexpr uintptr_t RVA_MonsterDB_EntryGetName3  = 0x1D8151C0; // PGLLFHGKHHF::LNLGGLPHPLN() -> string
    constexpr uintptr_t RVA_MonsterDB_EntryIsValid1  = 0x1D813460; // PGLLFHGKHHF::CMHGKFABDNI() -> bool
    constexpr uintptr_t RVA_MonsterDB_EntryIsValid2  = 0x1D8140A0; // PGLLFHGKHHF::HCDIAAHANIL() -> bool
    constexpr uintptr_t RVA_MonsterDB_EntryIsValid3  = 0x1D814970; // PGLLFHGKHHF::HPFDHOGPHDD() -> bool
    constexpr uintptr_t RVA_TextMapGet               = 0x1CAB33C0; // UILocalizationText::TextMapGet(string, object[])

    // --- v5: Cursor unlock ---
    constexpr uintptr_t RVA_Cursor_InLevelMain       = 0x1B2CE830; // UIInLevelMainPageController::get_UICursorHideState
    constexpr uintptr_t RVA_Cursor_MonsterFantasy    = 0x1A0280A0; // UIMonsterFantasyInLevelMainPageController::get_UICursorHideState
    constexpr uintptr_t RVA_Cursor_TriggerShoot      = 0x1A492FE0; // UITriggerShootMainPageController::get_UICursorHideState
    constexpr uintptr_t RVA_Cursor_Companion         = 0x19465790; // UICompanionGamePageController::get_UICursorHideState
    constexpr uintptr_t RVA_Cursor_HsrTactics        = 0x1C0B55C0; // UIHsrTacticsMainPageController::get_UICursorHideState
    constexpr uintptr_t RVA_Roulette_CursorBase      = 0x15820390; // UIRouletteWidgetControllerBase::IsShowCursorMode
    constexpr uintptr_t RVA_Roulette_CursorCity      = 0x18654A20; // UIMainCityRoulettWidgetController::IsShowCursorMode
    constexpr uintptr_t RVA_InLevelMain_Update       = 0x1B2D7B70; // UIInLevelMainPageController::OnUpdate(float)

    // --- v5: Auto Parry / Auto Dodge / Skill CD / Movement / Fly / Alert ---
    constexpr uintptr_t RVA_AidAttack_Trigger1       = 0x180FA170; // LIJPKJANEGA::LGNGPCKIPIN
    constexpr uintptr_t RVA_AidAttack_Trigger2       = 0x180FC600; // LIJPKJANEGA::MLPCHELOPDP
    constexpr uintptr_t RVA_AidAttack_Trigger3       = 0x180FCEA0; // LIJPKJANEGA::LADPLDAPAAF
    constexpr uintptr_t RVA_AidAttack_FODG           = 0x1D565900; // LIJPKJANEGA::FODGKEBLGMC
    constexpr uintptr_t RVA_AidAttack_BEEE_Update1   = 0x1816FAC0; // BEEECHEOIEK::OCKLMHEPELA(bool)
    constexpr uintptr_t RVA_AidAttack_BEEE_Update2   = 0x1816FC20; // BEEECHEOIEK::IHCOPMFJOEA(bool)
    constexpr uintptr_t RVA_SwitchBtn_AidTrigger     = 0x1C9C07E0; // UIInLevelSwitchBtnPanelChildWindowController::DoAvatarAidTrigger
    constexpr uintptr_t RVA_SkillBtnD_UseSkill       = 0x1B75F1E0; // UIInLevelSkillButtonDChildWindowController::UseSkill
    constexpr uintptr_t RVA_SkillBtnBase_PtrDown     = 0x1AA58840; // UISkillButtonBaseController::OnPointerDown
    constexpr uintptr_t RVA_Endurance_Consume        = 0x19CFA770; // IANICNCEMML::GKBAOFJIBMF
    constexpr uintptr_t RVA_Endurance_Set            = 0x19CF9F40; // IANICNCEMML::FKGDLELFLBO(float)
    constexpr uintptr_t RVA_SkillCD_GetCD            = 0x14B4EA40; // BCBBEDMOKIF::FOMMMNMALEO() -> float
    constexpr uintptr_t RVA_SkillCD_GetRem           = 0x14B4EC30; // BCBBEDMOKIF::DEPOCHAPEDF() -> float
    constexpr uintptr_t RVA_SkillCD_GetRem2          = 0x14B4EC40; // BCBBEDMOKIF::DBMLIDEKENA() -> float
    constexpr uintptr_t RVA_SkillCD_GetState         = 0x1AA5C940; // UISkillButtonBaseController::EIOEPKJHBNI(BCBBEDMOKIF) -> BtnCDState
    constexpr uintptr_t RVA_Buff_CheckGroup          = 0x1378D750; // BLHPPOCMEGD::OAAKHAOBLNI(BuffGroupName) -> bool
    constexpr uintptr_t RVA_Skill_CheckCD_Node       = 0x18C8BB50; // CheckSkillCD::OnUpdate() -> TaskStatus
    constexpr uintptr_t RVA_Elem_AttackParam1        = 0x15614D60; // IMFHHMKGLHG::KAHDFDLKCMK
    constexpr uintptr_t RVA_Elem_AttackParam2        = 0x15614F40; // IMFHHMKGLHG::PJPMNEMEHCJ
    constexpr uintptr_t RVA_Elem_Check1              = 0x1A15C5A0; // INMMGODNDPN
    constexpr uintptr_t RVA_Elem_Check2              = 0x1A15C6F0; // INMMGODNDPN
    constexpr uintptr_t RVA_RootMotion_OnAnimMove    = 0x137AB100; // MonoRootMotion::OnAnimatorMove
    constexpr uintptr_t RVA_PhysMove_CtrlSetSpeed    = 0x10454BA0; // DKDEPLEBEDP::EIMMOJBJLJK(float)
    constexpr uintptr_t RVA_MoveCtrl_SetPosVec       = 0x13CF2030; // HGLAOCIPGAH::JELAOFCANME(Vector3, bool)
    constexpr uintptr_t RVA_MoveCtrl_SetPosVec1      = 0x13CF1880; // HGLAOCIPGAH::BCJKJMENJBN(Vector3)
    constexpr uintptr_t RVA_NPM_SetPos               = 0x136AE4F0; // NPMDJLIFFLE::LNIHDHOOLIO
    constexpr uintptr_t RVA_Alert_SetOnUpdate        = 0x1D728C30; // SetAlertValue::OnUpdate
    constexpr uintptr_t RVA_Alert_HoldOnUpdate       = 0x152FC570; // HoldAlertValue::OnUpdate
    constexpr uintptr_t RVA_Alert_WriteOnUpdate      = 0x137A3E80; // WriteAlertValueTo::OnUpdate
    constexpr uintptr_t RVA_Alert_FilterPass         = 0x1AB1DF30; // ConfigTargetMonsterUseAlertValueFilter::ValuePass
    constexpr uintptr_t RVA_Hatred_TickLine          = 0x13D323F0; // MonsterHatredLineSubSystem::TickHatredLine

    // --- v4/v5: DEX explorer (export-free reflection + reparenting) ---
    constexpr uintptr_t RVA_Object_GetType           = 0x1F322D30; // System.Object::GetType() -> RuntimeType
    constexpr uintptr_t RVA_Resources_FindAll        = 0x2060C3C0; // UnityEngine.Resources::FindObjectsOfTypeAll(Type)
    constexpr uintptr_t RVA_Component_GetGameObject  = 0x1FF5E110; // UnityEngine.Component::get_gameObject()
    constexpr uintptr_t RVA_GO_GetComponentsWrap     = 0x203F50F0; // UnityEngine.GameObject::GetComponents(Type) wrapper
    constexpr uintptr_t RVA_Transform_SetParent      = 0x202E8570; // UnityEngine.Transform::SetParent(Transform)
    constexpr uintptr_t RVA_Transform_SetParentW     = 0x202E8580; // UnityEngine.Transform::SetParent(Transform, bool)

    // --- v5.1: verified additions from dump_max_v25 ---
    constexpr uintptr_t RVA_Skin_GetStatusInt        = 0x1DED8A40; // PKPBBDALPCF::LBAOGNMHNIE(int) -> KKFLLLGJFBI (Owned=2)
    constexpr uintptr_t RVA_Lineup_WidgetSetLocked   = 0x1B76DA60; // UILineupRoleSelectWidgetController::SetLocked(bool)
    constexpr uintptr_t RVA_Lineup_WidgetSetSel      = 0x1B76DAF0; // UILineupRoleSelectWidgetController::SetSelectable(bool)
    constexpr uintptr_t RVA_Lineup_WidgetIsSel       = 0x1B76F280; // UILineupRoleSelectWidgetController::IsSelectable()
    constexpr uintptr_t RVA_Lineup_WidgetRefreshBtn  = 0x1B76EEE0; // UILineupRoleSelectWidgetController::RefreshSelectButton(bool, bool)
    constexpr uintptr_t RVA_MonsterCardDB_Init       = 0x15727B50; // FGAMPOOFKBC::HMOBONMPDBP()
    constexpr uintptr_t RVA_MonsterCardDB_GetByCard  = 0x15727E50; // FGAMPOOFKBC::DGIHJDOIJOF(int)
    constexpr uintptr_t RVA_MonsterDB_Init           = 0x18F8BEA0; // DCBJJPCMBEN::HMOBONMPDBP()
    constexpr uintptr_t RVA_MonsterDB_GetByKey       = 0x18F8C4A0; // DCBJJPCMBEN::DGIHJDOIJOF(int)
    constexpr uintptr_t RVA_Monster_CreateSyncStart  = 0x13161510; // LDCreateMonsterSyncNode::OnPostGraphStarted()
    constexpr uintptr_t RVA_Monster_CreateStart      = 0x1B9211D0; // LDCreateMonsterNode::OnGraphStarted()
    constexpr uintptr_t RVA_UILocText_ForceRefresh   = 0x1CAB43B0; // UILocalizationText::ForceRefreshText()

    // --- v6: Freeze/Hang Fixes, Outfit Equip, Lineup Unlock, Godmode Unhittable, Auto Parry/Dodge, Real Speed, Attack Auto-Detect ---
    // System managers & ECS
    constexpr uintptr_t RVA_ACHND_OnCreate           = 0x1B393660; // ACHNDGNCMIG::OnCreate()
    constexpr uintptr_t RVA_ACHND_GetEntity          = 0x1B3B6D00; // ACHNDGNCMIG::MIOLFHCKJFJ(int) -> Entity
    constexpr uintptr_t RVA_PAJON_OnCreate           = 0x15920890; // PAJONFIMCHG::OnCreate()
    constexpr uintptr_t RVA_PAJON_GetByType          = 0x130EC6E0; // PAJONFIMCHG::BEKNAFJOOGB(EntityType) -> List<Entity>
    constexpr uintptr_t RVA_EBM_Ctor                 = 0x19B6A4E0; // EBMFEDMFEOH::.ctor(DHEFNGHKNPN)
    constexpr uintptr_t RVA_EBM_CreateMonster        = 0x19B6BCC0; // EBMFEDMFEOH::AAINHJNCBEJ(uint id, Vec3, float, CampType, ...) -> uint
    constexpr uintptr_t RVA_DHEF_GetEbm              = 0x1441DBD0; // DHEFNGHKNPN::ABHDBILJNCD() -> EBMFEDMFEOH
    constexpr uintptr_t RVA_Ecs_IsValid              = 0x1E41FDB0; // Nap.NapECS.EcsEntity::IsValid() -> bool
    constexpr uintptr_t RVA_Ecs_GetCompById          = 0x1E420800; // Nap.NapECS.EcsEntity::GetComponent(int classID)
    constexpr uintptr_t RVA_Action_Invoke            = 0x1F376720; // System.Action::Invoke()

    // Real Speed / BehaviorManager Tick
    constexpr uintptr_t RVA_Phys_GetTimeScale2       = 0x1E1934F0; // PPHFLDELMPF::JAEOEEIBHIN(uint, float) -> float
    constexpr uintptr_t RVA_Behavior_Tick            = 0x1FDF4B10; // BehaviorDesigner.Runtime.BehaviorManager::Tick(BehaviorTree)
    constexpr uintptr_t RVA_Behavior_FixedTick       = 0x1FDF48E0; // BehaviorDesigner.Runtime.BehaviorManager::FixedTick(BehaviorTree)

    // Godmode Complete Unhittable (pre-hit-reaction pipeline)
    constexpr uintptr_t RVA_God_TryHit               = 0x0C968750; // OGBEGJDPEFG::FHMGDHLHHIB(...) -> void
    constexpr uintptr_t RVA_God_BldkHit              = 0x116A4C70; // OGBEGJDPEFG::BLDKGLGKPPA(...) -> ADJLOHJKBIO
    constexpr uintptr_t RVA_God_HitReact             = 0x116A1B50; // OGBEGJDPEFG::HEFHOBACJDH(...) -> ADJLOHJKBIO
    constexpr uintptr_t RVA_Og_SetInvinc             = 0x116AD100; // OGINGNBBIHJ::JEIDIJKHHPE(int) -> void

    // Auto Parry & Auto Dodge
    constexpr uintptr_t RVA_Aid_Update               = 0x180F8C00; // LIJPKJANEGA::Update() -> void
    constexpr uintptr_t RVA_Aid_Dispatch1            = 0x180F8F30; // LIJPKJANEGA::LCMEKFJFIIJ(...)
    constexpr uintptr_t RVA_Aid_Dispatch2            = 0x180FBDA0; // LIJPKJANEGA::CBOPICAIECP(...)
    constexpr uintptr_t RVA_Aid_CanTrigger1          = 0x1816FAB0; // BEEECHEOIEK::HFNNNMCHHPK() -> bool
    constexpr uintptr_t RVA_Aid_CanTrigger2          = 0x1816FE90; // BEEECHEOIEK::GJEBALDJJKJ() -> bool
    constexpr uintptr_t RVA_Aid_BtnCheck             = 0x1BD237E0; // UIInLevelAidAttackBtnChildWindowController::DGFMJOOKKFG() -> bool
    constexpr uintptr_t RVA_Aid_BtnClick             = 0x1BD25410; // UIInLevelAidAttackBtnChildWindowController::IEPEHPMDELB() -> void
    constexpr uintptr_t RVA_SkillBtnD_DodgeCheck     = 0x13217D30; // CJIJEOOILCE::OFOBNHKPMCP(bool) -> void

    // Full Element Changer (damage + anomaly + multipliers)
    constexpr uintptr_t RVA_Elem_DmgMod1             = 0x1731ADF0; // EOCKGPNJOPH::LEMMAHINIKG(DamageElementType, EVariantElement) -> float
    constexpr uintptr_t RVA_Elem_DmgMod2             = 0x1BFEBCE0; // GBCLCLJAOJH::LEMMAHINIKG(DamageElementType, EVariantElement) -> float
    constexpr uintptr_t RVA_Elem_DciMod1             = 0x18F95840; // DCIKMIDIKOD::JGIBEKHBMMH(GKMDNEFCPIN, ConfigEntityAttackProperty)
    constexpr uintptr_t RVA_Elem_DciMod2             = 0x18F95A10; // DCIKMIDIKOD::DAHKOHJLEGC(GKMDNEFCPIN)

    // Unlock All Outfits (Proxy equip + Agent filter/equip)
    constexpr uintptr_t RVA_Skin_ChangeSkin          = 0x19120660; // UIPlayerAccessoryPageController::ChangeSkin(int)
    constexpr uintptr_t RVA_Skin_SendSave            = 0x191228D0; // UIPlayerAccessoryPageController::SendSaveRequest(JFIPBFFKEPK, List<int>)
    constexpr uintptr_t RVA_Skin_EquipProxyRpc       = 0x1DED9830; // PKPBBDALPCF::JKFBIFJCCMB(int, Action)
    constexpr uintptr_t RVA_Skin_GetEquippedProxy    = 0x1DED3290; // PKPBBDALPCF::FGOHNENDBLL(int) -> int
    constexpr uintptr_t RVA_Skin_GetEquippedProxy2   = 0x1DED72B0; // PKPBBDALPCF::DDIBJIGCLNA(int) -> int
    constexpr uintptr_t RVA_Skin_MgrList             = 0x1B8B6660; // PFHAKLNCKDF::MMHJIIFEANG(uint, bool onlyOwned, bool onlyUnlocked)
    constexpr uintptr_t RVA_Skin_MgrEquip            = 0x1B8BE610; // PFHAKLNCKDF::MNEKHCDGGHC(GBMDGBOCCGA, Action)
    constexpr uintptr_t RVA_Skin_MgrGetCur           = 0x1B8B8F80; // PFHAKLNCKDF::FIALDHGCOIE(uint, bool) -> GBMDGBOCCGA
    constexpr uintptr_t RVA_Skin_MgrGetId            = 0x1B8BB460; // PFHAKLNCKDF::GNBAJNFOKMI(uint) -> uint
    constexpr uintptr_t RVA_Skin_MgrGetId2           = 0x1B8BCC10; // PFHAKLNCKDF::JAFFOJHNENM(int, bool) -> int
    constexpr uintptr_t RVA_Skin_MgrCheck3           = 0x1B8C0120; // PFHAKLNCKDF::NFEIMOCFAGN(uint, uint) -> bool
    constexpr uintptr_t RVA_Skin_MgrCheck4           = 0x1B8BE600; // PFHAKLNCKDF::BFGKMMFHJDD() -> bool
    constexpr uintptr_t RVA_Skin_SetAgentRpc         = 0x19ED0260; // JDMBCCAPNJJ::KNPLJCCLDMH(int, uint)

    // Unlock All Agents in Combat Lineup
    constexpr uintptr_t RVA_RoleSel_BuildList        = 0x1A2A0730; // UIRoleSelectPageController::HGPDAPKEDHK(...)
    constexpr uintptr_t RVA_RoleSel_FilterItem       = 0x1A2A9E40; // UIRoleSelectPageController::OEKDFOAPCCK(...)
    constexpr uintptr_t RVA_RoleSel_CanUseRole       = 0x13A12400; // GKFDJBEDGLM::PJEAHBLNDGC(int) -> bool
    constexpr uintptr_t RVA_RoleSel_TrialType        = 0x17A27E60; // OMAEGAOCBAK::KEHFJMNMBBD() -> OLKCFIGGDNI
    constexpr uintptr_t RVA_Lineup_CheckReady        = 0x199C3EA0; // UILineupSelectPageController::DPDOALFIOCE(int) -> bool
    constexpr uintptr_t RVA_Lineup_Check2            = 0x199BBC80; // UILineupSelectPageController::FBEHOIGCMPD() -> bool
    constexpr uintptr_t RVA_Lineup_BeginBattle       = 0x199BDD10; // UILineupSelectPageController::DoBeginBattle(CHGCELJKKPK)

    // Attack Triggering & Auto-Detection
    constexpr uintptr_t RVA_Skill_TriggerByName      = 0x174B8280; // CHEDKKKHMBJ::IKOIBONMPKE(CDAJIJIPMLM, string) -> BCBBEDMOKIF
    constexpr uintptr_t RVA_Skill_TriggerExec        = 0x174B9680; // CHEDKKKHMBJ::PEAAFHBGMOO(CDAJIJIPMLM, BCBBEDMOKIF, bool, int?)
    constexpr uintptr_t RVA_AnimCtrl_GetEvents       = 0x10452CE0; // DKDEPLEBEDP::JNINBKGABOL() -> List<ConfigEntityAnimEventGroup>
    constexpr uintptr_t RVA_AnimCtrl_Trigger         = 0x10454C50; // DKDEPLEBEDP::DIDNGLIKGGE(string)
    constexpr uintptr_t RVA_AnimCtrl_SetTrigger      = 0x10455210; // DKDEPLEBEDP::OGOOBBNNGLO(string)
    constexpr uintptr_t RVA_SkillComp_GetClassId     = 0x15AAA260; // CDAJIJIPMLM::GetClassID() -> int
    constexpr uintptr_t RVA_AnimComp_GetClassId      = 0x10451E20; // (dynamic scan fallback or vtable match)
} // namespace Offsets
