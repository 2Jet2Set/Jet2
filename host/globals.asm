; The data the XDK's inline functions and the game write directly (x64, ml64).

EXTERN HostEnterCriticalSection:PROC
EXTERN HostInitializeCriticalSection:PROC
EXTERN HostLeaveCriticalSection:PROC

PUBLIC D3D__RenderState
PUBLIC ?D3D_g_DeferredRenderState@D3D8@@3PAKA
PUBLIC D3D__TextureState
PUBLIC D3D__DirtyFlags
PUBLIC D3D__IndexData
PUBLIC __imp_RtlEnterCriticalSection
PUBLIC __imp_RtlInitializeCriticalSection
PUBLIC __imp_RtlLeaveCriticalSection
PUBLIC RtlEnterCriticalSection
PUBLIC RtlInitializeCriticalSection
PUBLIC RtlLeaveCriticalSection

.data
ALIGN 16
D3D__RenderState LABEL DWORD
	dd 82 dup(0)
; the deferred states are the render states from D3DRS_FOGENABLE on
?D3D_g_DeferredRenderState@D3D8@@3PAKA LABEL DWORD
	dd 64 dup(0)
D3D__TextureState	dd 128 dup(0)
D3D__DirtyFlags	dd 0
ALIGN 8
D3D__IndexData		dq 0
__imp_RtlEnterCriticalSection	dq HostEnterCriticalSection
__imp_RtlInitializeCriticalSection	dq HostInitializeCriticalSection
__imp_RtlLeaveCriticalSection	dq HostLeaveCriticalSection

.code
RtlEnterCriticalSection PROC
	jmp HostEnterCriticalSection
RtlEnterCriticalSection ENDP
RtlInitializeCriticalSection PROC
	jmp HostInitializeCriticalSection
RtlInitializeCriticalSection ENDP
RtlLeaveCriticalSection PROC
	jmp HostLeaveCriticalSection
RtlLeaveCriticalSection ENDP

END
