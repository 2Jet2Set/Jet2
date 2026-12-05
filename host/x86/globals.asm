; The data the XDK's inline functions and the game write directly.
.686
.model flat

EXTERN _HostEnterCriticalSection@4:near
EXTERN _HostInitializeCriticalSection@4:near
EXTERN _HostLeaveCriticalSection@4:near

PUBLIC _D3D__RenderState
PUBLIC ?D3D_g_DeferredRenderState@D3D8@@3PAKA
PUBLIC _D3D__TextureState
PUBLIC _D3D__DirtyFlags
PUBLIC _D3D__IndexData
PUBLIC __imp__RtlEnterCriticalSection@4
PUBLIC __imp__RtlInitializeCriticalSection@4
PUBLIC __imp__RtlLeaveCriticalSection@4

.data
ALIGN 16
_D3D__RenderState LABEL DWORD
	dd 82 dup(0)
; the deferred states are the render states from D3DRS_FOGENABLE on
?D3D_g_DeferredRenderState@D3D8@@3PAKA LABEL DWORD
	dd 64 dup(0)
_D3D__TextureState	dd 128 dup(0)
_D3D__DirtyFlags	dd 0
_D3D__IndexData		dd 0
__imp__RtlEnterCriticalSection@4	dd _HostEnterCriticalSection@4
__imp__RtlInitializeCriticalSection@4	dd _HostInitializeCriticalSection@4
__imp__RtlLeaveCriticalSection@4	dd _HostLeaveCriticalSection@4

.code
PUBLIC _RtlEnterCriticalSection
PUBLIC _RtlInitializeCriticalSection
PUBLIC _RtlLeaveCriticalSection
_RtlEnterCriticalSection:
	jmp _HostEnterCriticalSection@4
_RtlInitializeCriticalSection:
	jmp _HostInitializeCriticalSection@4
_RtlLeaveCriticalSection:
	jmp _HostLeaveCriticalSection@4

end
