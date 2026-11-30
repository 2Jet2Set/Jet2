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
EXTERNDEF ?setColour@CLightingAction@@QAEXK@Z:NEAR
EXTERNDEF ?DeleteCarGroupCars@@YGXW4eACTID@@@Z:NEAR
EXTERNDEF ?AddCarToGroup@@YGHW4eACTID@@IIMM@Z:NEAR
EXTERNDEF ?SetWindowEffectState@@YAXIIHH@Z:NEAR
EXTERNDEF ?GetFirstDWORDMember@CCarriedBall@@QAEKXZ:NEAR
EXTERNDEF ?GetSecondDWORDMember@CCarriedBall@@QAEKXZ:NEAR
EXTERNDEF ?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z:NEAR
EXTERNDEF ?_CallMemberFunction0@@YGXPAX0@Z:NEAR
EXTERNDEF ?methodReturn0@CPlayer@@QAEHXZ:NEAR
EXTERNDEF ?methodReturnTrue@FileManager@@QAEHI@Z:NEAR
EXTERNDEF ?resetDiffuseVertexData@CMGameGL@@QAGJXZ:NEAR
EXTERNDEF ?MakeEntry@CMeshList@@UAGPAUMeshEntry@@PBUMeshDescription@@@Z:NEAR
EXTERNDEF ?DrawShadowVolume@CMeshList@@UAGXPAUMeshEntry@@M@Z:NEAR
EXTERNDEF __imp__RtlEnterCriticalSection@4:NEAR
EXTERNDEF __imp__RtlInitializeCriticalSection@4:NEAR
EXTERNDEF __imp__RtlLeaveCriticalSection@4:NEAR

ALIAS <??0logic_error@std@@QAE@ABUstring@1@@Z> = <??0logic_error@std@@QAE@ABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@1@@Z>
ALIAS <??1string@std@@QAE@XZ> = <??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ>
ALIAS <??1BatchDrawRecord@@QAE@XZ> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?Clear@@YAXII@Z> = <?Clear@@YAXIW4eCLEARTYPE@@@Z>
ALIAS <?Nop0Arg@CGraffitiMenu@@QAEXXZ> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?SetState@CGridCursor@@QAEXI@Z> = <?setColour@CLightingAction@@QAEXK@Z>
ALIAS <?DeleteCarGroupCars@MissionManagerChildEB@@QAEXW4eACTID@@@Z> = <?DeleteCarGroupCars@@YGXW4eACTID@@@Z>
ALIAS <?AddCarToGroup@MissionManagerChildEB@@QAEXW4eACTID@@KKKK@Z> = <?AddCarToGroup@@YGHW4eACTID@@IIMM@Z>
ALIAS <?SetWindowEffectState@@YAXW4eACTID@@HPAXH@Z> = <?SetWindowEffectState@@YAXIIHH@Z>
ALIAS <?assign@string@std@@QAEPAU12@PBD@Z> = <??0?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@PBD@Z>
ALIAS <?GetFirstDWORDMember@CarriedBallView@@QAEKXZ> = <?GetFirstDWORDMember@CCarriedBall@@QAEKXZ>
ALIAS <?GetFirstDWORDMember@DWORDGetters@@QAEKXZ> = <?GetFirstDWORDMember@CCarriedBall@@QAEKXZ>
ALIAS <?GetFirstDWORDMember@LanguageGetter@@QAEKXZ> = <?GetFirstDWORDMember@CCarriedBall@@QAEKXZ>
ALIAS <?GetFirstDWORDMember@SaveDataFoldedGetter@@QAEKXZ> = <?GetFirstDWORDMember@CCarriedBall@@QAEKXZ>
ALIAS <?GetSecondDWORDMember@CarriedBallView@@QAEKXZ> = <?GetSecondDWORDMember@CCarriedBall@@QAEKXZ>
ALIAS <?GetSecondDWORDMember@DWORDGetters@@QAEKXZ> = <?GetSecondDWORDMember@CCarriedBall@@QAEKXZ>
ALIAS <?GetSecondDWORDMember@CarriedBallFolded@@QAEKXZ> = <?GetSecondDWORDMember@CCarriedBall@@QAEKXZ>
ALIAS <?LTCG_Nop0Arg@@YAXXZ> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?Nop0Arg@LTCG@@QAEXXZ> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?Nop0Arg@LTCG@@YAXPAX0@Z> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?Nop0Arg@LTCG@@YAXPAX@Z> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?Nop0Arg@LTCG@@YIXPAX@Z> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <?Nop1Arg@LTCG@@SGXPAX@Z> = <?DrawListDefault@CActBase@@UAEXI@Z>
ALIAS <?Nop3Arg@CXboxSaveManager@@QAEXHHPAD@Z> = <?DrawShadowVolume@CMeshList@@UAGXPAUMeshEntry@@M@Z>
ALIAS <?QueryInterface@CInputClassFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CSoundFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CStreamSoundFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CMemoryStreamFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CStreamFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CThreadFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?QueryInterface@CManagerFactory@@UAGJPBU_GUID@@PAPAX@Z> = <?QueryInterface@CEventFactory@@UAGJPBU_GUID@@PAPAX@Z>
ALIAS <?RetNull2Arg@ReturnsNull_MAYBE@@QAEIPAXI@Z> = <?MakeEntry@CMeshList@@UAGPAUMeshEntry@@PBUMeshDescription@@@Z>
ALIAS <?_CallMemberFunction0@@YGXPAX00@Z> = <?_CallMemberFunction0@@YGXPAX0@Z>
ALIAS <?_CallMemberFunction0@@YGXPAX00H@Z> = <?_CallMemberFunction0@@YGXPAX0@Z>
ALIAS <?methodReturn0@@YIHPAX@Z> = <?methodReturn0@CPlayer@@QAEHXZ>
ALIAS <?methodReturnTrue@ReturnsTrue_MAYBE@@QAEHI@Z> = <?methodReturnTrue@FileManager@@QAEHI@Z>
ALIAS <?resetDiffuseVertexData@CMGameGL@@QAEJPAUMGLCLASS@@@Z> = <?resetDiffuseVertexData@CMGameGL@@QAGJXZ>
ALIAS <_NoOp> = <?Exec0Default@CActBase@@UAEXXZ>
ALIAS <_RtlEnterCriticalSection> = <__imp__RtlEnterCriticalSection@4>
ALIAS <_RtlInitializeCriticalSection> = <__imp__RtlInitializeCriticalSection@4>
ALIAS <_RtlLeaveCriticalSection> = <__imp__RtlLeaveCriticalSection@4>

end
