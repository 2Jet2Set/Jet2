/* Xbox input device (XID) class driver of the xapilib USB stack (xid, xidinp).
   Layouts from the XDK 4361 debug library CodeView types, adjusted to the 4134 XBE:
   the open device carries the type as a byte index at +0xA3 into the 24-byte
   XID_TYPE_INFORMATION table (0 gamepad, 1 keyboard, 2 IR dongle) instead of a
   pointer. */
#ifndef JSRF_XID_H
#define JSRF_XID_H
#include "usb.h"

typedef struct _XINPUT_POLLING_PARAMETERS {
    UCHAR fAutoPoll : 1; UCHAR fInterruptOut : 1; UCHAR ReservedMBZ1 : 6; UCHAR bInputInterval; UCHAR bOutputInterval; UCHAR ReservedMBZ2;
} XINPUT_POLLING_PARAMETERS, *PXINPUT_POLLING_PARAMETERS;
typedef struct _XINPUT_GAMEPAD {
    USHORT wButtons; UCHAR bAnalogButtons[8]; short sThumbLX; short sThumbLY; short sThumbRX; short sThumbRY;
} XINPUT_GAMEPAD;
typedef struct _XINPUT_RUMBLE { USHORT wLeftMotorSpeed; USHORT wRightMotorSpeed; } XINPUT_RUMBLE;
#pragma pack(push, 1)
typedef struct _XINPUT_CAPABILITIES {
    UCHAR SubType; USHORT Reserved; XINPUT_GAMEPAD In; XINPUT_RUMBLE Out;
} XINPUT_CAPABILITIES;
#pragma pack(pop)
typedef struct _XINPUT_STATE { ULONG dwPacketNumber; XINPUT_GAMEPAD Gamepad; } XINPUT_STATE;

#pragma pack(push, 1)
typedef struct _XID_REPORT_TYPE_INFO { UCHAR bCurrentSize; PVOID pDefaultValues; } XID_REPORT_TYPE_INFO;
#pragma pack(pop)
typedef struct _XID_OPEN_DEVICE XID_OPEN_DEVICE, *PXID_OPEN_DEVICE;
typedef struct _XID_TYPE_INFORMATION {
    UCHAR bRemainingHandles; UCHAR pad_0x01; UCHAR pad_0x02; UCHAR pad_0x03;
    XID_REPORT_TYPE_INFO *pInputReportInfoList;
    XID_REPORT_TYPE_INFO *pOutputReportInfoList;
    XINPUT_POLLING_PARAMETERS *DefaultPollingParameters;
    void (__fastcall *pfnProcessNewData)(XID_OPEN_DEVICE *);
    ULONG ulFlags;
} XID_TYPE_INFORMATION;
extern XID_TYPE_INFORMATION XID_TypeTable[3];

#pragma pack(push, 1)
typedef struct _XID_DEVICE_NODE {
    IUsbDevice *Device;
    UCHAR InUse : 1; UCHAR PendingRemove : 1; UCHAR Opened : 1; UCHAR Ready : 1; UCHAR Padding : 4;
    UCHAR InterfaceNumber; UCHAR MaxPacketIn; UCHAR MaxPacketOut; UCHAR EndpointAddressIn; UCHAR EndpointAddressOut;
    UCHAR TypeIndex; UCHAR SubType; UCHAR bMaxInputReportSize; UCHAR bMaxOutputReportSize;
    XID_OPEN_DEVICE *OpenDevice;
} XID_DEVICE_NODE, *PXID_DEVICE_NODE;
#pragma pack(pop)
#pragma pack(push, 1)
struct _XID_OPEN_DEVICE {
    XID_DEVICE_NODE *XidNode;
    LONG OutstandingPoll;
    ULONG PacketNumber;
    PVOID InterruptInEndpointHandle;
    PVOID InterruptOutEndpointHandle;
    UCHAR Report[30];
    UCHAR ReportForUrb[32];
    URB Urb;
    URB_CLOSE_ENDPOINT CloseUrb;
    KEVENT *CloseEvent;
    UCHAR ClosePending : 1; UCHAR ControlEndpointOpen : 1; UCHAR EndpointsPendingClose : 1; UCHAR AutoPoll : 1; UCHAR Pad : 4;
    UCHAR TypeIndex;
    XID_OPEN_DEVICE *NextOpenDevice;
};
#pragma pack(pop)

typedef struct _XID_KEYBOARD_SERVICES {
    void (__stdcall *pfnOpen)(PVOID); void (__stdcall *pfnClose)(PVOID); void (__stdcall *pfnRemove)(PVOID);
    void (__stdcall *pfnNewData)(PVOID, PVOID);
} XID_KEYBOARD_SERVICES;
extern XID_KEYBOARD_SERVICES *XID_pKeyboardServices;
typedef struct _XID_GLOBALS {
    USHORT DeviceNodeCount; USHORT DeviceNodeInUseCount; XID_DEVICE_NODE *DeviceNodes; XID_OPEN_DEVICE *DeviceHandles;
    union { UCHAR EnumXidDescriptor[16]; UCHAR EnumDeviceDescriptor[18]; };
    URB EnumUrb; UCHAR EnumNode; KTIMER EnumWatchdogTimer; KDPC EnumWatchdogTimerDpc;
} XID_GLOBALS;
extern XID_GLOBALS XID_Globals;

#define XID_DEVTYPE_GAMEPAD 0
#define XID_DEVTYPE_KEYBOARD 1
#define XID_DEVTYPE_IRREMOTE 2

#define XID_REPORT_HEADER 2
#define XID_COMMAND_GET_REPORT 1

__inline
PXID_OPEN_DEVICE
XID_AllocateHandle()
{
    PXID_OPEN_DEVICE retVal = XID_Globals.DeviceHandles;
    XID_Globals.DeviceHandles = retVal->NextOpenDevice;
    return retVal;
}

__inline
VOID
XID_FreeHandle(PXID_OPEN_DEVICE DeviceHandle)
{
    DeviceHandle->NextOpenDevice = XID_Globals.DeviceHandles;
    XID_Globals.DeviceHandles = DeviceHandle;
}

typedef struct _XINPUT_FEEDBACK_HEADER_INTERNAL {
    XID_OPEN_DEVICE *OpenDevice; KEVENT *CompletionEvent; URB Urb; UCHAR bReportId; UCHAR bSize;
} XINPUT_FEEDBACK_HEADER_INTERNAL;
typedef struct _XINPUT_FEEDBACK_INTERNAL {
    ULONG dwStatus; PVOID hEvent; XINPUT_FEEDBACK_HEADER_INTERNAL Internal;
} XINPUT_FEEDBACK_INTERNAL;
typedef struct _XINPUT_FEEDBACK_HEADER { ULONG dwStatus; PVOID hEvent; UCHAR Reserved[58]; } XINPUT_FEEDBACK_HEADER;
typedef struct _XINPUT_FEEDBACK { XINPUT_FEEDBACK_HEADER Header; XINPUT_RUMBLE Rumble; } XINPUT_FEEDBACK;

#endif
