/* JSRF Decompilation: XDK/CRT/ehdata.h
The data of C++ exception handling: the x86 part of ehdata.h. The compiler emits FuncInfo and its maps for every function with unwind state, ThrowInfo and the
catchable types at every throw; the CRT reads them through these types.
*/

#ifndef _INC_EHDATA
#define _INC_EHDATA

#ifndef NULL
#define NULL 0
#endif

#ifndef _PTRDIFF_T_DEFINED
typedef int ptrdiff_t;
#define _PTRDIFF_T_DEFINED
#endif

#pragma pack(push, ehdata, 4)

#define EH_EXCEPTION_NUMBER     ('msc' | 0xE0000000) // The NT exception number that we use
#define EH_MAGIC_NUMBER1        0x19930520           // The magic number identifying this version
#define EH_EXCEPTION_PARAMETERS 3                    // Number of parameters in the exception record

#define EH_EMPTY_STATE -1

// Pointer to member data: a generalized pointer-to-member descriptor
typedef struct PMD {
	ptrdiff_t mdisp; // Offset of intended data within base
	ptrdiff_t pdisp; // Displacement to virtual base pointer
	ptrdiff_t vdisp; // Index within vbTable to offset of base
} PMD;

// Pointer to member function
typedef void (*PMFN)(void);

#pragma warning(disable:4200) // zero-sized array in struct
typedef struct TypeDescriptor {
	const void * pVFTable; // Field overloaded by RTTI
	void       * spare;    // Reserved, possible for RTTI
	char         name[];   // The decorated name of the type; 0 terminated
} TypeDescriptor;
#pragma warning(default:4200)

#define TD_NAME(td)             ((td).name)
#define TD_IS_TYPE_ELLIPSIS(td) ((td == NULL) || (TD_NAME(*td)[0] == '\0'))

// A type that can be caught
typedef const struct _s_CatchableType {
	unsigned int     properties;       // Catchable type properties (bit field)
	TypeDescriptor * pType;            // Pointer to the type descriptor for this type
	PMD              thisDisplacement; // Pointer to instance of catch type within thrown object
	int              sizeOrOffset;     // Size of simple-type object or offset into buffer of 'this' pointer for catch object
	PMFN             copyFunction;     // Copy constructor or CC-closure
} CatchableType;

#define CT_IsSimpleType    0x00000001 // type is a simple type
#define CT_ByReferenceOnly 0x00000002 // type must be caught by reference
#define CT_HasVirtualBase  0x00000004 // type is a class with virtual bases

// The catchable types of a thrown object, with their count
#pragma warning(disable:4200)
typedef const struct _s_CatchableTypeArray {
	int             nCatchableTypes;
	CatchableType * arrayOfCatchableTypes[];
} CatchableTypeArray;
#pragma warning(default:4200)

// The description of the thrown object, built statically at the throw site
typedef const struct _s_ThrowInfo {
	unsigned int         attributes;                // Throw info attributes (bit field)
	PMFN                 pmfnUnwind;                // Destructor to call when the exception has been handled or aborted
	int (__cdecl *       pForwardCompat)(...);      // Forward compatibility frame handler
	CatchableTypeArray * pCatchableTypeArray;       // Pointer to list of pointers to types
} ThrowInfo;

#define TI_IsConst     0x00000001 // thrown object has const qualifier
#define TI_IsVolatile  0x00000002 // thrown object has volatile qualifier
#define TI_IsUnaligned 0x00000004 // thrown object has unaligned qualifier

// The state index of a function: -1 is the blank state, nothing to unwind and no try block active
typedef int __ehstate_t;

// One catch clause of a try block
typedef const struct _s_HandlerType {
	unsigned int     adjectives;       // Handler type adjectives (bit field)
	TypeDescriptor * pType;            // Pointer to the corresponding type descriptor
	ptrdiff_t        dispCatchObj;     // Displacement of catch object from base
	void           * addressOfHandler; // Address of 'catch' code
} HandlerType;

#define HT_IsConst      0x00000001 // type referenced is 'const' qualified
#define HT_IsVolatile   0x00000002 // type referenced is 'volatile' qualified
#define HT_IsUnaligned  0x00000004 // type referenced is 'unaligned' qualified
#define HT_IsReference  0x00000008 // catch type is by reference
#define HT_IsResumable  0x00000010 // the catch may choose to resume (reserved)
#define HT_IsComplusEh  0x80000000 // is handling within complus eh

#define HT_PTD(ht)              ((ht).pType)
#define HT_IS_TYPE_ELLIPSIS(ht) TD_IS_TYPE_ELLIPSIS(HT_PTD(ht))

// A try block and its catch clauses
typedef const struct _s_TryBlockMapEntry {
	__ehstate_t   tryLow;        // Lowest state index of try
	__ehstate_t   tryHigh;       // Highest state index of try
	__ehstate_t   catchHigh;     // Highest state index of any associated catch
	int           nCatches;      // Number of entries in array
	HandlerType * pHandlerArray; // List of handlers for this try
} TryBlockMapEntry;

// One step of unwinding: the action that takes the function to toState
typedef const struct _s_UnwindMapEntry {
	__ehstate_t toState;       // State this action takes us to
	void (*     action)(void); // Funclet to call to effect state change
} UnwindMapEntry;

// The unwind and catch description of one function, passed to __CxxFrameHandler in eax
typedef const struct _s_FuncInfo {
	unsigned int       magicNumber:29; // Identifies version of compiler
	unsigned int       bbtFlags:3;     // Flags that may be set by BBT processing
	__ehstate_t        maxState;       // Highest state number plus one (thus number of entries in unwind map)
	UnwindMapEntry   * pUnwindMap;     // Where the unwind map is
	unsigned int       nTryBlocks;     // Number of 'try' blocks in this function
	TryBlockMapEntry * pTryBlockMap;   // Where the handler map is
	unsigned int       nIPMapEntries;  // Number of entries in the IP-to-state map (reserved)
	void             * pIPtoStateMap;  // An IP to state map (reserved)
} FuncInfo;

// The registration node a function with unwind state links into fs:[0]
struct EHRegistrationNode {
	EHRegistrationNode * pNext;        // Next node in the chain
	void               * frameHandler; // The handler function for this frame
	__ehstate_t          state;        // The current state of this function
};

typedef void DispatcherContext; // Meaningless on Intel

// The NT exception record that carries a throw to the possible catches
typedef struct EHExceptionRecord {
	unsigned long              ExceptionCode;    // The code of this exception (EH_EXCEPTION_NUMBER)
	unsigned long              ExceptionFlags;   // Flags determined by NT
	struct _EXCEPTION_RECORD * ExceptionRecord;  // An extra exception record (not used)
	void                     * ExceptionAddress; // Address at which the exception occurred
	unsigned long              NumberParameters; // Number of extended parameters (EH_EXCEPTION_PARAMETERS)
	struct EHParameters {
		unsigned long magicNumber;      // EH_MAGIC_NUMBER1
		void        * pExceptionObject; // Pointer to the actual object thrown
		ThrowInfo   * pThrowInfo;       // Description of thrown object
	} params;
} EHExceptionRecord;

#define PER_CODE(per)       ((per)->ExceptionCode)
#define PER_FLAGS(per)      ((per)->ExceptionFlags)
#define PER_NPARAMS(per)    ((per)->NumberParameters)
#define PER_MAGICNUM(per)   ((per)->params.magicNumber)
#define PER_PEXCEPTOBJ(per) ((per)->params.pExceptionObject)
#define PER_PTHROW(per)     ((per)->params.pThrowInfo)

#define PER_IS_MSVC_EH(per) ((PER_CODE(per) == EH_EXCEPTION_NUMBER) &&      \
                             (PER_NPARAMS(per) == EH_EXCEPTION_PARAMETERS) && \
                             (PER_MAGICNUM(per) == EH_MAGIC_NUMBER1))

#define EXCEPTION_NONCONTINUABLE 0x1 // Noncontinuable exception
#define EXCEPTION_UNWINDING      0x2 // Unwind is in progress
#define EXCEPTION_EXIT_UNWIND    0x4 // Exit unwind is in progress
#define EXCEPTION_TARGET_UNWIND  0x20 // Target unwind in progress
#define EXCEPTION_COLLIDED_UNWIND 0x40 // Collided exception handler call

#define EXCEPTION_UNWIND (EXCEPTION_UNWINDING | EXCEPTION_EXIT_UNWIND | \
                          EXCEPTION_TARGET_UNWIND | EXCEPTION_COLLIDED_UNWIND)

#define IS_UNWINDING(Flag) ((Flag & EXCEPTION_UNWIND) != 0)

#pragma pack(pop, ehdata)

#endif
