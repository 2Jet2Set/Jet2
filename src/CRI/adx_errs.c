// CompileFlags: /O2 /Gy
/* CRI ADX error message hub (ADXERR): adx_errs.obj of the CRI ADX library.
   Messages are collected in a 256 byte buffer and handed to the registered
   error callback and the platform error output. Written from the
   disassembly. */
#include "fold_adx_errs.h"
#include "cri_ext.h"

extern char *strncpy(char *, const char *, unsigned int);
extern char *strncat(char *, const char *, unsigned int);
extern void SVM_CallErr(const char *msg);

extern char adxerr_msg[256];
extern void (*adxerr_func)(void *obj, const char *msg);
extern void *adxerr_obj;

// Address: 0x0013C870
// Status: matching
void ADXERR_Init(void)
{
	memset(adxerr_msg, 0, sizeof(adxerr_msg));
	adxerr_func = 0;
	adxerr_obj = 0;
}

// Not in the image: unused, dropped by /OPT:REF (in CRI's adx_errs.obj). The body of the function above
// again; the linker keeps one copy of the two.
void ADXERR_Finish(void)
{
	memset(adxerr_msg, 0, sizeof(adxerr_msg));
	adxerr_func = 0;
	adxerr_obj = 0;
}

// Address: 0x0013C890
// Status: matching
void ADXERR_CallErrFunc1(const char *msg)
{
	strncpy(adxerr_msg, msg, 0xff);
	if (adxerr_func != 0)
		adxerr_func(adxerr_obj, adxerr_msg);
	SVM_CallErr(adxerr_msg);
}

// Address: 0x0013C8D0
// Status: matching
void ADXERR_CallErrFunc2(const char *msg, const char *path)
{
	strncpy(adxerr_msg, msg, 0xff);
	strncat(adxerr_msg, path, 0xff);
	if (adxerr_func != 0)
		adxerr_func(adxerr_obj, adxerr_msg);
	SVM_CallErr(adxerr_msg);
}

extern unsigned int strlen(const char *);
#pragma intrinsic(strlen)
extern char adxerr_itoa_buf[];

// Address: 0x0013C930
// Status: matching
// Symbol: _ADXERR_ItoA
// Digit string of value (least significant first, raw digit values, 32 at most), followed
// by a copy of the text at adxerr_itoa_buf written reversed over the start of buf, clipped to
// size - 1. As the original has it, the digit that ends the number is zeroed as it is
// stored and the reversed copy replaces the digits; with an empty adxerr_itoa_buf buf is "".
void ADXERR_ItoA(Sint32 value, char *buf, Sint32 size)
{
	Sint32 i;
	Sint32 len;
	for (i = 0; i < 32; i++) {
		buf[i] = (char)(value % 10);
		value /= 10;
		if (value == 0) {
			buf[i] = 0;
			break;
		}
	}
	len = strlen(adxerr_itoa_buf);
	if (len >= size - 1)
		len = size - 1;
	for (i = 0; i < len; i++)
		buf[i] = adxerr_itoa_buf[len - 1 - i];
	buf[i] = 0;
}

// Address: 0x0013C9A0
// Status: matching
// Writes a number and the text at adxerr_itoa_buf into buf (size bytes), appends a space and
// writes a second number after it into what is left of a 4 byte field.
void ADXERR_ItoA2(Sint32 a, Sint32 b, char *buf, Sint32 size)
{
	ADXERR_ItoA(a, buf, size);
	strncat(buf, " ", size - strlen(buf) - 1);
	ADXERR_ItoA(b, buf + strlen(buf), 4 - strlen(buf));
}

// Address: 0x0025F000
char adxerr_itoa_buf[32] = {0};

// Address: 0x0025F020
void (*adxerr_func)(void *obj, const char *msg) = 0;


// Address: 0x0025F024
void * adxerr_obj = {0};

// Layout: stand-in (one array for the .bss up to cvfs_defdev that no code in the image reads; the variables it covers and their owners are not known)
// Address: 0x0025F028
unsigned char adxerr_work_MAYBE[0x20e0] = {0};


