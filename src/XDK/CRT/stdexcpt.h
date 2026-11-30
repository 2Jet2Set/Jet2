/* JSRF Decompilation: XDK/CRT/stdexcpt.h
The standard exception class as the CRT builds it (stdexcpt.h wraps
the class of <exception>): the message and whether the class owns its copy. */

#ifndef _INC_STDEXCPT
#define _INC_STDEXCPT

class exception {
public:
    exception();
    exception(const char *const &what);
    exception(const exception &that);
    exception &operator=(const exception &that);
    virtual ~exception();
    virtual const char *what() const;

private:
    const char *_m_what;
    int _m_doFree;
};

#endif
