// CompileFlags: /O1giy /Ob1 /Gz /Gy
/* xapilib typeinfo: what the XID class driver knows of each device type, its report sizes with their
   default values and its polling parameters. Data only; the section starts on the eight byte boundary
   the type table needs, right after the data of xid.cpp. */
#include "segments.h"
#include "xid.h"

void __fastcall XID_ProcessGamepadData(XID_OPEN_DEVICE *OpenDevice);
void __fastcall XID_ProcessNewKeyboardData(XID_OPEN_DEVICE *OpenDevice);
void __fastcall XID_ProcessIRRemoteData(XID_OPEN_DEVICE *OpenDevice);

#pragma data_seg(".XPP$Data")
// Address: 0x001BC8D0
XINPUT_GAMEPAD XID_DefaultGamepad = { 0 };

// Address: 0x001BC8E4
XID_REPORT_TYPE_INFO XID_GamepadInputReportInfo = { sizeof(XINPUT_GAMEPAD), &XID_DefaultGamepad };

// Address: 0x001BC8EC
XINPUT_RUMBLE XID_DefaultRumble = { 0, 0 };

// Address: 0x001BC8F0
XID_REPORT_TYPE_INFO XID_GamepadOutputReportInfo = { sizeof(XINPUT_RUMBLE), &XID_DefaultRumble };

// Address: 0x001BC8F8
XINPUT_POLLING_PARAMETERS XID_GamepadPolling = { 1, 0, 0, 8, 0, 0 };

// Address: 0x001BC8FC
UCHAR XID_DefaultKeyboard[8] = { 0 };

// Address: 0x001BC904
XID_REPORT_TYPE_INFO XID_KeyboardInputReportInfo = { 8, XID_DefaultKeyboard };

// Address: 0x001BC909
UCHAR XID_DefaultKeyboardLeds = 0;

// Address: 0x001BC90C
XID_REPORT_TYPE_INFO XID_KeyboardOutputReportInfo = { 1, &XID_DefaultKeyboardLeds };

// Address: 0x001BC914
XINPUT_POLLING_PARAMETERS XID_KeyboardPolling = { 1, 0, 0, 0x10, 0, 0 };

// Address: 0x001BC918
ULONG XID_DefaultRemote = 0;

// Address: 0x001BC91C
XID_REPORT_TYPE_INFO XID_RemoteInputReportInfo = { 4, &XID_DefaultRemote };

// Address: 0x001BC924
XINPUT_POLLING_PARAMETERS XID_RemotePolling = { 1, 0, 0, 0x10, 0, 0 };

// Address: 0x001BC928
XID_TYPE_INFORMATION XID_TypeTable[3] = {
    { 4, 1, 0, 0, &XID_GamepadInputReportInfo, &XID_GamepadOutputReportInfo, &XID_GamepadPolling, XID_ProcessGamepadData, 0 },
    { 1, 1, 0, 0, &XID_KeyboardInputReportInfo, &XID_KeyboardOutputReportInfo, &XID_KeyboardPolling, XID_ProcessNewKeyboardData, 3 },
    { 1, 1, 0, 0, &XID_RemoteInputReportInfo, NULL, &XID_RemotePolling, XID_ProcessIRRemoteData, 0 }
};
#pragma data_seg()
