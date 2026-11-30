// CompileFlags: /O1giy /Ob2 /GF /GX /Gy
/* operator new[] and operator delete[]. stdcpp/newaop.cpp and delop2.cpp style
   forwarders: the array forms call the scalar operators, which in this XBE are
   jump thunks at 0x4a8f0 (to malloc) and 0x4a900 (to free). */
typedef unsigned int size_t;
void *__cdecl operator new(size_t);
void __cdecl operator delete(void *);

// Address: 0x0017d716
// Symbol: ??_V@YAXPAX@Z
// Status: matching
void __cdecl operator delete[](void *ptr) {
    operator delete(ptr);
}

// Address: 0x0017d71b
// Symbol: ??_U@YAPAXI@Z
// Status: matching
void *__cdecl operator new[](size_t count) {
    return operator new(count);
}
