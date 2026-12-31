



+// ============================================================
+//  FF_Offsets.h — Free Fire v1.135.1 (com.dts.freefireth)
+//  Kütüphane: libil2cpp.so (arm64-v8a)
+//  Kaynak: Il2CppDumper v31 dump — 2026-12-18
+//  Dump By @davutbydev Telegram davutbymods
+// ============================================================
#ifndef FF_OFFSETS_H
#define FF_OFFSETS_H

// ---------- Unity: Camera ----------
#define FF_CAM_GET_MAIN             0x9ED5708  // Camera.get_main() -> Camera*
#define FF_CAM_WORLD_TO_SCREEN      0x9ED538C  // Camera.WorldToScreenPoint(Vector3) -> Vector3
#define FF_CAM_SCREEN_TO_WORLD      0x9ED53A4  // Camera.ScreenToWorldPoint(Vector3) -> Vector3
#define FF_CAM_PIXEL_WIDTH          0x9ED4B88  // Camera.get_pixelWidth() -> int
#define FF_CAM_PIXEL_HEIGHT         0x9ED4BC4  // Camera.get_pixelHeight() -> int
#define FF_CAM_FOV                  0x9ED3DD0  // Camera.get_fieldOfView() -> float

// ---------- Unity: Transform/GameObject ----------
#define FF_COMP_GET_TRANSFORM       0x9F19AA8  // Component.get_transform() -> Transform*
#define FF_GO_GET_TRANSFORM         0x9F1B344  // GameObject.get_transform() -> Transform*
#define FF_TR_GET_POSITION          0x9F254DC  // Transform.get_position() -> Vector3
#define FF_TR_SET_POSITION          0x9F2557C  // Transform.set_position(Vector3)
#define FF_TR_GET_FORWARD           0x9F25AB4  // Transform.get_forward() -> Vector3
#define FF_TR_GET_RIGHT             0x9F258B4  // Transform.get_right() -> Vector3
#define FF_TR_GET_UP                0x9F259B4  // Transform.get_up() -> Vector3
// Physics.Raycast/RaycastNonAlloc: RVA -1 (engine-internal, il2cpp'de hook'lanamaz)

// ---------- GameFacade (static yardımcılar) ----------
#define FF_GFA_CURRENT_LOCAL_PLAYER 0x73F4E90  // static Player CurrentLocalPlayer()
#define FF_GFA_LOCAL_OR_OBSERVER    0x73F2A8C  // static Player GetLocalPlayerOrObServer()
#define FF_GFA_LOCAL_PLAYER_ID      0x73F63D4  // static HMGPJFPFGNN CurrentLocalPlayerID()
#define FF_GFA_LOCAL_TEAM_INDEX     0x73F6B14  // static uint CurrentLocalPlayerTeamIndex()
#define FF_GFA_IS_LOCAL_TEAMMATE    0x73F5670  // static bool IsLocalTeammate(Player)
#define FF_GFA_IS_SAME_TEAM         0x73F5788  // static bool IsSameTeam(Player, Player)
#define FF_GFA_CHECK_SAME_TEAM      0x73FE278  // static bool CheckSameTeam(Player, Player)
#define FF_GFA_IS_SAME_FACTION      0x73FDBF8  // static bool IsSameFaction(Player, Player)
#define FF_GFA_IS_LOCAL_OR_TARGET   0x73F7B64  // static bool IsLocalPlayerOrObserverTarget(id)
#define FF_GFA_TARGET_IS_TEAMMATE   0x73F7C80  // static bool IsLocalPlayerOrObserverTargetTeammate(id)
#define FF_GFA_PLAYER_BY_ID         0x73F5FD8  // static AttackableEntity GetPlayerByID...(id)
#define FF_GFA_LOCAL_TEAM           0x73F6CAC  // static MatchTeam CurrentLocalTeam()
#define FF_GFA_TEAMMATE_BY_INDEX    0x73F6E70  // static Player GetLocalTeammateByTeamIndex(int)
#define FF_GFA_USER_ID              0x73F4D64  // static ulong GetLocalPlayerUserID()
#define FF_GFA_FPP_MODE             0x73F5C0C  // static bool IsLocalPlayerOrObServerFPPMode()
#define FF_GFA_UNLIMITED_AMMO       0x7409994  // static bool IsUnlimitedAmmo()
#define FF_GFA_CAM_MANAGER          0x73FF760  // static CameraControllerManager CurrentCameraControllerManager()

// ---------- Player ----------
#define FF_PLAYER_TAKEDAMAGE_V      0x72874B8  // override void TakeDamage(dmgInfo, weaponDyn, List<float>, uint)
#define FF_PLAYER_CANFIRE_STATE     0x7393AB4  // bool CanFireByCurrentState()
#define FF_PLAYER_GET_LASTFIRE      0x7216510  // float get_LastStartFireTime()
#define FF_PLAYER_SET_LASTFIRE      0x7216518  // void set_LastStartFireTime(float)
#define FF_PLAYER_STOPFIRE          0x728F594  // virtual void StopFire(type)
#define FF_PLAYER_MOVESPEED_FPP     0x73358B8  // float GetMoveSpeedForFPPMode()
#define FF_PLAYER_WHOLEBODY_SPEED   0x72D1014  // float WholeBodyFiringMoveSpeed()
#define FF_PLAYER_AIM_ROTATION      0x720E8F4  // Quaternion GetAimRotation()
#define FF_PLAYER_HEAD_BONE_TR      0x7222278  // Transform get_HeadBoneTransform()
#define FF_PLAYER_HEAD_TF           0x72A5E34  // virtual Transform GetHeadTF()
#define FF_PLAYER_HEAD_COLLIDER     0x72C79C8  // Collider GetHeadColliderForHitReport(Collider)
#define FF_PLAYER_ON_AWAKE          0x7235574  // protected override void OnAwake()
#define FF_PLAYER_ON_DESTROY        0x722E910  // protected override void OnOnDestroy()
#define FF_PLAYER_LATE_UPDATE       0x727726C  // private void LateUpdate()
#define FF_PLAYER_RECYCLE           0x7224F54  // override bool Recycle()
#define FF_PLAYER_CTOR              0x72D8E00  // .ctor()
#define FF_PLAYER_IS_TEAMMATE_I     0x723B684  // virtual bool IsLocalTeammate(bool)
#define FF_PLAYER_VEHICLE_CANFIRE   0x7246C34  // bool IsVehicleWeaponCanFire()
#define FF_PLAYER_KNOCKDOWN_PRI     0x7342518  // bool get_IsKnockDownFromPRI()
#define FF_PLAYER_DMG_BY_KNIFE      0x7311B48  // bool CheckTakeDamageByKnife(...)
#define FF_PLAYER_DMG_FROM_FRONT    0x7311C50  // bool CheckTakeDamageFromFront(...)

// ---------- PlayerNetwork ----------
#define FF_PN_TAKEDAMAGE            0x762F850  // override int TakeDamage(int dmg, id, dmgInfo, int, Vector3, Vector3, List<float>, weaponDyn, uint)
#define FF_PN_SYNC_START_FIRE       0x761DA4C  // virtual void SyncStartFire(byte)
#define FF_PN_SYNC_WHOLEBODY_FIRE   0x761DEA4  // virtual void SyncStartWholeBodyFire(byte, uint)
#define FF_PN_SYNC_STOP_FIRE        0x761F78C  // virtual void SyncStopFire()
#define FF_PN_STOPFIRE              0x76315B4  // override void StopFire(type)

// ---------- AttackableEntity (Player base) ----------
#define FF_AE_TAKEDAMAGE_V          0x7495350  // virtual void TakeDamage(dmgInfo, weaponDyn, List<float>, uint)
#define FF_AE_IS_DEAD               0x7495014  // bool get_IsDead()
#define FF_AE_SET_IS_DEAD           0x749505C  // void set_IsDead(bool)
#define FF_AE_ON_DESTROY            0x7495654  // protected override void OnOnDestroy()

// ---------- MatchGame ----------
#define FF_MG_CAN_TAKE_DAMAGE       0x7573EF8  // virtual bool CanTakeDamage(Player attacker, victim, weaponData)
#define FF_MG_CAN_FIRE              0x7574BE4  // virtual bool CanFire(Player)
#define FF_MG_UNLIMITED_AMMO_SET    0x7574EC8  // virtual bool GetOverrideUnlimitedAmmoSetting()
#define FF_MG_ON_AWAKE              0x756A524  // protected override void OnAwake()
#define FF_MG_ON_LATE_UPDATE        0x756CCBC  // protected override void OnLateUpdate()

// ---------- CameraControllerBase ----------
#define FF_CCB_GUNFEEL_RECOIL       0x74AF368  // void StartGunFeelSpringRecoil(Vector2, float, float, Vector2)
#define FF_CCB_RESET_RECOIL         0x74AF560  // void ResetGunFeelSpringRecoil()
#define FF_CCB_LATE_UPDATE          0x74AF758  // private void LateUpdate()

// ---------- WeaponPropertyUtil ----------
#define FF_WPU_RECOIL_FORMULA       0x5AF3130  // static float RecoilFormula(float[], float[], uint, float...)
#define FF_WPU_SHOULD_REPLACE_ACC   0x5AF3314  // static bool ShouldReplaceAccuracyWithRecoil(uint)
#define FF_WPU_GET_RECOIL_PROPERTY  0x5AF20D4  // private static void GetWeaponRecoilProperty(uint, weaponData, out...)

// ---------- PlayerAttributes ----------
#define FF_PA_SET_RUN_SPEED_SCALE   0x7FC11B8  // void SetSpecialRunSpeedScale(key, float)
#define FF_PA_RESET_RUN_SPEED_SCALE 0x7FCA92C  // void ResetSpecialRunSpeedScale(key)
#define FF_PA_GET_RUN_SPEED_SCALE   0x7FCB0BC  // float GetSpecialRunSpeedScale(key)

// ---------- GameFacade misc ----------
#define FF_GFA_HEAL_EFFECT_RES      0x740FDD4  // static ResourceID GetHealEffectResourceId(Player)

#endif // FF_OFFSETS_H