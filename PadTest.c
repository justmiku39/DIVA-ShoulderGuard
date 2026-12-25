#define UNICODE
#include "usb.h"
#include <stdio.h>
#include <wchar.h>
static Usb pad;
static unsigned n[2],orig[2],origprev[2],on[2],hi[2],lo[2],level[2],tri;
static Curve cfg;
static int rapid;
static LARGE_INTEGER freq,base;
static HFONT f1,f2;
static void reset(void){
    resetPad(&pad);cfg=standardCurve;
    cfg.press=opt(L"Press",32,16,96);cfg.rise=opt(L"Rise",36,20,70);cfg.travel=opt(L"Travel",72,48,115);
    rapid=opt(L"Rapid",1,0,1);
    for(int i=0;i<2;i++)n[i]=orig[i]=origprev[i]=on[i]=hi[i]=lo[i]=level[i]=0;
    QueryPerformanceCounter(&base);
}
static int tick(void){
    int ready=pollPad(&pad,cfg,0,1);
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    if((now.QuadPart-base.QuadPart)*60<freq.QuadPart)return 0;
    base=now;
    tri=ready && (pad.raw[5]&128);
    for(int i=0;i<2;i++){
        unsigned v=ready?pad.t[i].last:0;
        unsigned raw=ready?((pad.raw[6]>>(2+i))&1):0;
        unsigned out=ready?frame(&pad.t[i]):0;
        if(!rapid)out=raw;
        if(raw&&!origprev[i])orig[i]++;
        if(out&&!on[i])n[i]++;
        if(v>hi[i])hi[i]=v;
        if(!out&&on[i])lo[i]=v;
        origprev[i]=raw;on[i]=out;level[i]=v;
    }
    return 1;
}
static HFONT font(int size,int weight){
    return CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
}
static void text(HDC dc,int x,int y,int strong,const WCHAR *s){
    SelectObject(dc,strong?f2:f1);
    SetTextColor(dc,strong==2?RGB(0,110,100):RGB(25,51,73));
    TextOutW(dc,x,y,s,(int)wcslen(s));
}
static void rect(HDC dc,int x,int y,int w,int h,COLORREF color){
    RECT r={x,y,x+w,y+h};SetDCBrushColor(dc,color);FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
}
static void draw(HDC win){
    HDC dc=CreateCompatibleDC(win);
    HBITMAP bmp=CreateCompatibleBitmap(win,610,480);HGDIOBJ old=SelectObject(dc,bmp);
    rect(dc,0,0,610,480,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);
    text(dc,24,20,1,L"DS4 扳机测试");
    text(dc,24,56,0,!pad.dev? L"未发现唯一的 USB 手柄。插好 DS4（054C:09CC）后重开工具。":
        !pad.ready? L"请完全放松两侧扳机，等待就绪。":L"USB 已就绪。可单侧连打 10 下，看看两列次数有何差异。");
    WCHAR buf[150];
    for(int i=0;i<2;i++){
        int y=101+i*104;
        text(dc,24,y,2,i?L"R2":L"L2");
        swprintf(buf,150,L"原始采样  %u 次        调整后  %u 次",orig[i],n[i]);text(dc,105,y,1,buf);
        rect(dc,105,y+34,470,13,RGB(225,233,239));rect(dc,105,y+34,470*level[i]/255,13,on[i]?RGB(0,140,122):RGB(82,121,166));
        rect(dc,105+470*cfg.press/255,y+32,2,17,RGB(197,96,19));
        swprintf(buf,150,L"行程 %3u / 255      峰值 %3u      %ls",level[i],hi[i],on[i]?L"按下":L"松开");text(dc,105,y+57,0,buf);
    }
    swprintf(buf,150,L"△  %ls       L2  %ls       %ls",tri?L"按下":L"松开",on[0]?L"按下":L"松开",tri&&on[0]?L"两键已重叠":L"");
    text(dc,24,307,2,buf);
    swprintf(buf,150,L"快速复位 %ls     初次触发 %u      再下压 %u      回弹 %u",rapid?L"开":L"关",cfg.press,cfg.rise,cfg.travel);
    text(dc,24,352,0,buf);text(dc,24,382,0,L"按约 60 Hz 模拟普通连打，次数不代表实际谱面判定。");
    text(dc,24,430,1,L"空格键清零并重读设置");
    BitBlt(win,0,0,610,480,dc,0,0,SRCCOPY);
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);
}
static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
    if(m==WM_CREATE){
        f1=font(16,FW_NORMAL);f2=font(21,FW_BOLD);connectPad(&pad);reset();SetTimer(w,1,5,NULL);return 0;
    }
    if(m==WM_KEYDOWN&&a==VK_SPACE){reset();return 0;}
    if(m==WM_TIMER){if(tick())InvalidateRect(w,NULL,FALSE);return 0;}
    if(m==WM_PAINT){PAINTSTRUCT ps;HDC win=BeginPaint(w,&ps);draw(win);EndPaint(w,&ps);return 0;}
    if(m==WM_DESTROY){KillTimer(w,1);stopPad(&pad);DeleteObject(f1);DeleteObject(f2);PostQuitMessage(0);return 0;}
    return DefWindowProcW(w,m,a,b);
}
int WINAPI WinMain(HINSTANCE h,HINSTANCE old,LPSTR cmd,int show){
    (void)old;
    QueryPerformanceFrequency(&freq);
    WNDCLASSW cls={.lpfnWndProc=proc,.hInstance=h,.lpszClassName=L"DivaDS4Tester",.hCursor=LoadCursorW(NULL,IDC_ARROW)};
    if(!RegisterClassW(&cls))return 4;
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    RECT r={0,0,610,480};AdjustWindowRect(&r,style,FALSE);
    HWND w=CreateWindowExW(0,cls.lpszClassName,L"DIVA  ·  USB 手柄测试",style,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,NULL,NULL,h,NULL);
    if(!w)return 5;
    if(!strcmp(cmd,"--test")){
        ULONGLONG start=GetTickCount64();
        HDC dc=GetDC(w);
        while(GetTickCount64()-start<1300){if(tick())draw(dc);Sleep(5);}
        ReleaseDC(w,dc);
        int pass=pad.count>=230 && !pad.faults;
        DestroyWindow(w);return pass?0:3;
    }
    ShowWindow(w,show);MSG msg;
    while(GetMessageW(&msg,NULL,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    return 0;
}
