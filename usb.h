#ifndef DIVA_USB
#define DIVA_USB
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <setupapi.h>
#include <hidsdi.h>
#include <stdint.h>
#include "gates.h"
#include <wchar.h>

// Mod loaders may change the working directory before or after PostInit.
// Read options beside the current binary, including non-ASCII paths.
extern IMAGE_DOS_HEADER __ImageBase;
static int settingsPath(WCHAR path[MAX_PATH]) {
    DWORD len=GetModuleFileNameW((HMODULE)&__ImageBase,path,MAX_PATH);
    if(!len || len>=MAX_PATH)return 0;
    WCHAR *leaf=wcsrchr(path,L'\\');
    static const WCHAR file[]=L"ShoulderGuard.ini";
    if(!leaf || (size_t)(leaf+1-path)+sizeof(file)/sizeof(*file)>MAX_PATH)return 0;
    memcpy(leaf+1,file,sizeof(file));
    return 1;
}
static unsigned opt(const WCHAR *key,unsigned def,unsigned min,unsigned max){
    WCHAR ini[MAX_PATH];
    if(!settingsPath(ini))return def;
    unsigned v=GetPrivateProfileIntW(L"ShoulderGuard",key,def,ini);
    return v<min||v>max?def:v;
}
typedef struct {
    HANDLE dev;
    OVERLAPPED io;
    int pending, ready;
    unsigned char raw[64];
    ULONGLONG last, pump;
    Trigger t[2];
    unsigned count, stale, faults;
} Usb;
// Open exactly one wired 054c:09cc gamepad in shared read-only mode.
static int connectPad(Usb *u) {
    GUID guid;
    HidD_GetHidGuid(&guid);
    HDEVINFO devs=SetupDiGetClassDevsW(&guid,NULL,NULL,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE);
    if(devs==INVALID_HANDLE_VALUE)return 0;
    HANDLE selected=NULL;
    for(DWORD i=0;i<512;i++){
        SP_DEVICE_INTERFACE_DATA di={.cbSize=sizeof(di)};
        if(!SetupDiEnumDeviceInterfaces(devs,NULL,&guid,i,&di))break;
        union { SP_DEVICE_INTERFACE_DETAIL_DATA_W info; WCHAR storage[1024]; } detail;
        detail.info.cbSize=sizeof(detail.info);
        if(!SetupDiGetDeviceInterfaceDetailW(devs,&di,&detail.info,sizeof(detail),NULL,NULL)) continue;
        WCHAR *name=detail.info.DevicePath;
        if(!wcsstr(name,L"vid_054c&pid_09cc&mi_03") && !wcsstr(name,L"VID_054C&PID_09CC&MI_03"))continue;
        HANDLE h=CreateFileW(name,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,NULL);
        if(h==INVALID_HANDLE_VALUE)continue;
        HIDD_ATTRIBUTES a={.Size=sizeof(a)};
        PHIDP_PREPARSED_DATA pd=NULL; HIDP_CAPS caps={0};
        if(!HidD_GetAttributes(h,&a) || a.VendorID!=0x054c || a.ProductID!=0x09cc || !HidD_GetPreparsedData(h,&pd)){CloseHandle(h);continue;}
        NTSTATUS status=HidP_GetCaps(pd,&caps);HidD_FreePreparsedData(pd);
        if(status!=HIDP_STATUS_SUCCESS || caps.UsagePage!=1 || caps.Usage!=5 || caps.InputReportByteLength!=64){CloseHandle(h);continue;}
        if(selected){CloseHandle(h);CloseHandle(selected);selected=NULL;break;}
        selected=h;
    }
    SetupDiDestroyDeviceInfoList(devs);
    if(!selected)return 0;
    u->io.hEvent=CreateEventW(NULL,TRUE,FALSE,NULL);
    if(!u->io.hEvent){CloseHandle(selected);return 0;}
    u->dev=selected; return 1;
}
static void stopPad(Usb *u) {
    if(u->dev)CloseHandle(u->dev);
    if(u->io.hEvent)CloseHandle(u->io.hEvent);
    u->dev=NULL; u->io.hEvent=NULL;u->pending=u->ready=0;
}
static void resetPad(Usb *u) {
    u->ready=0; u->t[0]=(Trigger){0};u->t[1]=(Trigger){0};
}
static int pollPad(Usb *u,Curve c,unsigned hold,int focused) {
    if(!u->dev)return 0;
    ULONGLONG now=GetTickCount64();
    int flush=!focused || now-u->pump>80;
    u->pump=now;
    if(flush)resetPad(u);
    unsigned n=0;
    while(n<64){
        DWORD size=0;
        if(!u->pending){
            if(!ReadFile(u->dev,u->raw,64,&size,&u->io)){
                if(GetLastError()==ERROR_IO_PENDING){u->pending=1;break;}
                ++u->faults; stopPad(u);return 0;
            }
        }else{
            if(!GetOverlappedResult(u->dev,&u->io,&size,FALSE)){
                if(GetLastError()==ERROR_IO_INCOMPLETE)break;
                ++u->faults;stopPad(u);return 0;
            }
            u->pending=0;
        }
        if(size!=64 || u->raw[0]!=1){++u->faults;stopPad(u);return 0;}
        n++;u->count++;u->last=now;
        if(flush)continue;
        if(!u->ready) {
            if(u->raw[8]>c.reset || u->raw[9]>c.reset)continue;
            u->ready=1;
        }
        for(unsigned j=0;j<2;j++)sample(&u->t[j],u->raw[8+j],c,(hold>>j)&1);
    }
    if(n==64 || now-u->last>50){if(u->ready)u->stale++;resetPad(u);}
    return u->ready;
}
#endif
