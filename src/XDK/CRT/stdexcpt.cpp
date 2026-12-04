// CompileFlags: /O1giy /Ob1 /GF /GX /Gy
/* Implementation of class "exception". eh/stdexcpt.cpp. Only the default constructor, copy constructor, destructor
   and what() are linked in this XBE; the message constructor, operator= and
   the bad_cast / bad_typeid / __non_rtti_object classes are unused and
   dropped by /OPT:REF. */
// Layout: stand-in (the types, macros and prototypes of the library's own headers, written out in the file)
typedef unsigned int size_t;
#define NULL 0
extern "C" void *__cdecl malloc(size_t);
extern "C" void __cdecl free(void *);
extern "C" size_t __cdecl strlen(const char *);
extern "C" char *__cdecl strcpy(char *, const char *);

#include "stdexcpt.h"

// The classes of typeinfo.h that stdexcpt.cpp implements.
class bad_cast : public exception {
public:
    bad_cast(const char *_Message = "bad cast");
    bad_cast(const bad_cast &);
    virtual ~bad_cast();
};

class bad_typeid : public exception {
public:
    bad_typeid(const char *_Message = "bad typeid");
    bad_typeid(const bad_typeid &);
    virtual ~bad_typeid();
};

class __non_rtti_object : public bad_typeid {
public:
    __non_rtti_object(const char *_Message);
    __non_rtti_object(const __non_rtti_object &);
    virtual ~__non_rtti_object();
};

// Default constructor - initialize to blank.
// Address: 0x0017d632
// Status: matching
exception::exception() {
    _m_what = NULL;
    _m_doFree = 0;
}

// Standard constructor: initialize with copy of string.
// Not in the image: unused, dropped by /OPT:REF (in libcmt's stdexcpt.obj).
exception::exception(const char *const &what) {
    _m_what = static_cast<char *>(malloc(strlen(what) + 1));
    if (_m_what != NULL)
        strcpy((char *)_m_what, what);
    _m_doFree = 1;
}

// Copy constructor.
// Address: 0x0017d643
// Symbol: ??0exception@@QAE@ABV0@@Z
// Status: matching
exception::exception(const exception &that) {
    _m_doFree = that._m_doFree;
    if (_m_doFree) {
        _m_what = static_cast<char *>(malloc(strlen(that._m_what) + 1));
        if (_m_what != NULL)
            strcpy((char *)_m_what, that._m_what);
    } else
        _m_what = that._m_what;
}

// Assignment operator: destruct, then copy-construct.
// Not in the image: unused, dropped by /OPT:REF (in libcmt's stdexcpt.obj).
exception &exception::operator=(const exception &that) {
    if (this != &that) {
        this->exception::~exception();
        this->exception::exception(that);
    }
    return *this;
}

// Destructor: free the message string if it was dynamically allocated.
// Address: 0x0017d692
// Status: matching
exception::~exception() {
    if (_m_doFree)
        free(const_cast<char *>(_m_what));
}

// Address: 0x0017d6a8
// Status: matching
const char *exception::what() const {
    if (_m_what != NULL)
        return _m_what;
    else
        return "Unknown exception";
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's stdexcpt.obj).
bad_cast::bad_cast(const char *_Message) : exception(_Message) {
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's stdexcpt.obj).
bad_cast::bad_cast(const bad_cast &that) : exception(that) {
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's stdexcpt.obj).
bad_cast::~bad_cast() {
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's stdexcpt.obj).
bad_typeid::bad_typeid(const char *_Message) : exception(_Message) {
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's stdexcpt.obj).
bad_typeid::bad_typeid(const bad_typeid &that) : exception(that) {
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's stdexcpt.obj).
bad_typeid::~bad_typeid() {
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's stdexcpt.obj).
__non_rtti_object::__non_rtti_object(const char *_Message) : bad_typeid(_Message) {
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's stdexcpt.obj).
__non_rtti_object::__non_rtti_object(const __non_rtti_object &that) : bad_typeid(that) {
}

// Not in the image: unused, dropped by /OPT:REF (in libcmt's stdexcpt.obj).
__non_rtti_object::~__non_rtti_object() {
}

// Address: 0x0017d6b5
// Status: matching
// exception::`scalar_deleting_destructor', generated with the vtable.
