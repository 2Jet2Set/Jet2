// CompileFlags: /O1giy /Ob1 /GF /GX /Gy
/* type_info. eh/typinfo.cpp. Only the
   destructor (and so the vftable and scalar deleting destructor) is linked in
   this XBE; the comparisons, raw_name and the private copy members are the
   rest of libcmt's typinfo.obj, dropped by /OPT:REF. */
#include "fold_typinfo.h"
#define NULL 0
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
#define _TYPEINFO_LOCK 14
extern "C" void __cdecl _lock(int);
extern "C" void __cdecl _unlock(int);
extern "C" void __cdecl free(void *);
#define _mlock _lock
#define _munlock _unlock
extern "C" int __cdecl strcmp(const char *, const char *);

class type_info {
public:
    virtual ~type_info();
    int operator==(const type_info &rhs) const;
    int operator!=(const type_info &rhs) const;
    int before(const type_info &rhs) const;
    const char *name() const;
    const char *raw_name() const;

private:
    void *_m_data;
    char _m_d_name[1];
    type_info(const type_info &rhs);
    type_info &operator=(const type_info &rhs);
};

// Address: 0x0017d6d1
// Status: matching
type_info::~type_info() {
    _mlock(_TYPEINFO_LOCK);
    if (_m_data != NULL) {
        free(_m_data);
    }
    _munlock(_TYPEINFO_LOCK);
}

// Address: 0x0017d6fa
// Status: matching
// type_info::`scalar_deleting_destructor', generated with the vtable.

// Not in the image: unused, dropped by /OPT:REF (in libcmt's typinfo.obj).
int type_info::operator==(const type_info &rhs) const {
    return (strcmp((rhs._m_d_name) + 1, (_m_d_name) + 1) ? 0 : 1);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's typinfo.obj).
int type_info::operator!=(const type_info &rhs) const {
    return (strcmp((rhs._m_d_name) + 1, (_m_d_name) + 1) ? 1 : 0);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's typinfo.obj).
int type_info::before(const type_info &rhs) const {
    return (strcmp((rhs._m_d_name) + 1, (_m_d_name) + 1) > 0);
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's typinfo.obj).
const char *type_info::raw_name() const {
    return _m_d_name;
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's typinfo.obj).
type_info::type_info(const type_info &rhs) {
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's typinfo.obj).
type_info &type_info::operator=(const type_info &rhs) {
    return *this;
}
