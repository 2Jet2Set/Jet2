; JSRF Decompilation: JSRF/aliases.asm
; The compiled code calls the same body by several names: the linker folded identical functions, so the
; original had one address for all of them. Our units declare some of them separately, and these weak
; aliases name the one that is defined. No code or data here.

.386
.model flat

EXTERNDEF ??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBD@Z:NEAR
EXTERNDEF ??0logic_error@std@@QAE@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@1@@Z:NEAR
EXTERNDEF ??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ:NEAR
EXTERNDEF ?Clear@@YAXIW4eCLEARTYPE@@@Z:NEAR
EXTERNDEF ?DrawListDefault@CActBase@@UAEXI@Z:NEAR
EXTERNDEF ?Exec0Default@CActBase@@UAEXXZ:NEAR
EXTERNDEF ?PlayMenuSound@CCharacterGrid@@QAEXI@Z:NEAR
EXTERNDEF ?SetState@CRoboyMenuFull@@QAEXK@Z:NEAR
EXTERNDEF ?Get@Language@@QAE?AW4eLANGUAGE@@XZ:NEAR
EXTERNDEF ?setColour@CLightingAction@@QAEXK@Z:NEAR
EXTERNDEF ?DeleteCarGroupCars@CStageObjectManager@@QAEXW4eACTID@@@Z:NEAR
EXTERNDEF ?AddCarToGroup@CStageObjectManager@@QAEHW4eACTID@@IIMM@Z:NEAR
EXTERNDEF ?GetFirstDWORDMember@CCarriedBall@@QAEKXZ:NEAR
EXTERNDEF ?GetSecondDWORDMember@CCarriedBall@@QAEKXZ:NEAR
EXTERNDEF ?GetSpawnPosIndex@CSaveData@@QAEKXZ:NEAR
EXTERNDEF ?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z:NEAR
EXTERNDEF ?_CallMemberFunction0@@YGXPAX0@Z:NEAR
EXTERNDEF ?methodReturn0@CPlayer@@QAEHXZ:NEAR
EXTERNDEF ?methodReturnTrue@FileManager@@QAEHI@Z:NEAR
EXTERNDEF ?resetDiffuseVertexData@CMGameGL@@QAGJXZ:NEAR
EXTERNDEF ?return0@CMGameGL@@UAGJXZ:NEAR
EXTERNDEF ?MakeEntry@CMeshList@@UAGPAUMeshEntry@@PBUMeshDescription@@@Z:NEAR
EXTERNDEF ?DrawShadowVolume@CMeshList@@UAGXPAUMeshEntry@@M@Z:NEAR
EXTERNDEF ?SetMemberLine@CSysPortalManager@@QAEXPAUPortalMember@@PAU_D3DVECTOR@@1@Z:NEAR
EXTERNDEF ?SetMemberPosition@CSysBoxRegionManager@@QAEXPAXPAU_D3DVECTOR@@@Z:NEAR
EXTERNDEF ?SetMemberSegment@CSysPlaneRegionManager@@QAEXPAXPAU_D3DVECTOR@@1@Z:NEAR
EXTERNDEF __imp__RtlEnterCriticalSection@4:NEAR
EXTERNDEF __imp__RtlInitializeCriticalSection@4:NEAR
EXTERNDEF __imp__RtlLeaveCriticalSection@4:NEAR

; Layout: stand-in (std::string declared as a struct of our own beside the library template)
ALIAS <??0logic_error@std@@QAE@ABUstring@1@@Z> = <??0logic_error@std@@QAE@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@1@@Z>
ALIAS <??1string@std@@QAE@XZ> = <??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ>
ALIAS <??1BatchDrawRecord@@QAE@XZ> = <?Exec0Default@CActBase@@UAEXXZ>
; Layout: stand-in (one function declared with two signatures)
ALIAS <?Clear@@YAXII@Z> = <?Clear@@YAXIW4eCLEARTYPE@@@Z>
ALIAS <?Nop0Arg@CGraffitiMenu@@QAEXXZ> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?PlayMenuSound@CGraffitiMenu@@QAEXI@Z> = <?PlayMenuSound@CCharacterGrid@@QAEXI@Z>
ALIAS <?PlayMenuSound@CVersusModeSelect@@QAEXI@Z> = <?PlayMenuSound@CCharacterGrid@@QAEXI@Z>
ALIAS <?PlayMenuSound@CVersusTagSelect@@QAEXI@Z> = <?PlayMenuSound@CCharacterGrid@@QAEXI@Z>
ALIAS <?SetState@CCharacterGrid@@QAEXK@Z> = <?SetState@CRoboyMenuFull@@QAEXK@Z>
ALIAS <?SetMemberLine@CSysTeleporterManager@@QAEXPAUTeleporterMember@@PAU_D3DVECTOR@@1@Z> = <?SetMemberLine@CSysPortalManager@@QAEXPAUPortalMember@@PAU_D3DVECTOR@@1@Z>
ALIAS <?SetMemberLine@CSysDeathWarpManager@@QAEXPAUDeathWarpMember@@PAU_D3DVECTOR@@1@Z> = <?SetMemberLine@CSysPortalManager@@QAEXPAUPortalMember@@PAU_D3DVECTOR@@1@Z>
ALIAS <?SetMemberPosition@CSysExitNameRegionManager@@QAEXPAUExitNameMember@@PAU_D3DVECTOR@@@Z> = <?SetMemberPosition@CSysBoxRegionManager@@QAEXPAXPAU_D3DVECTOR@@@Z>
ALIAS <?SetMemberSegment@CSysRacePathManager@@QAEXPAUCSysRacePathManagerMember@@PAU_D3DVECTOR@@1@Z> = <?SetMemberSegment@CSysPlaneRegionManager@@QAEXPAXPAU_D3DVECTOR@@1@Z>
ALIAS <?GetHead@GraffitiSoulList@@QAEPAUGraffitiSoulNode@@XZ> = <?Get@Language@@QAE?AW4eLANGUAGE@@XZ>
ALIAS <?SetState@CGridCursor@@QAEXI@Z> = <?setColour@CLightingAction@@QAEXK@Z>
; Layout: stand-in (two members of the stage object manager named a second time as members of the class CMission casts the manager to)
ALIAS <?DeleteCarGroupCars@MissionManagerChildEB@@QAEXW4eACTID@@@Z> = <?DeleteCarGroupCars@CStageObjectManager@@QAEXW4eACTID@@@Z>
ALIAS <?AddCarToGroup@MissionManagerChildEB@@QAEXW4eACTID@@KKKK@Z> = <?AddCarToGroup@CStageObjectManager@@QAEHW4eACTID@@IIMM@Z>
; Layout: stand-in (assign named on the constructor from a C string, for a string type of our own)
ALIAS <?assign@string@std@@QAEPAU12@PBD@Z> = <??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBD@Z>
ALIAS <?GetCharacters@CTalkRegistry@@QAEPAUTalkCharacterNode@@XZ> = <?GetFirstDWORDMember@CCarriedBall@@QAEKXZ>
ALIAS <?GetId_MAYBE@Language@@QAEIXZ> = <?GetFirstDWORDMember@CCarriedBall@@QAEKXZ>
ALIAS <?GetCollisions@StageBin@@QAEPAUStageCollisions@@XZ> = <?GetSecondDWORDMember@CCarriedBall@@QAEKXZ>
ALIAS <?GetRails@StageBin@@QAEPAUStageRails@@XZ> = <?GetSpawnPosIndex@CSaveData@@QAEKXZ>
ALIAS <?Exec1_MAYBE@MissionPlayerState@@QAEXXZ> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?LTCG_Nop0Arg@@YAXXZ> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?ReleaseStateBlocks_MAYBE@CMGameGL@@QAEXXZ> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?StageObjectManagerCreated_MAYBE@@YAXPAUCStageObjectManager@@@Z> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?MakeStageLight_MAYBE@@YAXIPAU_D3DVECTOR@@@Z> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?Nop0Arg@LTCG@@YIXPAX@Z> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?InitDrawPart2_MAYBE@@YGJPAUCDrawFactory@@@Z> = <?return0@CMGameGL@@UAGJXZ>
ALIAS <?InitDrawPart4_MAYBE@@YGJPAUCDrawFactory@@@Z> = <?return0@CMGameGL@@UAGJXZ>
ALIAS <?InitDrawPart5_MAYBE@@YGJPAUCDrawFactory@@@Z> = <?return0@CMGameGL@@UAGJXZ>
ALIAS <?InitDrawPart6_MAYBE@@YGJPAUCDrawFactory@@@Z> = <?return0@CMGameGL@@UAGJXZ>
ALIAS <?InitDrawPart7_MAYBE@@YGJPAUCDrawFactory@@@Z> = <?return0@CMGameGL@@UAGJXZ>
ALIAS <?InitDrawPart8_MAYBE@@YGJPAUCDrawFactory@@@Z> = <?return0@CMGameGL@@UAGJXZ>
ALIAS <?ReleaseDrawPart2_MAYBE@@YGXPAUCDrawFactory@@@Z> = <?DrawListDefault@CActBase@@UAEXI@Z>
ALIAS <?ReleaseDrawPart4_MAYBE@@YGXPAUCDrawFactory@@@Z> = <?DrawListDefault@CActBase@@UAEXI@Z>
ALIAS <?ReleaseDrawPart5_MAYBE@@YGXPAUCDrawFactory@@@Z> = <?DrawListDefault@CActBase@@UAEXI@Z>
ALIAS <?ReleaseDrawPart6_MAYBE@@YGXPAUCDrawFactory@@@Z> = <?DrawListDefault@CActBase@@UAEXI@Z>
ALIAS <?ReleaseDrawPart7_MAYBE@@YGXPAUCDrawFactory@@@Z> = <?DrawListDefault@CActBase@@UAEXI@Z>
ALIAS <?ReleaseDrawPart8_MAYBE@@YGXPAUCDrawFactory@@@Z> = <?DrawListDefault@CActBase@@UAEXI@Z>
ALIAS <?Nop3Arg@CXboxSaveManager@@QAEXHHPAD@Z> = <?DrawShadowVolume@CMeshList@@UAGXPAUMeshEntry@@M@Z>
ALIAS <?QueryInterface@CInputClassFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CSoundFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CStreamSoundFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CMemoryStreamFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CStreamFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CThreadFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CManagerFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?IsSphereInView_MAYBE@CMissionGeometry@@QAEHPAUD3DVECTOR4@@M@Z> = <?MakeEntry@CMeshList@@UAGPAUMeshEntry@@PBUMeshDescription@@@Z>
; Layout: stand-in (stdcall names of three and four arguments on the body of two; one body cannot return for all three)
ALIAS <?_CallMemberFunction0@@YGXPAX00@Z> = <?_CallMemberFunction0@@YGXPAX0@Z>
ALIAS <?_CallMemberFunction0@@YGXPAX00H@Z> = <?_CallMemberFunction0@@YGXPAX0@Z>
; Layout: stand-in (a member function also declared as a __fastcall free function)
ALIAS <?methodReturn0@@YIHPAX@Z> = <?methodReturn0@CPlayer@@QAEHXZ>
ALIAS <?IsInRange_MAYBE@CFlock@@QAEHM@Z> = <?methodReturnTrue@FileManager@@QAEHI@Z>
; Layout: stand-in (one function declared with two signatures)
ALIAS <?resetDiffuseVertexData@CMGameGL@@QAEJPAUMGLCLASS@@@Z> = <?resetDiffuseVertexData@CMGameGL@@QAGJXZ>
ALIAS <_NoOp> = <?Exec0Default@CActBase@@UAEXXZ>
; Layout: stand-in (three function names made aliases of import slots, which hold an address and no code)
ALIAS <_RtlEnterCriticalSection> = <__imp__RtlEnterCriticalSection@4>
ALIAS <_RtlInitializeCriticalSection> = <__imp__RtlInitializeCriticalSection@4>
ALIAS <_RtlLeaveCriticalSection> = <__imp__RtlLeaveCriticalSection@4>

end
