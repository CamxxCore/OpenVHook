# GTA V master entity and vehicle layouts

These records belong to the symbolized Windows GTA V `game_win64_master.exe`, SHA-256 `af3058a2dc007ae39aabcc04cad1764d6d1bca12c7eaf8f8c30e3ab0735b1651`, image base `0x140000000`. They were read from the PDB-imported UDTs in the V IDB on port 13339. All offsets are hexadecimal bytes from the complete object's primary base. Bitfield offsets are numbered from the low bit of the indicated byte.

| V class | Primary base at +0 | Complete size | IDA UDT effective alignment | First directly declared storage |
| --- | --- | ---: | ---: | --- |
| `rage::fwExtensibleBase` | `rage::fwRefAwareBase` | `0x20` | 8 | `+10 m_extensionList` |
| `rage::fwEntity` | `rage::fwExtensibleBase` | `0xC0` | 16 | `+20 m_pArchetype` |
| `CEntity` | `rage::fwEntity` | `0xD0` | 8 | `+C0 m_nFlags` |
| `CDynamicEntity` | `CEntity` | `0x180` | 8 | `+D0 m_networkObject` |
| `CPhysical` | `CDynamicEntity` | `0x310` | 16 | `+180 m_MatrixTransformPtr` |
| `CVehicle` | `CPhysical` | `0x1470` | 16 | `+310 m_lightCoverState` |

The alignment column records IDA's `udt_type_data_t.effalign` for each individual imported UDT. In particular, the reported 8 for `CEntity` and `CDynamicEntity` coexists with an inherited 16-byte-aligned transform. A consumer reconstructing the C++ classes must also account for inherited member alignment.

## V access and ownership

| V offset | Owner | PDB member | Machine-code cross-check or use |
| --- | --- | --- | --- |
| `+30` | `rage::fwEntity` | `rage::phInst *m_CurrentPhysicsInst` | Independent of the dynamic-component pointer at +50. |
| `+50` | `rage::fwEntity` | `rage::fwDynamicEntityComponent *m_DynamicEntityComponent` | V `CEntity::GetIsStatic` at `0x14091AF1C` reads this pointer and, when present, tests the pointer at component +50. |
| `+60` | `rage::fwEntity` | `rage::fwMatrixScaledTransform m_Transform` | `CommandGetEntityForwardVector` at `0x140A7DB04` reads matrix column 1 from the transform. |
| `+C0` | `CEntity` | `CEntityFlags m_nFlags` | Starts the data directly owned by V `CEntity`. |
| `+D0 / +DC / +F0` | `CDynamicEntity` | `m_networkObject / m_randomSeed / m_portalTracker` | The dynamic constructor at `0x1408F79B8` calls the `CEntity` constructor at `0x1408F79C5` and constructs `CPortalTracker` at `0x1408F79E6`. |
| `+280 / +2A0` | `CPhysical` | `m_fHealth / m_fMaxHealth` | The PDB distinguishes a 32-byte linked-data wrapper for current health from a four-byte maximum. |
| `+430 / +890` | `CVehicle` | `CVehicleDamage m_VehicleDamage / CTransmission m_Transmission` | Vehicle constructor `0x140ED062C` calls the `CPhysical` constructor, constructs damage at `0x140ED0699/0x140ED06BD` and transmission at `0x140ED06C2/0x140ED06C9`. |
| `+BE8 / +BF0 / +BF8` | `CVehicle` | `m_vehicleType / m_ppWheels / m_nNumWheels` | See exact widths and types in the member list. |
| `+C60 / +D70` | `CVehicle` | `m_SeatManager / m_ComponentReservationMgr` | The reservation manager begins within the first 0x1000 bytes and occupies bytes through +127F. |

## Scarlett cross-checks

These comparisons use Xbox GTA VI `game_scarlett_master.exe`, SHA-256 `e95020b2fa4a721db3df59fdecf75621730ac559d8835252f6c3b658d5a08993`. The observed V member names above apply only to the V build.

| VI field or access | Scarlett evidence |
| --- | --- |
| `fwEntity +34`, flags | `IS_ENTITY_VISIBLE` worker `0x143C2BE39` reads this byte, then masks bit 0 at `0x143C2BE3C`. |
| `fwEntity +38`, 8-byte physics-instance pointer | Constructor `0x144F152AE` clears all eight bytes. `IS_ENTITY_STATIC` worker `0x143C2C0C7` loads a pointer and dereferences it on the nonnull path. Null returns true. `0x143C2C0D0` returns false for pointee byte +156 equal to 1. Otherwise `0x143C2C0DC` tests bit 1 of pointee byte +1D and returns true when clear. These two pointee fields support an opaque pointer or partial prefix. The complete pointee type and size remain unverified. |
| `fwEntity +50`, forward basis row | Worker `0x145DAB245` copies all 16 bytes for `GET_ENTITY_FORWARD_VECTOR`. VI's basis begins at +40. |
| `fwEntity +88`, unsigned 16-bit LOD distance | `GET_ENTITY_LOD_DIST` zero-extends the word at `0x143C2FEA9` and returns -1 on a missing entity. `SET_ENTITY_LOD_DIST` writes the low word at `0x145DAA8F0`. |
| `fwEntity +90`, 8-bit base alpha | `GET_ENTITY_ALPHA` reads this byte at `0x1455AF9AB` as its fallback when none of the 96 override rows matches. A match uses the 32-bit value at override-row +8. |
| `CEntity +C0 / +C2`, 16-bit active/requested component profiles | The synchronous updater at `0x14014FB70` and the vehicle eligibility comparison at `0x144AAD603` establish these VI fields. V stores its flags word at +C0. See [vehicle search](VehicleSearch.md). |

## Complete V member record

Each section lists every directly declared PDB member, including bitfields and the members beyond the first 0x1000 bytes of `CVehicle`. Combine the section with its primary bases to reconstruct a complete object. Unlisted byte gaps are alignment or unreported storage. Sizes ending in `b` are in bits. The other sizes are hexadecimal bytes.

<details>
<summary>rage::fwRefAwareBase (0x10 bytes)</summary>

```text
offset    size    member and PDB type
+0000     0x10    [base]  rage::fwRefAwareBaseImpl<rage::datBase>
```

</details>

<details>
<summary>rage::fwExtensibleBase (0x20 bytes)</summary>

```text
offset    size    member and PDB type
+0000     0x10    [base]  rage::fwRefAwareBase
+0010     0x10    m_extensionList  rage::fwExtensionList
```

</details>

<details>
<summary>rage::fwEntity (0xC0 bytes)</summary>

```text
offset    size    member and PDB type
+0000     0x20    [base]  rage::fwExtensibleBase
+0020     0x8     m_pArchetype  rage::fwArchetype *
+0028     0x1     m_type  unsigned __int8
+0029     0x1     m_protectedFlags  unsigned __int8
+002A     0x2     m_RenderFlags  unsigned __int16
+002C     0x4     m_baseFlags  unsigned int
+0030     0x8     m_CurrentPhysicsInst  rage::phInst *
+0038     0x2     m_phaseVisibilityMask  rage::fwFlags<unsigned short>
+003A     0x2     m_visibilityType  unsigned __int16
+0040     0x8     m_container  rage::fwEntity::<unnamed_type_m_container>
+0048     0x8     m_pDrawHandler  rage::fwDrawData *
+0050     0x8     m_DynamicEntityComponent  rage::fwDynamicEntityComponent *
+0060     0x40    m_Transform  rage::fwMatrixScaledTransform
+00A0     0x18    m_lodData  rage::fwLodData
+00B8     0x1     m_viewportInstancedRenderBit  unsigned __int8
```

</details>

<details>
<summary>CEntity (0xD0 bytes)</summary>

```text
offset    size    member and PDB type
+0000     0xC0    [base]  rage::fwEntity
+00C0     0x4     m_nFlags  CEntityFlags
+00C4.0   8b      m_naturalAmbientScale  unsigned __int32 : 8
+00C5.0   8b      m_artificialAmbientScale  unsigned __int32 : 8
+00C6.0   1b      m_useAmbientScale  unsigned __int32 : 1
+00C6.1   1b      m_useDynamicAmbientScale  unsigned __int32 : 1
+00C6.2   1b      m_setupAmbientScaleFlags  unsigned __int32 : 1
+00C6.3   1b      m_bIsInteriorStaticCollider  unsigned __int32 : 1
+00C6.4   1b      m_calculateAmbientScales  unsigned __int32 : 1
+00C6.5   2b      m_debugPriority  unsigned __int32 : 2
+00C6.7   1b      m_debugIsFixed  unsigned __int32 : 1
+00C7.0   8b      m_childAlpha  unsigned __int32 : 8
+00C8.0   8b      m_audioBin  unsigned __int32 : 8
+00C9.0   16b     m_iplIndex  unsigned __int32 : 16
+00CB.0   5b      m_ownedBy  unsigned __int32 : 5
+00CB.5   3b      m__padb003  unsigned __int32 : 3
+00CC.0   1b      m_bRenderedInGBufThisFrame  unsigned __int32 : 1
+00CC.1   1b      m_useVehicleInteriorMaterial  unsigned __int32 : 1
+00CC.2   6b      m_tintIndex  unsigned __int32 : 6
+00CD.0   1b      m_noWeaponDecals  unsigned __int32 : 1
+00CD.1   8b      m_baseDeferredType  unsigned __int32 : 8
+00CE.1   15b     m__padb025  unsigned __int32 : 15
```

</details>

<details>
<summary>CDynamicEntity (0x180 bytes)</summary>

```text
offset    size    member and PDB type
+0000     0xD0    [base]  CEntity
+00D0     0x8     m_networkObject  rage::netObjectPtr
+00D8     0x4     m_nDEflags  CDynamicEntityFlags
+00DC     0x2     m_randomSeed  unsigned __int16
+00DE     0x1     m_FrameCountLastVisible  unsigned __int8
+00DF     0x1     m_portalStraddlingContainerIndex  unsigned __int8
+00E0     0xA     m_pad  unsigned __int8[10]
+00F0     0x90    m_portalTracker  CPortalTracker
```

</details>

<details>
<summary>CPhysical (0x310 bytes)</summary>

```text
offset    size    member and PDB type
+0000     0x180   [base]  CDynamicEntity
+0180     0x8     m_MatrixTransformPtr  const rage::Mat34V *
+0188     0x8     m_nPhysicalFlags  CPhysical::CPhysicalFlags
+0190.0   1b      m_bDontResetDamageFlagsOnCleanupMissionState  __int8 : 1
+0194     0x4     m_specificRelGroupHash  unsigned int
+01A0     0xE0    m_Buoyancy  CBuoyancy
+0280     0x20    m_fHealth  rage::sysLinkedData<float,&ReportHealthMismatch>
+02A0     0x4     m_fMaxHealth  float
+02A8     0x8     m_pWeaponDamageInfos  rage::atFixedArray<CPhysical::WeaponDamageInfo,3> *
+02B0     0x48    m_frameCollisionHistory  CCollisionHistory
+02F8     0x8     m_canOnlyBeDamagedByEntity  const CEntity *
+0300     0x8     m_cantBeDamagedByEntity  const CEntity *
+0308     0x4     m_replayID  CReplayID
```

</details>

<details>
<summary>CVehicle (0x1470 bytes)</summary>

```text
offset    size    member and PDB type
+0000     0x310   [base]  CPhysical
+0310     0x4     m_lightCoverState  CVehicle::eHeadlightCoverState
+0314     0x4     m_lightCoverOpenRatio  float
+0318     0x1     m_bIsRocketBoosting  bool
+0319     0x1     m_bRocketBoostedFromNetwork  bool
+031A     0x1     m_bRocketBoostedStoppedFromNetwork  bool
+031B     0x1     m_bCanRechargeRocketBoost  bool
+031C     0x1     m_bTriggerRefillBoostEffect  bool
+031D     0x1     m_bHasRocketBoostFXStarted  bool
+0320     0x4     m_fRocketBoostRemaining  float
+0324     0x4     m_fRocketBoostRechargeRate  float
+0328     0x4     m_boostToggledTime  unsigned int
+032C     0x1     m_nitrousActive  bool
+0330     0x14    m_scriptOverridesNitrous  ScriptOverridesNitrous
+0344     0x4     m_fOverridenPlaceOnRoadHeight  float
+0348     0x1     m_bHomingCanLockOnToObjects  bool
+034C     0x4     m_ParachuteModelHash  unsigned int
+0350     0x4     m_gliderState  CVehicle::EGliderState
+0354     0x4     m_wingDeployedRatio  float
+0358     0x4     m_specialFlightModeTargetRatio  float
+035C     0x4     m_targetGravityScale  float
+0360     0x4     m_previousNormalisedVelocity  float
+0364     0x4     m_previousThrottle  float
+0368     0x4     m_cachedStickYfromNetwork  float
+036C     0x4     m_currentWingRatio  float
+0370     0x4     m_scriptMaxSpeed  float
+0374     0x1     m_disableHoverModeFlight  bool
+0375     0x1     m_destroyWeaponMgr  bool
+0376     0x1     m_hoveringCloseToGround  bool
+0377     0x1     m_forceFixLinkMatrices  bool
+0378     0x4     m_sideShuntForce  float
+037C     0x4     m_nozzleAngle  float
+0380     0x4     m_specialFlightModeRatio  float
+0384     0x4     m_outriggerRatio  float
+0388     0x8     m_lastSideShuntVehicle  rage::fwRegdRef<CVehicle,rage::fwRefAwareBase>
+0390     0x1     m_deployOutriggers  bool
+0391     0x1     m_hitBySideShunt  bool
+0392     0x1     m_shuntModifierActive  bool
+0393     0x1     m_hitByWeaponBlade  bool
+0394     0x4     m_carJumpState  CVehicle::ECarJumpState
+0398     0x1     m_bDoingJump  bool
+039C     0x4     m_fCarJumpTimer  float
+03A0     0x10    m_vCarJumpGroundNormal  rage::Vector3
+03B0     0x4     m_fJumpRechargeTimer  float
+03B4     0x1     m_bDoHigherJump  bool
+03B8     0x4     m_pumpedUpJumpState  CVehicle::EPumpedUpJumpState
+03BC     0x4     m_fInitialSuspensionRaiseRate  float
+03C0     0x4     m_fPumpedUpJumpTimer  float
+03C4     0x4     m_fJumpHeightScale  float
+03D0     0x10    m_InterpolationTargetAndTime  rage::Vec4V
+03E0     0x10    m_InterpolationTargetOrientation  rage::QuatV
+03F0     0x10    m_InterpolationCurrentOrientation  rage::QuatV
+0400     0x10    m_vParentTrailerEntity1Offset  rage::Vector3
+0410     0x10    m_vParentTrailerEntity2Offset  rage::Vector3
+0420     0x10    m_qParentTrailerEntityRotation  rage::Quaternion
+0430     0x460   m_VehicleDamage  CVehicleDamage
+0890     0xA8    m_Transmission  CTransmission
+0938     0x8     pHandling  CHandlingData *
+0940     0x24    m_nVehicleFlags  CVehicleFlags
+0964     0x4     m_fTimeSinceLastAiUpdate  float
+0968     0x4     m_iNumTimeslicedUpdatesSkipped  unsigned int
+0970     0x8     m_VehicleAudioEntity  audVehicleAudioEntity *
+0978     0x20    m_PlaceableTracker  audPlaceableTracker
+0998     0x8     m_pVehicleFragInst  fragInstGta *
+09A0     0x8     m_pDummyInst  phInstGta *
+09A8     0x4     m_fParentTrailerAttachStrength  float
+09AC     0x4     m_fSteerInput  float
+09B0     0x4     m_fSteerInputBias  float
+09B4     0x14    m_vehControls  CVehControls
+09C8     0x4     m_uHandbrakeOnTime  unsigned int
+09CC     0x1     m_bInvertControls  bool
+09CE     0x2     m_CarGenThatCreatedUs  __int16
+09D0     0x2     m_ExtendedRemovalRange  __int16
+09D4     0x4     m_TimeOfCreation  unsigned int
+09D8     0x4     m_delayedRemovalResetTimeMs  unsigned int
+09DC     0x4     m_delayedRemovalAmountMs  unsigned int
+09E0     0x4     m_LastTimeWeHadADriver  unsigned int
+09E4     0x4     m_dummyConvertAttemptTimeMs  unsigned int
+09E8     0x4     m_realConvertAttemptTimeMs  unsigned int
+09EC     0x4     m_nRealVehicleIncludeFlags  unsigned int
+09F0     0x4     m_nCloneFlaggedForWreckedOrEmptyDeletionTime  unsigned int
+09F4     0x4     m_Swankness  int
+09F8     0x4     m_fBodyDirtLevel  float
+09FC     0x4     m_bodyDirtColor  rage::Color32
+0A00     0x8     m_VehicleLightSwitch  CVehicleLightSwitch
+0A08     0x4     m_FlashHeadLights  unsigned int
+0A0C     0x4     m_TimeFullBeamSwitchedOn  unsigned int
+0A10     0x4     m_KeepLightsOnForWeatherTime  unsigned int
+0A14     0x4     m_HeadlightMultiplier  float
+0A18.0   3b      m_OverrideLights  unsigned __int8 : 3
+0A18.3   2b      m_HeadlightShadows  unsigned __int8 : 2
+0A18.5   1b      m_AmbientScaleOverriden  unsigned __int8 : 1
+0A18.6   1b      m_bInteriorLightForceOn  unsigned __int8 : 1
+0A18.7   1b      m_padding  unsigned __int8 : 1
+0A19     0x1     m_usePlayerLightSettings  bool
+0A1A     0x1     m_prevNaturalAmbientScale  unsigned __int8
+0A1B     0x1     m_prevArtificialAmbientScale  unsigned __int8
+0A1C     0x4     m_nFixedWaitingForCollisionCheckTimer  unsigned int
+0A20     0x4     m_eHomingLockOnState  CEntity::eHomingLockOnState
+0A24     0x4     m_eHomingLockedOntoState  CEntity::eHomingLockOnState
+0A28     0x4     m_fTargetableDistance  float
+0A2C     0x4     m_fHomingProjectileDistance  float
+0A30     0x1     m_nHomingLockOnStateResetFrame  char
+0A31     0x1     m_nHomingLockedOntoStateResetFrame  char
+0A32     0x1     m_nHomingProjectileDistanceResetFrame  char
+0A33     0x1     m_AirResistanceState  unsigned __int8
+0A34     0x4     m_uLastTimeHomedAt  unsigned int
+0A38     0x8     m_pLockOnTarget  rage::fwRegdRef<CPhysical,rage::fwRefAwareBase>
+0A40     0x8     m_pGroundPhysical  rage::fwRegdRef<CPhysical,rage::fwRefAwareBase>
+0A48     0x4     m_uGroundPhysicalTime  unsigned int
+0A4C     0x4     m_iFullThrottleRecoveryTime  unsigned int
+0A50     0x1     m_bFullThrottleActive  bool
+0A58     0x10    m_pExclusiveDriverPeds  rage::fwRegdRef<CPed,rage::fwRefAwareBase>[2]
+0A68     0x4     m_wheelBrokenIndex  unsigned int
+0A6C     0x4     m_fFrictionOverride  float
+0A70     0x4     m_fDragCoeff  float
+0A74     0x4     m_EngineTemperature  float
+0A78     0x4     m_EngineSwitchedOnTime  unsigned int
+0A7C     0x4     m_nDisableExtras  unsigned int
+0A80     0x4     m_iLastActivationTime  unsigned int
+0A84     0x4     m_iNextValidHornTime  unsigned int
+0A88     0x1     m_bProducingSlipStreamForOther  bool
+0A8A     0x2     m_VehicleProducingSlipstream  unsigned __int16
+0A8C     0x4     m_fTimeInSlipStream  float
+0A90     0x4     m_fTimeProducingSlipStream  float
+0A94     0x4     m_fSlipStreamRechargeAndDechargeTimer  float
+0A98     0x4     m_fTimeInAir  float
+0A9C     0x4     m_fTimeInAirCrash  float
+0AA0     0x4     m_fTimeTouchingPavement  float
+0AA4     0x4     m_fSpeedToRestoreAfterFix  float
+0AA8     0x4     m_fPreviousSpeedForDash  float
+0AAC     0x4     m_dialsRequestFrame  unsigned int
+0AB0     0x2     CarAlarmState  unsigned __int16
+0AB2     0x1     m_failedEngineStartAttempts  unsigned __int8
+0AB3     0x1     m_failNextEngineStartAttempt  bool
+0AB4     0x1     m_bInAirCrash  bool
+0AB5     0x1     m_bAllowRemoteDamageOnCreation  bool
+0AB6     0x1     m_bNoDamageFromExplosionsOwnedByDriver  bool
+0AB7     0x1     m_pedRemoteUsingDoor  bool
+0AB8     0x1     m_remoteDriverDoorClosing  bool
+0AB9     0x1     m_forceLightsOnAtNightRandomisationTime  bool
+0ABA     0x1     m_forceLightsOffAtMorningRandomisationTime  bool
+0ABB     0x1     m_bSuppressNeons  bool
+0ABC     0x1     m_bVehicleOccupantsTakeExplosiveDamage  bool
+0ABD     0x1     m_bCanEjectPassengersIfLocked  bool
+0ABE     0x1     m_bAllowHomingMissleLockOnSynced  bool
+0ABF     0x1     m_bSpecialEnterExit  bool
+0AC0     0x1     m_bDontProcessVehicleGlass  bool
+0AC1     0x1     m_bTyresDontBurstToRim  bool
+0AC2     0x1     m_bDriftTyres  bool
+0AC3     0x1     m_bUseDesiredZCruiseSpeedForLanding  bool
+0AC4     0x1     m_bDontResetTurretHeadingInScriptedCamera  bool
+0AC5     0x1     m_bDontOpenRearDoorsOnExplosion  bool
+0AC6     0x1     m_bOnlyStartVehicleEngineOnThrottle  bool
+0AC7     0x1     m_bClearWaitingOnCollisionOnPlayerEnter  bool
+0AC8     0x1     m_bUseMPDamageMultiplierForPlayerVehicle  bool
+0AC9     0x1     m_bShouldVehicleExplodesOnExplosionDamageAtZeroBodyHealth  bool
+0ACA     0x1     m_bBlockDueToEnterExit  bool
+0ACB     0x1     m_bDisablePlayerCanStandOnTop  bool
+0ACC     0x1     m_bSubmarineCarTransformPrevented  bool
+0ACD     0x1     m_bDisableWantedConesResponse  bool
+0ACE     0x1     m_bHasDeformationBeenApplied  bool
+0AD0     0x8     m_iPrevSpeedBoostObjectID  unsigned __int64
+0AD8     0x8     m_iCurrentSpeedBoostObjectID  unsigned __int64
+0AE0     0x1     m_bAirDefenceExplosionTriggered  bool
+0AE4     0x4     m_uTimeAirDefenceExplosionTriggered  unsigned int
+0AE8     0x4     m_VehicleTopSpeedPercent  float
+0AEC     0x4     m_fOverrideArriveDistForVehPersuitAttack  float
+0AF0     0x4     m_LaunchedInAirTimer  int
+0AF4     0x4     m_ForcedMaximumUpdateRateTimer  int
+0AF8     0x4     m_kersToggledTime  unsigned int
+0B00     0x10    m_vecInitialSpawnPosition  rage::Vec3V
+0B10     0x4     m_fDownforceModifierFront  float
+0B14     0x4     m_fDownforceModifierRear  float
+0B20     0x10    m_CachedAiData  CVehicle::CachedAiData
+0B30     0x10    m_vecInternalForce  rage::Vector3
+0B40     0x10    m_vecInternalTorque  rage::Vector3
+0B50     0x10    m_vFoliageDragForce  rage::Vector3
+0B60     0x10    m_vFoliageDragTorque  rage::Vector3
+0B70     0x10    m_vSuperDummyVelocity  rage::Vector3
+0B80     0x10    m_vInactivePlaybackVelocity  rage::Vector3
+0B90     0x10    m_vInactivePlaybackAngVelocity  rage::Vector3
+0BA0     0x10    m_vLastCoverPosition  rage::Vector3
+0BB0     0x10    m_vLastCoverForwardDirection  rage::Vector3
+0BC0     0x10    m_parentCargenPos  rage::Vector3
+0BD0     0x8     m_pIntelligence  CVehicleIntelligence *
+0BD8     0x10    m_vehicleAiLod  CVehicleAILod
+0BE8     0x4     m_vehicleType  VehicleType
+0BF0     0x8     m_ppWheels  CWheel **
+0BF8     0x4     m_nNumWheels  int
+0BFC     0xA     m_WheelIndexById  unsigned __int8[10]
+0C06     0x1     m_WheelsAreJustProbes  bool
+0C08     0x8     m_pDoors  CCarDoor *
+0C10     0x4     m_nNumDoors  int
+0C14     0x6     m_bWindowsRolledDown  bool[6]
+0C1C     0x20    m_iWindowComponent  int[8]
+0C40     0x8     m_pVehicleWeaponMgr  CVehicleWeaponMgr *
+0C48     0x10    m_pVehicleGadgets  rage::atArray<CVehicleGadget *,0,unsigned short>
+0C58     0x4     m_fVerticalVelocityToKnockOffThisBike  float
+0C5C     0x4     m_fGravityForWheelIntegrator  float
+0C60     0x110   m_SeatManager  CSeatManager
+0D70     0x510   m_ComponentReservationMgr  CComponentReservationManager
+1280     0x4     m_eLastCoverOrientation  CoverOrientation
+1284     0x4     m_bLastCoverDoorIntactList  bool[4]
+1288     0x10    m_fLastCoverDoorRatioList  float[4]
+1298     0x2     m_iPathServerDynObjId  unsigned __int16
+129A     0x1     m_StartedAnimDirectorPreRenderUpdate  bool
+129B     0x1     m_bToggleTuckInWheelsFromNetwork  bool
+129C     0x18    m_iRestrictedAmmoCount  int[6]
+12B4     0x4     m_iBombAmmoCount  int
+12B8     0x4     m_iCountermeasureAmmoCount  int
+12C0     0x8     m_detachedTombstone  rage::fwRegdRef<CObject,rage::fwRefAwareBase>
+12C8     0x8     m_parentTrailer  CTrailer *
+12D0     0x2     m_spatialArrayNode  CSpatialArrayNode
+12E0     0x10    m_replayVelocity  rage::Vector3
+12F0     0x1     m_appliedVehicleDamage  unsigned __int8
+12F1     0x1     m_replayOverrideWheelsRot  bool
+12F2     0x1     m_bDamageWasUpdatedByGPU  bool
+12F3     0x1     m_bEnableDamage  bool
+12F8     0x8     m_DummyAttachmentParent  rage::fwRegdRef<CVehicle,rage::fwRefAwareBase>
+1300     0x30    m_DummyAttachmentChildren  rage::atRangeArray<rage::fwRegdRef<CVehicle,rage::fwRefAwareBase>,6>
+1330     0x4     m_nDummyAttachmentChildren  int
+1338     0x8     m_dummyMtlId  unsigned __int64
+1340     0x8     m_sirenData  sirenInstanceData *
+1348     0x4     m_iPrevCurrentMissile  int
+134C     0x4     m_iTimeLastVisible  unsigned int
+1350     0x4     m_nNumPixelsVisible  unsigned int
+1354     0x4     m_uRespottingCollisionCarPedFrameCount  unsigned int
+1358     0x4     m_uSecondaryRespotOverrideTimeout  unsigned int
+135C     0x4     m_nVehicleCheats  unsigned int
+1360     0x4     m_fCheatPowerIncrease  float
+1364     0x4     m_fDrivenDangerouslyTime  float
+1368     0x4     m_fLodMult  float
+136C     0x4     m_fDebugCheatPowerIncrease  float
+1370     0x4     m_timeLightsTurnOn  float
+1374     0x4     m_timeLightsTurnOff  float
+1378     0x4     m_vehicleLodState  eVehicleLodState
+1380     0x10    m_DestructionInfo  CVehicle::DestructionInfo
+1390     0x4     m_eDoorLockState  eCarLockState
+1394     0x8     m_StartNodes  rage::CNodeAddress[2]
+139C     0x2     m_StartLink  __int16
+139E     0x2     m_nNetworkRespotCounter  unsigned __int16
+13A0     0x1     m_StartLane  char
+13A1     0x1     m_nNumInternalWindshieldHits  unsigned __int8
+13A2     0x1     m_nNumInternalWindshieldRearHits  unsigned __int8
+13A3     0x1     m_lightingConfig  unsigned __int8
+13A4     0x1     m_sirenConfig  unsigned __int8
+13A5     0x1     m_clampedRenderLod  char
+13A6     0x1     m_bRespottingCollisionCarPed  bool
+13A7     0x1     m_bFlashRemotelyDuringRespotting  bool
+13A8     0x1     m_bFlashLocallyDuringRespotting  bool
+13AC     0x4     m_triggerRumbleTime  float
+13B0.0   1b      m_EmblemMaterialGroup  unsigned __int8 : 1
+13B0.1   1b      m_BeastVehicle  unsigned __int8 : 1
+13B0.2   1b      m_RampOrRammingAllowed  unsigned __int8 : 1
+13B0.3   5b      m_nUnused  unsigned __int8 : 5
+13B4     0x4     mf_BoostAppliedTimer  float
+13B8     0x4     mf_BoostAmount  float
+13BC     0x4     m_fSlowdownDuration  float
+13C0     0x4     m_ScriptRampImpulseScale  float
+13C4     0x1     m_allowSpecialFlightMode  bool
+13C5     0x1     m_easyToLand  bool
+13C6     0x1     m_forceUpdateBoundsAndBodyFromSkeleton  bool
+13C7     0x1     m_hasHitRampCar  bool
+13C8     0x1     m_disableRampCarImpactDamage  bool
+13C9     0x1     m_applyRampCarSideImpulse  bool
+13CA     0x1     m_normaliseRampHitVelocity  bool
+13CB     0x1     m_activateBoostEffect  bool
+13CC     0x1     m_resetBoostObjects  bool
+13D0     0x4     m_fCurrentWeaponGrillOffset  float
+13D4     0x4     m_fCurrentWeaponRackOffset  float
+13D8     0x1     m_bWheeliesEnabled  bool
+13DC     0x4     m_numWeaponBlades  int
+13E0     0x80    m_weaponBlades  CWeaponBlade[4]
+1460     0x1     m_bExplosionEffectEMP  bool
+1461     0x1     m_bExplosionEffectSlick  bool
+1462     0x1     m_bIncreaseWheelCrushDamage  bool
+1463     0x1     m_bWeaponModHasElectricEffect  bool
+1464     0x1     m_bSirenSwitchPending  bool
+1465     0x1     m_bUseIncreasedEMPDuration  bool
+1466     0x1     m_uNumSequentialSirenPresses  unsigned __int8
+1468     0x4     m_uLastHitByExplosionEffectEMP  unsigned int
+146C     0x4     m_uLastHitByExplosionEffectSlick  unsigned int
```

</details>
