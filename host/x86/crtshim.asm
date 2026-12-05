; The pieces of the VC7 runtime the current one does not have under these names.
.686
.model flat

PUBLIC ??_7type_info@@6B@
PUBLIC ?_CallMemberFunction0@@YGXPAX0@Z
PUBLIC ?_CallMemberFunction0@@YGXPAX00@Z
PUBLIC ?_CallMemberFunction0@@YGXPAX00H@Z

.data
??_7type_info@@6B@ dd 0

.code
; (object, member, ...): calls the member on the object, leaving it the other arguments
?_CallMemberFunction0@@YGXPAX0@Z:
?_CallMemberFunction0@@YGXPAX00@Z:
?_CallMemberFunction0@@YGXPAX00H@Z:
	pop eax
	pop ecx
	xchg eax, [esp]
	jmp eax

end
