#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cmath>
#include <algorithm>
#include <cwchar>
#include <string>
#include <filesystem>
#include "EventManager.h"
#include "EventHubUI.h"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "msimg32.lib")

// UI-ի կառավարիչը. OOP տրամաբանությունը EventManager.h ֆայլում է:
EventManager manager;
HWND titleInput, dateInput, eventList, historyList, calendar;
HWND searchInput=nullptr, reminderInput=nullptr;
// ListBox-ի տողերը կապում ենք իրական իրադարձությունների ինդեքսներին։
std::vector<std::size_t> visibleEventIndexes;
std::vector<std::size_t> visibleHistoryIndexes;
int historyFilter=-1;  // -1 նշանակում է All։
int priorityChoice = 1;
int channelChoice = 2;
int editingIndex = -1;
bool persistenceEnabled = true;
bool lastSaveFailed = false;
std::filesystem::path storagePath;
const UINT_PTR UI_TIMER=0xA552;
const UINT_PTR TOAST_TIMER=0xA553;
const UINT_PTR REMINDER_TIMER=0xA554;
const UINT EDIT_SET_CUE_BANNER=0x1501;
ULONGLONG toastStart=0, counterStart=0;
std::wstring toastTitle, toastDetail;
size_t shownEvents=0, shownNotifications=0;
size_t fromEvents=0, fromNotifications=0;
void redrawChoices(HWND window, int firstId, int lastId);
// Օրացույցի տեսանելի ամիսը և ընտրված օրը:
HWND calendarOwner = nullptr;
int calYear = 2026, calMonth = 12, calDay = 17;
int chosenYear = 2026, chosenMonth = 12, chosenDay = 17;
int calendarHover = -1;
const int CAL_WIDTH = 318, CAL_HEIGHT = 350;
const wchar_t* MONTHS[] = {L"January",L"February",L"March",L"April",
    L"May",L"June",L"July",L"August",L"September",L"October",L"November",L"December"};
const wchar_t* WEEKDAYS[] = {L"Sunday",L"Monday",L"Tuesday",L"Wednesday",
    L"Thursday",L"Friday",L"Saturday"};
LRESULT CALLBACK calendarProc(HWND window, UINT message, WPARAM wp, LPARAM lp);
HFONT font, smallFont, headingFont, titleFont, numberFont;
HBRUSH inputBrush;
HBITMAP glassBackground = nullptr;
int bgWidth = 0, bgHeight = 0;
HINSTANCE appInstance;
int uiDpi = 96;

// Windows-ի DPI-ն հաշվի ենք առնում, որպեսզի պատկերը չձգվի և չլղոզվի։
int px(int logicalSize) { return MulDiv(logicalSize,uiDpi,96); }
int dip(int physicalSize) { return MulDiv(physicalSize,96,uiDpi); }
RECT pixels(RECT r) {
    return RECT{px(r.left),px(r.top),px(r.right),px(r.bottom)};
}
RECT logicalRect(RECT r) {
    return RECT{dip(r.left),dip(r.top),dip(r.right),dip(r.bottom)};
}
// Պատկերակները նկարվում են անմիջապես էկրանի լուծաչափով։
int beginIconDrawing(HDC dc) {
    int saved=SaveDC(dc);
    SetMapMode(dc,MM_ANISOTROPIC);
    SetWindowExtEx(dc,96,96,nullptr);
    SetViewportExtEx(dc,uiDpi,uiDpi,nullptr);
    return saved;
}
std::wstring status = L"Ready. Create your first event.";

const COLORREF BG = RGB(29, 43, 70);
const COLORREF CARD = RGB(47, 64, 98);
const COLORREF INPUT_COLOR = RGB(31, 47, 77);
const COLORREF BORDER = RGB(124, 156, 210);
const COLORREF TEXT = RGB(250, 252, 255);
const COLORREF MUTED = RGB(223, 233, 249);
const COLORREF PURPLE = RGB(85, 79, 207);
const COLORREF TEAL = RGB(57, 158, 184);
const COLORREF WHITE_TEXT = RGB(255, 255, 255);
const COLORREF CHIP = RGB(42, 60, 96);

enum { ID_TITLE = 101, ID_DATE, ID_PRIORITY, ID_ADD,
       ID_EVENTS, ID_CHANNEL, ID_SEND, ID_HISTORY, ID_CALENDAR, ID_CALENDAR_POPUP,
       ID_LOW, ID_MEDIUM, ID_HIGH, ID_EMAIL, ID_SMS, ID_SYSTEM, ID_MINIMIZE, ID_CLOSE, ID_EDIT, ID_DELETE, ID_CANCEL, ID_SEARCH, ID_REMINDER, ID_HISTORY_FILTER, ID_HISTORY_CLEAR };

// Ֆունկցիա՝ տեքստային դաշտից արժեք ստանալու համար:
std::wstring readText(HWND control) {
    int n = GetWindowTextLengthW(control);
    std::wstring value(n + 1, L'\0');
    GetWindowTextW(control, &value[0], n + 1);
    value.resize(n);
    return value;
}

// Ստուգում ենք YYYY-MM-DD ամսաթվի ձևաչափը և իրական օրերի քանակը:
bool validDate(const std::wstring& s) {
    if (s.size() != 10 || s[4] != L'-' || s[7] != L'-')
        return false;
    for (size_t i = 0; i < s.size(); ++i)
        if (i != 4 && i != 7 && (s[i] < L'0' || s[i] > L'9'))
            return false;
    int year = std::stoi(s.substr(0, 4));
    int month = std::stoi(s.substr(5, 2));
    int day = std::stoi(s.substr(8, 2));
    if (year < 1 || month < 1 || month > 12)
        return false;
    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0))
        days[1] = 29;
    return day >= 1 && day <= days[month - 1];
}

std::wstring priorityText(Priority p) {
    switch (p) {
    case Priority::Low: return L"Low";
    case Priority::High: return L"High";
    default: return L"Medium";
    }
}

// Յուրաքանչյուր կոճակի hover վիճակն ու սահուն անցումը:
struct ButtonHover {
    WNDPROC originalProc = nullptr;
    bool target = false;
    double amount = 0.0;
};
const wchar_t* HOVER_PROPERTY = L"EventHubHoverState";
const UINT_PTR HOVER_TIMER = 0xA551;

LRESULT CALLBACK hoverButtonProc(HWND h, UINT message, WPARAM wp, LPARAM lp) {
    auto* state = reinterpret_cast<ButtonHover*>(GetPropW(h,HOVER_PROPERTY));
    if (!state) return DefWindowProcW(h,message,wp,lp);
    WNDPROC original = state->originalProc;
    switch(message) {
    case WM_MOUSEMOVE:
        if(!state->target) {
            state->target=true;
            TRACKMOUSEEVENT track{};
            track.cbSize=sizeof(track);
            track.dwFlags=TME_LEAVE;
            track.hwndTrack=h;
            TrackMouseEvent(&track);
            SetTimer(h,HOVER_TIMER,16,nullptr);
        }
        break;
    case WM_MOUSELEAVE:
        state->target=false;
        SetTimer(h,HOVER_TIMER,16,nullptr);
        break;
    case WM_TIMER:
        if(wp==HOVER_TIMER) {
            // 16 ms ընդմիջումներով գույնն ու եզրը սահուն են փոխվում:
            if(state->target) {
                state->amount+=.14;
                if(state->amount>=1.0) { state->amount=1.0; KillTimer(h,HOVER_TIMER); }
            } else {
                state->amount-=.14;
                if(state->amount<=0.0) { state->amount=0.0; KillTimer(h,HOVER_TIMER); }
            }
            InvalidateRect(h,nullptr,FALSE);
            return 0;
        }
        break;
    case WM_SETCURSOR:
        if(LOWORD(lp)==HTCLIENT) {
            SetCursor(LoadCursorW(nullptr,IDC_HAND));
            return TRUE;
        }
        break;
    case WM_NCDESTROY:
        KillTimer(h,HOVER_TIMER);
        RemovePropW(h,HOVER_PROPERTY);
        SetWindowLongPtrW(h,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(original));
        delete state;
        return CallWindowProcW(original,h,message,wp,lp);
    }
    return CallWindowProcW(original,h,message,wp,lp);
}
void enableHover(HWND h) {
    if(!h)return;
    auto* state=new ButtonHover;
    state->originalProc=reinterpret_cast<WNDPROC>(GetWindowLongPtrW(h,GWLP_WNDPROC));
    if(!state->originalProc || !SetPropW(h,HOVER_PROPERTY,reinterpret_cast<HANDLE>(state))) {
        delete state;
        return;
    }
    SetWindowLongPtrW(h,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(hoverButtonProc));
}
double getHover(HWND h) {
    auto* state=reinterpret_cast<ButtonHover*>(GetPropW(h,HOVER_PROPERTY));
    return state?state->amount:0.0;
}

// Օժանդակ ֆունկցիա՝ Windows-ի կառավարման տարր ստեղծելու համար:
HWND makeControl(HWND parent, const wchar_t* kind,
    const wchar_t* text, DWORD style, int x, int y,
    int width, int height, int id, DWORD exStyle = 0) {
    HWND h = CreateWindowExW(exStyle, kind, text,
        WS_CHILD | WS_VISIBLE | style, px(x), px(y), px(x+width)-px(x), px(y+height)-px(y),
        parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        appInstance, nullptr);
    SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    if(kind && lstrcmpiW(kind,L"BUTTON")==0) enableHover(h);
    return h;
}

void addRow(HWND list, const std::wstring& text) {
    LRESULT row = SendMessageW(list, LB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(text.c_str()));
    if (row >= 0)
        SendMessageW(list, LB_SETCURSEL, static_cast<WPARAM>(row), 0);
}

// Ապակու շերտերը՝ միասնական ոճով բոլոր կլորացված տարրերի համար։
COLORREF tint(COLORREF a, COLORREF b, double amount) {
    return RGB(
        static_cast<int>(GetRValue(a)+(GetRValue(b)-GetRValue(a))*amount),
        static_cast<int>(GetGValue(a)+(GetGValue(b)-GetGValue(a))*amount),
        static_cast<int>(GetBValue(a)+(GetBValue(b)-GetBValue(a))*amount));
}
void vertexColor(TRIVERTEX& v, int x, int y, COLORREF color) {
    v.x=x; v.y=y;
    v.Red=static_cast<COLOR16>(GetRValue(color)<<8);
    v.Green=static_cast<COLOR16>(GetGValue(color)<<8);
    v.Blue=static_cast<COLOR16>(GetBValue(color)<<8);
    v.Alpha=0;
}
void verticalGlass(HDC dc, int w, int h, COLORREF color, bool field) {
    RECT rect{0,0,w,h};
    HBRUSH brush=CreateSolidBrush(color);
    FillRect(dc,&rect,brush);
    DeleteObject(brush);

    // Վերևում լուսավոր անդրադարձ, ներքևում մեղմ ստվեր:
    int top=field ? 5 : h/3;
    if(top<1) top=1;
    if(top>=h) top=h-1;
    int bottom=field ? h-4 : (h*3)/4;
    if(bottom<=top) bottom=top+1;
    if(bottom>=h) bottom=h-1;
    if(h<4) return;

    COLORREF topColor=tint(color,RGB(190,216,255),field?.025:.05);
    COLORREF bottomColor=tint(color,RGB(4,11,28),field?.015:.01);
    TRIVERTEX v[6]{};
    vertexColor(v[0],0,0,topColor);
    vertexColor(v[1],w,top,color);
    vertexColor(v[2],0,top,color);
    vertexColor(v[3],w,bottom,color);
    vertexColor(v[4],0,bottom,color);
    vertexColor(v[5],w,h,bottomColor);
    GRADIENT_RECT strips[3]={{0,1},{2,3},{4,5}};
    GradientFill(dc,v,6,strips,3,GRADIENT_FILL_RECT_V);
}
void roundedCard(HDC dc, RECT r, COLORREF color, COLORREF border,
    int radius=18, BYTE alpha=237) {
    r=pixels(r);
    radius=px(radius);
    int w=r.right-r.left, h=r.bottom-r.top;
    if(w<=0||h<=0)return;
    HDC buffer=CreateCompatibleDC(dc);
    HBITMAP bitmap=CreateCompatibleBitmap(dc,w,h);
    if(!buffer||!bitmap){
        if(buffer)DeleteDC(buffer);
        if(bitmap)DeleteObject(bitmap);
        return;
    }
    HGDIOBJ oldBitmap=SelectObject(buffer,bitmap);
    // Մուտքագրման դաշտի կենտրոնը նույն գույնն ունի, ինչ տեքստի ֆոնը:
    bool field=color==INPUT_COLOR;
    verticalGlass(buffer,w,h,color,field);
    int saved=SaveDC(dc);
    HRGN region=CreateRoundRectRgn(r.left,r.top,r.right,r.bottom,radius,radius);
    if(region){ExtSelectClipRgn(dc,region,RGN_AND);DeleteObject(region);}
    BLENDFUNCTION blend{AC_SRC_OVER,0,field?static_cast<BYTE>(255):alpha,0};
    AlphaBlend(dc,r.left,r.top,w,h,buffer,0,0,w,h,blend);
    RestoreDC(dc,saved);
    SelectObject(buffer,oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);

    // Մի բարակ լուսավոր եզր և մեղմ վերին անդրադարձ.
    // Ստվերներին եզր չենք ավելացնում:
    if(alpha<100)return;
    COLORREF rim=tint(border,RGB(215,232,255),.30);
    HPEN pen=CreatePen(PS_SOLID,1,rim);
    HGDIOBJ oldPen=SelectObject(dc,pen);
    HGDIOBJ oldBrush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
    RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);
    SelectObject(dc,oldBrush);
    SelectObject(dc,oldPen);
    DeleteObject(pen);
}
void glassPanel(HDC dc, RECT r) {
    RECT shadow = r;
    OffsetRect(&shadow, 1, 4);
    roundedCard(dc, shadow, RGB(16, 26, 48), RGB(18, 27, 48), 24, 37);
    roundedCard(dc, r, RGB(47,64,98), RGB(128,156,206), 24, 216);
}

// Բաց գունային գրադիենտ և փափուկ լուսավոր բծեր ֆոնում:
// Ֆոնը ստեղծվում է մեկ անգամ և պահվում որպես bitmap:
BYTE mixColor(double base, double light, double factor) {
    double result = base + (light - base) * factor;
    if (result < 0.0) result = 0.0;
    if (result > 255.0) result = 255.0;
    return static_cast<BYTE>(result);
}
void drawBackground(HDC dc, RECT area) {
    int w = area.right - area.left, h = area.bottom - area.top;
    if (w <= 0 || h <= 0) return;
    if (!glassBackground || w != bgWidth || h != bgHeight) {
        if (glassBackground) DeleteObject(glassBackground);
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = w;
        info.bmiHeader.biHeight = -h;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        glassBackground = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        bgWidth = w;
        bgHeight = h;
        if (glassBackground && bits) {
            RGBQUAD* pixels = static_cast<RGBQUAD*>(bits);
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; ++x) {
                    double u = static_cast<double>(x) / w;
                    double v = static_cast<double>(y) / h;
                    double t = (u + v) / 2.0;
                    double glow1 = 0.68 * std::exp(-9.0*((u-.16)*(u-.16)+(v-.03)*(v-.03)));
                    double glow2 = 0.57 * std::exp(-11.0*((u-.92)*(u-.92)+(v-.42)*(v-.42)));
                    double glow3 = 0.32 * std::exp(-13.0*((u-.35)*(u-.35)+(v-.96)*(v-.96)));
                    BYTE r = mixColor(mixColor(mixColor(29+6*t,79,glow1),32,glow2),62,glow3);
                    BYTE g = mixColor(mixColor(mixColor(43+7*t,77,glow1),112,glow2),77,glow3);
                    BYTE b = mixColor(mixColor(mixColor(70+8*t,143,glow1),153,glow2),123,glow3);
                    RGBQUAD& pixel = pixels[y*w+x];
                    pixel.rgbRed = r;
                    pixel.rgbGreen = g;
                    pixel.rgbBlue = b;
                    pixel.rgbReserved = 0;
                }
            }
        }
    }
    if (glassBackground) {
        HDC bg = CreateCompatibleDC(dc);
        if (bg) {
            HGDIOBJ old = SelectObject(bg, glassBackground);
            BitBlt(dc, 0, 0, w, h, bg, 0, 0, SRCCOPY);
            SelectObject(bg, old);
            DeleteDC(bg);
            return;
        }
    }
    HBRUSH fallback = CreateSolidBrush(BG);
    FillRect(dc, &area, fallback);
    DeleteObject(fallback);
}
void writeLabel(HDC dc, const std::wstring& value, RECT r,
    HFONT face, COLORREF color, UINT align = DT_LEFT) {
    r=pixels(r);
    HGDIOBJ oldFont = SelectObject(dc, face);
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, value.c_str(), -1, &r,
        align | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(dc, oldFont);
}

HFONT makeFont(int px, int weight = FW_NORMAL) {
    return CreateFontW(-MulDiv(px,uiDpi,96), 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Manrope");
}

// Պահպանման հասցեն՝ Windows-ի տվյալ օգտատիրոջ LocalAppData թղթապանակում։
std::filesystem::path dataPath() {
    wchar_t folder[32768]{};
    DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",folder,32768);
    if(n>0 && n<32768)
        return std::filesystem::path(folder)/L"EventHub"/L"events.evh";
    return std::filesystem::current_path()/L"EventHubData.evh";
}
std::wstring currentDate() {
    SYSTEMTIME t{}; GetLocalTime(&t);
    wchar_t date[16]{};
    swprintf_s(date,16,L"%04u-%02u-%02u",unsigned(t.wYear),unsigned(t.wMonth),unsigned(t.wDay));
    return date;
}
std::wstring currentTimestamp() {
    SYSTEMTIME t{}; GetLocalTime(&t);
    wchar_t time[32]{};
    swprintf_s(time,32,L"%04u-%02u-%02u  %02u:%02u:%02u",unsigned(t.wYear),
        unsigned(t.wMonth),unsigned(t.wDay),unsigned(t.wHour),unsigned(t.wMinute),unsigned(t.wSecond));
    return time;
}

// Toast և հաշվիչների անիմացիան՝ մեկ ընդհանուր timer-ով։
void showToast(HWND window,const std::wstring& title,const std::wstring& detail) {
    toastTitle=title; toastDetail=detail; toastStart=GetTickCount64();
    // Toast-ը հայտնվում է մեկ անգամ և մնում անշարժ։
    KillTimer(window,TOAST_TIMER);
    SetTimer(window,TOAST_TIMER,3400,nullptr);
    RECT header=pixels({495,8,900,78});
    InvalidateRect(window,&header,FALSE);
}
void animateCounters(HWND window) {
    fromEvents=shownEvents; fromNotifications=shownNotifications;
    counterStart=GetTickCount64();
    SetTimer(window,UI_TIMER,30,nullptr);
}
bool saveData(HWND window) {
    if(!persistenceEnabled) {
        status=L"Changes are not saved: original data file could not be read.";
        showToast(window,L"Not saved",L"Original data file was protected.");
        return false;
    }
    try {
        manager.save(storagePath);
        lastSaveFailed=false;
        return true;
    } catch(const std::exception&) {
        lastSaveFailed=true;
        status=L"Unable to save to disk. Data remains in memory.";
        showToast(window,L"Save failed",L"Data remains in this session.");
        return false;
    }
}
int selectedEvent() {
    if(!eventList) return -1;
    LRESULT row=SendMessageW(eventList,LB_GETCURSEL,0,0);
    if(row==LB_ERR || static_cast<std::size_t>(row)>=visibleEventIndexes.size()) return -1;
    return static_cast<int>(visibleEventIndexes[static_cast<std::size_t>(row)]);
}
void updateActions(HWND window) {
    bool selected=selectedEvent()>=0;
    EnableWindow(GetDlgItem(window,ID_EDIT),selected);
    EnableWindow(GetDlgItem(window,ID_DELETE),selected);
    EnableWindow(GetDlgItem(window,ID_SEND),selected);
    InvalidateRect(GetDlgItem(window,ID_EDIT),nullptr,FALSE);
    InvalidateRect(GetDlgItem(window,ID_DELETE),nullptr,FALSE);
    InvalidateRect(GetDlgItem(window,ID_SEND),nullptr,FALSE);
}
void refreshEvents(HWND window,int selection) {
    SendMessageW(eventList,LB_RESETCONTENT,0,0);
    visibleEventIndexes=manager.searchEvents(searchInput?readText(searchInput):L"");
    int selectedRow=-1;
    for(std::size_t row=0;row<visibleEventIndexes.size();++row) {
        std::size_t index=visibleEventIndexes[row];
        const Event& e=manager.getEvents()[index];
        SendMessageW(eventList,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(e.getTitle().c_str()));
        if(static_cast<int>(index)==selection) selectedRow=static_cast<int>(row);
    }
    if(selectedRow<0 && !visibleEventIndexes.empty()) selectedRow=0;
    if(selectedRow>=0) SendMessageW(eventList,LB_SETCURSEL,selectedRow,0);
    ShowWindow(eventList,visibleEventIndexes.empty()?SW_HIDE:SW_SHOW);
    updateActions(window);
    InvalidateRect(window,nullptr,FALSE);
}
// Պատմության ֆիլտրի պիտակը՝ ըստ ընտրված տեսակի։
std::wstring historyFilterLabel() {
    const wchar_t* labels[]={L"All",L"Email",L"SMS",L"System",L"Reminder"};
    return std::wstring(L"Filter: ")+labels[historyFilter+1];
}

// Ցանկում պահում ենք սկզբնական գրառումների ինդեքսները։
void refreshHistory(HWND window) {
    if(!historyList) return;
    SendMessageW(historyList,WM_SETREDRAW,FALSE,0);
    SendMessageW(historyList,LB_RESETCONTENT,0,0);
    visibleHistoryIndexes=manager.filterHistory(historyFilter);
    for(std::size_t index:visibleHistoryIndexes) {
        const auto& record=manager.getHistory()[index];
        SendMessageW(historyList,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(record.message.c_str()));
    }
    if(!visibleHistoryIndexes.empty())
        SendMessageW(historyList,LB_SETCURSEL,visibleHistoryIndexes.size()-1,0);
    SendMessageW(historyList,WM_SETREDRAW,TRUE,0);
    ShowWindow(historyList,visibleHistoryIndexes.empty()?SW_HIDE:SW_SHOW);
    InvalidateRect(historyList,nullptr,FALSE);
    EnableWindow(GetDlgItem(window,ID_HISTORY_CLEAR),!manager.getHistory().empty());
    SetWindowTextW(GetDlgItem(window,ID_HISTORY_FILTER),historyFilterLabel().c_str());
    InvalidateRect(GetDlgItem(window,ID_HISTORY_CLEAR),nullptr,FALSE);
    InvalidateRect(GetDlgItem(window,ID_HISTORY_FILTER),nullptr,FALSE);
    RECT panel=pixels({388,491,976,666});
    InvalidateRect(window,&panel,FALSE);
}

void chooseHistoryFilter(HWND window) {
    HMENU menu=CreatePopupMenu();
    if(!menu) return;
    const wchar_t* labels[]={L"All notifications",L"Email",L"SMS",L"System",L"Reminder"};
    for(int i=0;i<5;++i)
        AppendMenuW(menu,MF_STRING|(historyFilter==i-1?MF_CHECKED:MF_UNCHECKED),
            2001+i,labels[i]);
    RECT anchor{};
    GetWindowRect(GetDlgItem(window,ID_HISTORY_FILTER),&anchor);
    UINT choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_LEFTALIGN|TPM_TOPALIGN,
        anchor.left,anchor.bottom+px(3),0,window,nullptr);
    DestroyMenu(menu);
    if(choice>=2001 && choice<=2005) {
        historyFilter=static_cast<int>(choice)-2002;
        refreshHistory(window);
    }
}

void clearAllHistory(HWND window) {
    if(manager.getHistory().empty()) return;
    if(MessageBoxW(window,L"Clear all notification history? This will remove every notification, including hidden filtered results. Events and their reminders will remain.",
        L"Clear notification history",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) return;
    manager.clearHistory();
    historyFilter=-1;
    refreshHistory(window);
    animateCounters(window);
    status=L"Notification history cleared.";
    if(saveData(window)) showToast(window,L"History cleared",L"All notifications were removed.");
    InvalidateRect(window,nullptr,FALSE);
}

void resetEdit(HWND window,bool resetFields) {
    editingIndex=-1;
    if(resetFields) {
        SetWindowTextW(titleInput,L"");
        SetWindowTextW(dateInput,currentDate().c_str());
        SetWindowTextW(reminderInput,L"");
        priorityChoice=1;
        redrawChoices(window,ID_LOW,ID_HIGH);
    }
    ShowWindow(GetDlgItem(window,ID_CANCEL),SW_HIDE);
    InvalidateRect(GetDlgItem(window,ID_ADD),nullptr,FALSE);
    InvalidateRect(window,nullptr,FALSE);
}
void editEvent(HWND window) {
    int index=selectedEvent();
    if(index<0) return;
    const Event& event=manager.getEvents()[index];
    editingIndex=index;
    SetWindowTextW(titleInput,event.getTitle().c_str());
    SetWindowTextW(dateInput,event.getDate().c_str());
    SetWindowTextW(reminderInput,event.getReminderTime().c_str());
    priorityChoice=static_cast<int>(event.getPriority());
    redrawChoices(window,ID_LOW,ID_HIGH);
    ShowWindow(GetDlgItem(window,ID_CANCEL),SW_SHOW);
    InvalidateRect(GetDlgItem(window,ID_ADD),nullptr,FALSE);
    SetFocus(titleInput);
    SendMessageW(titleInput,EM_SETSEL,0,-1);
    status=L"Editing the selected event. Save changes or cancel.";
    InvalidateRect(window,nullptr,FALSE);
}
void deleteEvent(HWND window) {
    int index=selectedEvent();
    if(index<0) return;
    if(MessageBoxW(window,L"Delete the selected event? Notification history will remain.",
        L"Delete event",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) return;
    try {
        manager.deleteEvent(static_cast<size_t>(index));
        // Պահպանում ենք պատմությունը՝ նույնիսկ իրադարձությունը ջնջելուց հետո։
        if(editingIndex>=0) resetEdit(window,true);
        int next=index;
        if(next>=static_cast<int>(manager.getEvents().size()))
            next=static_cast<int>(manager.getEvents().size())-1;
        refreshEvents(window,next);
        animateCounters(window);
        status=L"Event deleted.";
        if(saveData(window)) showToast(window,L"Event deleted",L"Your changes were saved.");
    } catch(const std::exception&) {
        showToast(window,L"Could not delete",L"Select an existing event.");
    }
}

// Ստեղծում կամ խմբագրում՝ մեկ ընդհանուր մուտքագրման ձևով։
void createEvent(HWND window) {
    if(calendar) ShowWindow(calendar,SW_HIDE);
    try {
        std::wstring title=readText(titleInput);
        std::wstring date=readText(dateInput);
        if(title.find_first_not_of(L" 	")==std::wstring::npos)
            throw std::invalid_argument("Enter an event title.");
        if(!validDate(date))
            throw std::invalid_argument("Enter a valid date: YYYY-MM-DD.");
        std::wstring reminderTime=readText(reminderInput);
        if(!Event::validReminderTime(reminderTime))
            throw std::invalid_argument("Reminder time must be HH:MM (00:00 - 23:59), or empty.");
        Event event(title,date,static_cast<Priority>(priorityChoice),reminderTime);
        bool editing=editingIndex>=0;
        int index=editingIndex;
        if(editing) manager.updateEvent(static_cast<size_t>(index),event);
        else {
            manager.addEvent(event);
            index=static_cast<int>(manager.getEvents().size())-1;
        }
        resetEdit(window,false);
        SetWindowTextW(titleInput,L"");
        SetWindowTextW(reminderInput,L"");
        // Ստեղծված կամ խմբագրված իրադարձությունը միշտ նորից տեսանելի է։
        if(searchInput) SetWindowTextW(searchInput,L"");
        refreshEvents(window,index);
        animateCounters(window);
        status=editing?L"Event updated.":L"Event added. Select a notification channel and send.";
        if(saveData(window)) showToast(window,editing?L"Event updated":L"Event created",L"Your changes were saved.");
    } catch(const std::exception& error) {
        std::string msg=error.what();
        std::wstring text(msg.begin(),msg.end());
        MessageBoxW(window,text.c_str(),L"Please check the input",MB_OK|MB_ICONWARNING);
    }
}

void sendNotification(HWND window) {
    if (calendar) ShowWindow(calendar, SW_HIDE);
    try {
        int index=selectedEvent();
        if(index<0)
            throw std::invalid_argument("Select an event first.");

        int channel = channelChoice;

        // Պոլիմորֆիզմ. նույն ինտերֆեյսի միջոցով ընտրում ենք տարբեր դասեր:
        std::unique_ptr<INotification> notification;
        if (channel == 0)
            notification = std::make_unique<EmailNotification>();
        else if (channel == 1)
            notification = std::make_unique<SMSNotification>();
        else
            notification = std::make_unique<SystemNotification>();

        manager.notify(static_cast<size_t>(index), std::move(notification),currentTimestamp());
    }
    catch (const std::exception& error) {
        std::string msg = error.what();
        std::wstring text(msg.begin(), msg.end());
        MessageBoxW(window, text.c_str(), L"Notification", MB_OK | MB_ICONWARNING);
    }
}

// Windows-ի timer-ը պարբերաբար ստուգում է հիշեցումները։
void checkReminderTimer(HWND window) {
    SYSTEMTIME now{};GetLocalTime(&now);
    wchar_t date[16]{}, time[8]{};
    swprintf_s(date,16,L"%04u-%02u-%02u",unsigned(now.wYear),
        unsigned(now.wMonth),unsigned(now.wDay));
    swprintf_s(time,8,L"%02u:%02u",unsigned(now.wHour),unsigned(now.wMinute));
    try {
        std::size_t count=manager.checkReminders(date,time,currentTimestamp());
        if(count>0) {
            InvalidateRect(eventList,nullptr,FALSE);
            InvalidateRect(window,nullptr,FALSE);
        }
    } catch(const std::exception&) {
        status=L"Could not process a reminder.";
        InvalidateRect(window,nullptr,FALSE);
    }
}

void createUI(HWND window) {
    font = makeFont(17, FW_MEDIUM);
    smallFont = makeFont(15, FW_MEDIUM);
    headingFont = makeFont(23, FW_BOLD);
    titleFont = makeFont(32, FW_BOLD);
    numberFont = makeFont(37, FW_BOLD);
    inputBrush = CreateSolidBrush(INPUT_COLOR);

    // Փակման և փոքրացման կոճակները՝ սեփական վերնագրագոտում:
    makeControl(window,L"BUTTON",L"Minimize",BS_OWNERDRAW,904,16,32,32,ID_MINIMIZE);
    makeControl(window,L"BUTTON",L"Close",BS_OWNERDRAW,944,16,32,32,ID_CLOSE);

    // Իրադարձության մուտքագրում. Կլորացված դաշտի ներսում սովորական EDIT է:
    titleInput = makeControl(window, L"EDIT", L"", WS_TABSTOP | ES_AUTOHSCROLL,
        58, 274, 277, 23, ID_TITLE);
    SendMessageW(titleInput, EM_SETLIMITTEXT, 38, 0);

    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t today[16]{};
    swprintf_s(today,16,L"%04u-%02u-%02u",static_cast<unsigned>(now.wYear),
        static_cast<unsigned>(now.wMonth),static_cast<unsigned>(now.wDay));
    dateInput = makeControl(window,L"EDIT",today,WS_TABSTOP | ES_AUTOHSCROLL,
        58, 348, 230, 23, ID_DATE);
    SendMessageW(dateInput, EM_SETLIMITTEXT, 10, 0);
    makeControl(window,L"BUTTON",L"Calendar",BS_OWNERDRAW | WS_TABSTOP,
        311,341,35,34,ID_CALENDAR);

    // Ժամի դաշտը դատարկ թողնելու դեպքում հիշեցում չի ստեղծվում։
    reminderInput=makeControl(window,L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,
        80,494,258,23,ID_REMINDER);
    SendMessageW(reminderInput,EM_SETLIMITTEXT,5,0);
    SendMessageW(reminderInput,EDIT_SET_CUE_BANNER,FALSE,reinterpret_cast<LPARAM>(L"HH:MM"));

    // Ընտրության կոճակներ՝ առանց հին ոճի dropdown-ի:
    makeControl(window,L"BUTTON",L"Low",BS_OWNERDRAW | WS_TABSTOP,48,415,94,40,ID_LOW);
    makeControl(window,L"BUTTON",L"Medium",BS_OWNERDRAW | WS_TABSTOP,150,415,98,40,ID_MEDIUM);
    makeControl(window,L"BUTTON",L"High",BS_OWNERDRAW | WS_TABSTOP,256,415,94,40,ID_HIGH);

    makeControl(window,L"BUTTON",L"Add event",BS_OWNERDRAW | WS_TABSTOP,
        48,535,302,48,ID_ADD);
    HWND cancel=makeControl(window,L"BUTTON",L"Cancel editing",BS_OWNERDRAW|WS_TABSTOP,
        48,590,302,34,ID_CANCEL);
    ShowWindow(cancel,SW_HIDE);
    searchInput=makeControl(window,L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,
        591,207,166,23,ID_SEARCH);
    SendMessageW(searchInput,EM_SETLIMITTEXT,60,0);
    SendMessageW(searchInput,EDIT_SET_CUE_BANNER,TRUE,reinterpret_cast<LPARAM>(L"Search..."));
    makeControl(window,L"BUTTON",L"Edit",BS_OWNERDRAW|WS_TABSTOP,780,203,80,30,ID_EDIT);
    makeControl(window,L"BUTTON",L"Delete",BS_OWNERDRAW|WS_TABSTOP,870,203,84,30,ID_DELETE);

    eventList = makeControl(window,L"LISTBOX",L"",
        LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | WS_VSCROLL | WS_TABSTOP,
        406,256,548,116,ID_EVENTS);
    ShowWindow(eventList,SW_HIDE);

    makeControl(window,L"BUTTON",L"Email",BS_OWNERDRAW | WS_TABSTOP,406,415,94,40,ID_EMAIL);
    makeControl(window,L"BUTTON",L"SMS",BS_OWNERDRAW | WS_TABSTOP,508,415,82,40,ID_SMS);
    makeControl(window,L"BUTTON",L"System",BS_OWNERDRAW | WS_TABSTOP,598,415,100,40,ID_SYSTEM);
    makeControl(window,L"BUTTON",L"Send notification",BS_OWNERDRAW | WS_TABSTOP,
        714,415,240,40,ID_SEND);

    makeControl(window,L"BUTTON",L"Filter: All",BS_OWNERDRAW|WS_TABSTOP,
        669,502,173,30,ID_HISTORY_FILTER);
    makeControl(window,L"BUTTON",L"Clear all",BS_OWNERDRAW|WS_TABSTOP,
        852,502,102,30,ID_HISTORY_CLEAR);
    historyList = makeControl(window,L"LISTBOX",L"",
        LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | WS_VSCROLL,
        406,536,548,116,ID_HISTORY);
    ShowWindow(historyList,SW_HIDE);

    // Առանձին սեփական popup պատուհան. չի հայտնվում մյուս տարրերի հետևում:
    calendarOwner = window;
    calendar = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        L"EventHubCalendar",L"Choose date",WS_POPUP,
        0,0,px(CAL_WIDTH),px(CAL_HEIGHT),window,nullptr,appInstance,nullptr);
    if (calendar) {
        HRGN shape=CreateRoundRectRgn(0,0,px(CAL_WIDTH)+1,px(CAL_HEIGHT)+1,px(20),px(20));
        if (shape && !SetWindowRgn(calendar,shape,TRUE)) DeleteObject(shape);
    }
    // Նախ բեռնում ենք արդեն պահպանված տվյալները։
    try {
        storagePath=dataPath();
        manager.load(storagePath);
    } catch(const std::exception&) {
        persistenceEnabled=false;
        status=L"Saved file could not be read. This session is not saved.";
    }
    refreshEvents(window,manager.getEvents().empty()?-1:0);
    refreshHistory(window);
    shownEvents=manager.getEvents().size();
    shownNotifications=manager.getHistory().size();

    // Հետադարձ կանչ՝ ծանուցումից հետո թարմացնում է UI-ն և պահպանում։
    manager.setCallback([window](const NotificationRecord& record) {
        refreshHistory(window);
        const bool reminder=record.channel==NotificationChannel::Reminder;
        status=reminder?L"Reminder delivered. See notification history.":L"Notification delivered in simulation.";
        animateCounters(window);
        bool saved=saveData(window);
        if(reminder) {
            // Տեղային հիշեցում՝ Toast, ձայն և անհրաժեշտության դեպքում taskbar-ի ազդանշան։
            showToast(window,L"Reminder due",record.message.substr(10));
            MessageBeep(MB_ICONINFORMATION);
            if(GetForegroundWindow()!=window) {
                FLASHWINFO flash{sizeof(FLASHWINFO),window,FLASHW_TRAY,3,0};
                FlashWindowEx(&flash);
            }
        } else if(saved) showToast(window,L"Notification sent",L"Simulation saved in history.");
        InvalidateRect(window,nullptr,FALSE);
    });
    SetTimer(window,REMINDER_TIMER,1000,nullptr);
}

// Կալենդարի ամիսների օրերի քանակ:
int calendarDays(int year,int month) {
    int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(month==2 && (year%400==0 || (year%4==0 && year%100!=0))) return 29;
    return days[month-1];
}
// Շաբաթվա օրը. 0 = Monday, 6 = Sunday:
int monthStart(int year,int month) {
    int offsets[]={0,3,2,5,0,3,5,1,4,6,2,4};
    if (month<3) --year;
    int sundayBased=(year+year/4-year/100+year/400+offsets[month-1]+1)%7;
    return (sundayBased+6)%7;
}
void toggleCalendar() {
    if(!calendar) return;
    if(IsWindowVisible(calendar)) {
        ShowWindow(calendar,SW_HIDE);
        return;
    }
    SYSTEMTIME today{};
    GetLocalTime(&today);
    calYear=today.wYear; calMonth=today.wMonth; calDay=today.wDay;
    std::wstring current=readText(dateInput);
    if(validDate(current)) {
        calYear=std::stoi(current.substr(0,4));
        calMonth=std::stoi(current.substr(5,2));
        calDay=std::stoi(current.substr(8,2));
    }
    chosenYear=calYear; chosenMonth=calMonth; chosenDay=calDay;
    calendarHover=-1;
    RECT field{};
    GetWindowRect(dateInput,&field);
    int x=field.left-px(10), y=field.bottom+px(12);
    const int popupWidth=px(CAL_WIDTH), popupHeight=px(CAL_HEIGHT);
    MONITORINFO mi{};
    mi.cbSize=sizeof(mi);
    HMONITOR monitor=MonitorFromRect(&field,MONITOR_DEFAULTTONEAREST);
    if(GetMonitorInfoW(monitor,&mi)) {
        if(x+popupWidth>mi.rcWork.right) x=mi.rcWork.right-popupWidth;
        if(x<mi.rcWork.left) x=mi.rcWork.left;
        if(y+popupHeight>mi.rcWork.bottom) y=field.top-popupHeight-px(8);
        if(y<mi.rcWork.top) y=mi.rcWork.top;
    }
    SetWindowPos(calendar,HWND_TOPMOST,x,y,popupWidth,popupHeight,SWP_SHOWWINDOW);
    InvalidateRect(calendar,nullptr,TRUE);
    SetForegroundWindow(calendar);
    SetFocus(calendar);
}
void selectCalendarDate(int year,int month,int day) {
    wchar_t value[16]{};
    swprintf_s(value,16,L"%04d-%02d-%02d",year,month,day);
    SetWindowTextW(dateInput,value);
    ShowWindow(calendar,SW_HIDE);
    SetForegroundWindow(calendarOwner);
    SetFocus(dateInput);
}
bool inside(RECT r,int x,int y) {
    return x>=r.left && x<r.right && y>=r.top && y<r.bottom;
}
RECT dayRect(int slot) {
    int x=19+(slot%7)*40, y=85+(slot/7)*36;
    return RECT{x,y,x+36,y+32};
}
int dayAt(int x,int y) {
    int first=monthStart(calYear,calMonth);
    int count=calendarDays(calYear,calMonth);
    for(int d=1;d<=count;++d)
        if(inside(dayRect(first+d-1),x,y)) return d;
    return -1;
}
void shiftMonth(int direction) {
    if(direction<0 && calYear==1 && calMonth==1) return;
    if(direction>0 && calYear==9999 && calMonth==12) return;
    calMonth+=direction;
    if(calMonth==0){calMonth=12;--calYear;}
    if(calMonth==13){calMonth=1;++calYear;}
    calendarHover=-1;
}
void drawCalendarPopup(HWND window) {
    PAINTSTRUCT ps;
    HDC dc=BeginPaint(window,&ps);
    RECT area{0,0,CAL_WIDTH,CAL_HEIGHT};
    HBRUSH base=CreateSolidBrush(RGB(37,54,87));
    RECT physicalArea=pixels(area);
    FillRect(dc,&physicalArea,base);
    DeleteObject(base);
    roundedCard(dc,area,RGB(43,60,95),RGB(144,174,224),20);
    roundedCard(dc,{15,15,49,49},calendarHover==-2?RGB(81,104,168):CHIP,BORDER,10);
    roundedCard(dc,{269,15,303,49},calendarHover==-3?RGB(81,104,168):CHIP,BORDER,10);
    writeLabel(dc,L"<",{15,15,49,49},headingFont,TEXT,DT_CENTER);
    writeLabel(dc,L">",{269,15,303,49},headingFont,TEXT,DT_CENTER);
    std::wstring monthTitle=std::wstring(MONTHS[calMonth-1])+L" "+std::to_wstring(calYear);
    writeLabel(dc,monthTitle,{54,13,264,51},headingFont,TEXT,DT_CENTER);

    const wchar_t* days[]={L"Mon",L"Tue",L"Wed",L"Thu",L"Fri",L"Sat",L"Sun"};
    for(int i=0;i<7;++i) {
        RECT r{19+i*40,54,55+i*40,80};
        writeLabel(dc,days[i],r,smallFont,MUTED,DT_CENTER);
    }
    SYSTEMTIME today{};
    GetLocalTime(&today);
    int first=monthStart(calYear,calMonth);
    for(int day=1;day<=calendarDays(calYear,calMonth);++day) {
        RECT r=dayRect(first+day-1);
        bool selected=calYear==chosenYear && calMonth==chosenMonth && day==chosenDay;
        bool isToday=calYear==today.wYear && calMonth==today.wMonth && day==today.wDay;
        if(selected) roundedCard(dc,r,PURPLE,RGB(176,184,255),9);
        else if(day==calendarHover) roundedCard(dc,r,RGB(67,91,142),BORDER,9);
        else if(isToday) roundedCard(dc,r,CHIP,RGB(117,176,231),9);
        writeLabel(dc,std::to_wstring(day),r,font,TEXT,DT_CENTER);
    }
    roundedCard(dc,{19,309,299,337},calendarHover==-4?RGB(81,104,168):CHIP,BORDER,9);
    writeLabel(dc,L"Today",{19,309,299,337},smallFont,TEXT,DT_CENTER);
    EndPaint(window,&ps);
}
LRESULT CALLBACK calendarProc(HWND window,UINT message,WPARAM wp,LPARAM lp) {
    switch(message) {
    case WM_PAINT: drawCalendarPopup(window); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_MOUSEMOVE: {
        int x=dip(static_cast<short>(LOWORD(lp))),y=dip(static_cast<short>(HIWORD(lp)));
        int hover=dayAt(x,y);
        if(inside({15,15,49,49},x,y)) hover=-2;
        if(inside({269,15,303,49},x,y)) hover=-3;
        if(inside({19,309,299,337},x,y)) hover=-4;
        SetCursor(LoadCursorW(nullptr,hover==-1?IDC_ARROW:IDC_HAND));
        if(hover!=calendarHover) {calendarHover=hover;InvalidateRect(window,nullptr,FALSE);}
        TRACKMOUSEEVENT tracking{};
        tracking.cbSize=sizeof(tracking);tracking.dwFlags=TME_LEAVE;tracking.hwndTrack=window;
        TrackMouseEvent(&tracking);
        return 0;
    }
    case WM_MOUSELEAVE:
        calendarHover=-1;InvalidateRect(window,nullptr,FALSE);return 0;
    case WM_LBUTTONDOWN: {
        int x=dip(static_cast<short>(LOWORD(lp))), y=dip(static_cast<short>(HIWORD(lp)));
        if(inside({15,15,49,49},x,y)) {shiftMonth(-1);InvalidateRect(window,nullptr,FALSE);}
        else if(inside({269,15,303,49},x,y)) {shiftMonth(1);InvalidateRect(window,nullptr,FALSE);}
        else if(inside({19,309,299,337},x,y)) {
            SYSTEMTIME today{};GetLocalTime(&today);
            selectCalendarDate(today.wYear,today.wMonth,today.wDay);
        } else {
            int day=dayAt(x,y);
            if(day>0) selectCalendarDate(calYear,calMonth,day);
        }
        return 0;
    }
    case WM_KEYDOWN:
        if(wp==VK_ESCAPE){ShowWindow(window,SW_HIDE);SetForegroundWindow(calendarOwner);return 0;}
        break;
    case WM_ACTIVATE:
        if(LOWORD(wp)==WA_INACTIVE) ShowWindow(window,SW_HIDE);
        break;
    }
    return DefWindowProcW(window,message,wp,lp);
}

// Փոքր երկրաչափական նշան՝ դատարկ վիճակի համար։
void emptyState(HDC dc, RECT r, const wchar_t* title, const wchar_t* hint, bool history) {
    int center = (r.left + r.right) / 2;
    RECT bubble{center-20,r.top+7,center+20,r.top+47};
    roundedCard(dc,bubble,RGB(54,78,121),RGB(143,177,231),18);
    int iconState=beginIconDrawing(dc);
    HPEN pen = CreatePen(PS_SOLID,2,RGB(215,234,255));
    HGDIOBJ oldPen = SelectObject(dc,pen);
    HGDIOBJ oldBrush = SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
    if (history) {
        RoundRect(dc,center-10,r.top+17,center+10,r.top+34,4,4);
        MoveToEx(dc,center-5,r.top+23,nullptr); LineTo(dc,center+5,r.top+23);
        MoveToEx(dc,center-5,r.top+28,nullptr); LineTo(dc,center+5,r.top+28);
    } else {
        RoundRect(dc,center-10,r.top+17,center+10,r.top+34,4,4);
        MoveToEx(dc,center-7,r.top+22,nullptr); LineTo(dc,center+7,r.top+22);
        MoveToEx(dc,center-5,r.top+14,nullptr); LineTo(dc,center-5,r.top+20);
        MoveToEx(dc,center+5,r.top+14,nullptr); LineTo(dc,center+5,r.top+20);
    }
    SelectObject(dc,oldBrush); SelectObject(dc,oldPen); DeleteObject(pen);
    RestoreDC(dc,iconState);
    writeLabel(dc,title,{r.left,r.top+51,r.right,r.top+76},font,TEXT,DT_CENTER);
    writeLabel(dc,hint,{r.left,r.top+78,r.right,r.top+99},smallFont,MUTED,DT_CENTER);
}

// EventHub լոգո՝ զանգակ և ծանուցման փոքր լուսավոր կետ։
void drawBrandLogo(HDC dc) {
    // Ապակե հիմք՝ նույն գունային ոճով։
    roundedCard(dc,{27,15,70,58},RGB(94,95,221),RGB(151,177,255),15);

    int saved = beginIconDrawing(dc);
    LOGBRUSH white{};
    white.lbStyle = BS_SOLID;
    white.lbColor = RGB(249,251,255);
    HPEN pen = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND |
        PS_JOIN_ROUND, 2, &white, 0, nullptr);
    SelectObject(dc,pen);
    SelectObject(dc,GetStockObject(HOLLOW_BRUSH));

    // Զանգակի կլորացված ուրվագիծ։
    BeginPath(dc);
    MoveToEx(dc,38,42,nullptr);
    POINT leftCurve[] = {{41,39},{41,35},{41,32},
                         {41,27},{44,25},{48,25}};
    PolyBezierTo(dc,leftCurve,6);
    POINT rightCurve[] = {{52,25},{55,27},{55,32},
                          {55,36},{55,39},{58,42}};
    PolyBezierTo(dc,rightCurve,6);
    LineTo(dc,38,42);
    CloseFigure(dc);
    EndPath(dc);
    StrokePath(dc);

    // Զանգակի ներքևի կլորավուն հատվածը։
    MoveToEx(dc,45,46,nullptr);
    POINT clapper[] = {{46,49},{50,49},{51,46}};
    PolyBezierTo(dc,clapper,3);

    // Փոքր լուսավոր կետ՝ ծանուցման խորհրդանիշ։
    HBRUSH dot = CreateSolidBrush(RGB(149,237,255));
    SelectObject(dc,dot);
    SelectObject(dc,GetStockObject(NULL_PEN));
    Ellipse(dc,57,22,64,29);

    RestoreDC(dc,saved);
    DeleteObject(dot);
    DeleteObject(pen);
}

void drawToast(HDC dc) {
    if(!toastStart) return;
    RECT panel{504,12,883,73};
    roundedCard(dc,panel,RGB(40,67,96),RGB(147,205,237),14,255);
    bool error=toastTitle==L"Not saved" || toastTitle==L"Save failed" || toastTitle==L"Could not delete";
    RECT icon{panel.left+12,25,panel.left+42,55};
    roundedCard(dc,icon,error?RGB(132,51,73):RGB(32,107,103),
        error?RGB(252,174,192):RGB(140,237,218),12);

    // Նշանը նկարում ենք գծերով, ոչ թե տառատեսակի հատուկ սիմվոլով։
    int saved=beginIconDrawing(dc);
    int x=(icon.left+icon.right)/2,y=(icon.top+icon.bottom)/2;
    HPEN pen=CreatePen(PS_SOLID,2,WHITE_TEXT);
    HGDIOBJ old=SelectObject(dc,pen);
    if(error) {
        MoveToEx(dc,x,y-7,nullptr);LineTo(dc,x,y+2);
        MoveToEx(dc,x,y+5,nullptr);LineTo(dc,x,y+7);
    } else {
        MoveToEx(dc,x-7,y,nullptr);LineTo(dc,x-2,y+5);LineTo(dc,x+8,y-6);
    }
    SelectObject(dc,old);DeleteObject(pen);
    RestoreDC(dc,saved);

    writeLabel(dc,toastTitle,{panel.left+53,17,panel.right-10,42},font,WHITE_TEXT);
    writeLabel(dc,toastDetail,{panel.left+53,42,panel.right-10,63},smallFont,MUTED);
}
void tickAnimations(HWND window) {
    ULONGLONG now=GetTickCount64();
    bool changed=false;
    if(counterStart) {
        double t=static_cast<double>(now-counterStart)/240.0;
        if(t>1) t=1;
        auto interpolate=[t](size_t from,size_t to) {
            return static_cast<size_t>(std::round(double(from)+(double(to)-double(from))*t));
        };
        shownEvents=interpolate(fromEvents,manager.getEvents().size());
        shownNotifications=interpolate(fromNotifications,manager.getHistory().size());
        if(t>=1) counterStart=0;
        RECT counters=pixels({619,86,977,171});
        InvalidateRect(window,&counters,FALSE);
        changed=true;
    }
    if(!changed || !counterStart) KillTimer(window,UI_TIMER);
}
COLORREF counterColor() {
    if(!counterStart) return TEXT;
    double factor=1.0-static_cast<double>(GetTickCount64()-counterStart)/240.0;
    if(factor<0) factor=0;
    return tint(TEXT,RGB(133,238,224),factor);
}

void drawSearchIcon(HDC dc,int x,int y) {
    int saved=beginIconDrawing(dc);
    HPEN pen=CreatePen(PS_SOLID,2,MUTED);
    HGDIOBJ oldPen=SelectObject(dc,pen);
    HGDIOBJ oldBrush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
    Ellipse(dc,x-6,y-7,x+6,y+5);
    MoveToEx(dc,x+4,y+3,nullptr);LineTo(dc,x+9,y+8);
    SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(pen);
    RestoreDC(dc,saved);
}

void drawClockIcon(HDC dc,int x,int y,COLORREF color=MUTED) {
    int saved=beginIconDrawing(dc);
    HPEN pen=CreatePen(PS_SOLID,2,color);
    HGDIOBJ oldPen=SelectObject(dc,pen);
    HGDIOBJ oldBrush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
    Ellipse(dc,x-9,y-9,x+10,y+10);
    MoveToEx(dc,x,y-5,nullptr);LineTo(dc,x,y);LineTo(dc,x+5,y+2);
    SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(pen);
    RestoreDC(dc,saved);
}

void paintUI(HWND window) {
    PAINTSTRUCT ps;
    HDC target=BeginPaint(window,&ps);
    RECT area;
    GetClientRect(window,&area);
    HDC buffer=CreateCompatibleDC(target);
    HBITMAP bitmap=buffer?CreateCompatibleBitmap(target,area.right,area.bottom):nullptr;
    HGDIOBJ oldBitmap=nullptr;
    HDC dc=target;
    if(buffer && bitmap) {
        oldBitmap=SelectObject(buffer,bitmap);
        if(oldBitmap && oldBitmap!=HGDI_ERROR) dc=buffer;
    }
    drawBackground(dc,area);

    // Մաքուր, առանց Windows-ի հին վերնագրագոտու վերնամաս:
    drawBrandLogo(dc);
    writeLabel(dc,L"EventHub",{82,12,370,52},titleFont,TEXT);
    writeLabel(dc,L"Events & notifications",{84,51,470,73},smallFont,MUTED);

    // Ընդհանուր վիճակը. փոքր լուսավոր, ապակե հաշվիչներ:
    glassPanel(dc,{26,87,601,170});
    writeLabel(dc,L"Event overview",{48,95,575,135},headingFont,TEXT);
    SYSTEMTIME now{};
    GetLocalTime(&now);
    std::wstring date = std::wstring(WEEKDAYS[now.wDayOfWeek])+L", "+
        std::to_wstring(now.wDay)+L" "+MONTHS[now.wMonth-1]+L" "+std::to_wstring(now.wYear);
    writeLabel(dc,date,{48,133,575,159},smallFont,MUTED);
    glassPanel(dc,{620,87,790,170});
    glassPanel(dc,{806,87,976,170});
    writeLabel(dc,L"EVENTS",{638,95,775,118},smallFont,MUTED);
    writeLabel(dc,std::to_wstring(shownEvents),
        {638,117,775,161},numberFont,counterColor());
    writeLabel(dc,L"NOTIFICATIONS",{823,95,960,118},smallFont,MUTED);
    writeLabel(dc,std::to_wstring(shownNotifications),
        {823,117,960,161},numberFont,counterColor());

    glassPanel(dc,{26,190,372,666});
    glassPanel(dc,{388,190,976,476});
    glassPanel(dc,{388,491,976,666});

    writeLabel(dc,editingIndex>=0?L"Edit event":L"New event",{48,207,350,241},headingFont,TEXT);
    writeLabel(dc,L"Event title",{48,240,350,263},smallFont,MUTED);
    roundedCard(dc,{48,263,350,306},INPUT_COLOR,
        GetFocus()==titleInput?RGB(177,212,255):BORDER,12);
    writeLabel(dc,L"Date",{48,312,350,335},smallFont,MUTED);
    roundedCard(dc,{48,337,350,379},INPUT_COLOR,
        GetFocus()==dateInput?RGB(177,212,255):BORDER,12);
    writeLabel(dc,L"Priority",{48,389,350,412},smallFont,MUTED);
    writeLabel(dc,L"Reminder time (HH:MM, optional)",{48,459,350,483},smallFont,MUTED);
    roundedCard(dc,{48,483,350,523},INPUT_COLOR,
        GetFocus()==reminderInput?RGB(177,212,255):BORDER,12);
    drawClockIcon(dc,63,503);
    if(editingIndex<0)
        writeLabel(dc,L"Local reminders while app is open",{48,597,350,621},smallFont,MUTED);
    writeLabel(dc,persistenceEnabled?(lastSaveFailed?L"Unsaved changes":L"Saved on this computer"):L"Session only - saving unavailable",{48,626,350,649},smallFont,MUTED);

    writeLabel(dc,L"Your events",{406,203,558,237},headingFont,TEXT);
    roundedCard(dc,{565,203,770,233},INPUT_COLOR,
        GetFocus()==searchInput?RGB(177,212,255):BORDER,10);
    drawSearchIcon(dc,578,218);
    if (visibleEventIndexes.empty()) {
        if(manager.getEvents().empty())
            emptyState(dc,{406,257,954,370},L"No events yet",L"Create your first event.",false);
        else
            emptyState(dc,{406,257,954,370},L"No matching events",L"Try a different search.",false);
    } else {
        writeLabel(dc,L"Event",{416,234,692,254},smallFont,MUTED);
        writeLabel(dc,L"Date",{748,234,858,254},smallFont,MUTED);
        writeLabel(dc,L"Priority",{866,234,950,254},smallFont,MUTED);
    }
    writeLabel(dc,L"Send via",{406,389,698,412},smallFont,MUTED);

    writeLabel(dc,L"Notification history",{406,501,660,535},headingFont,TEXT);
    if (visibleHistoryIndexes.empty()) {
        if(manager.getHistory().empty())
            emptyState(dc,{406,540,954,650},L"No notifications yet",
                L"Sent notifications will appear here.",true);
        else
            emptyState(dc,{406,540,954,650},L"No matching notifications",
                L"Choose another notification type.",true);
    }

    writeLabel(dc,status,{28,670,970,695},smallFont,MUTED);
    drawToast(dc);
    // Պատրաստի պատկերը մի գործողությամբ ցուցադրում ենք միայն փոփոխված մասում։
    if(dc==buffer) {
        RECT r=ps.rcPaint;
        BitBlt(target,r.left,r.top,r.right-r.left,r.bottom-r.top,
            buffer,r.left,r.top,SRCCOPY);
        SelectObject(buffer,oldBitmap);
    }
    if(bitmap) DeleteObject(bitmap);
    if(buffer) DeleteDC(buffer);
    EndPaint(window,&ps);
}

// Ծանուցման ալիքի պարզ վեկտորային պատկերակ։
void drawChannelIcon(HDC dc, RECT r, NotificationChannel channel) {
    COLORREF accent=channel==NotificationChannel::Email?RGB(181,213,255):
        channel==NotificationChannel::SMS?RGB(154,232,215):
        channel==NotificationChannel::Reminder?RGB(255,218,155):RGB(218,198,255);
    roundedCard(dc,r,RGB(57,77,116),accent,10);
    if(channel==NotificationChannel::Reminder) {
        drawClockIcon(dc,(r.left+r.right)/2,(r.top+r.bottom)/2,accent);
        return;
    }
    int saved=beginIconDrawing(dc);
    int x=(r.left+r.right)/2, y=(r.top+r.bottom)/2;
    HPEN pen=CreatePen(PS_SOLID,1,accent);
    HGDIOBJ old=SelectObject(dc,pen);
    HGDIOBJ brush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
    if(channel==NotificationChannel::Email) {
        RoundRect(dc,x-9,y-6,x+10,y+7,3,3);
        MoveToEx(dc,x-8,y-5,nullptr);LineTo(dc,x,y+1);LineTo(dc,x+8,y-5);
    } else if(channel==NotificationChannel::SMS) {
        RoundRect(dc,x-9,y-7,x+10,y+5,5,5);
        MoveToEx(dc,x-5,y+5,nullptr);LineTo(dc,x-6,y+10);LineTo(dc,x,y+5);
        MoveToEx(dc,x-5,y-1,nullptr);LineTo(dc,x+6,y-1);
    } else {
        RoundRect(dc,x-8,y-7,x+9,y+7,4,4);
        MoveToEx(dc,x-4,y-3,nullptr);LineTo(dc,x+5,y-3);
        MoveToEx(dc,x-4,y+2,nullptr);LineTo(dc,x+3,y+2);
    }
    SelectObject(dc,brush);SelectObject(dc,old);DeleteObject(pen);
    RestoreDC(dc,saved);
}

// Ցանկերի տողերի ձևավորում՝ ընթեռնելի քարտեր և առաջնահերթության նշաններ։
void drawListRow(DRAWITEMSTRUCT* item) {
    HDC dc = item->hDC;
    RECT deviceRect = item->rcItem;
    RECT r = logicalRect(deviceRect);
    HBRUSH bg = CreateSolidBrush(INPUT_COLOR);
    FillRect(dc, &deviceRect, bg);
    DeleteObject(bg);
    if (item->itemID == static_cast<UINT>(-1)) return;
    bool selected = (item->itemState & ODS_SELECTED) != 0;
    RECT row = r;
    InflateRect(&row, -2, -2);
    roundedCard(dc,row,selected ? RGB(65,88,143) : RGB(44,61,96),
        selected ? RGB(173,199,255) : RGB(116,145,191),10);
    if (item->CtlID == ID_EVENTS && item->itemID < visibleEventIndexes.size() &&
        visibleEventIndexes[item->itemID]<manager.getEvents().size()) {
        const Event& e=manager.getEvents()[visibleEventIndexes[item->itemID]];
        writeLabel(dc,e.getTitle(),{r.left+10,r.top,r.right-212,r.bottom},font,TEXT);
        if(e.hasReminder()) {
            writeLabel(dc,e.getDate(),{r.right-206,r.top+1,r.right-94,r.top+19},smallFont,MUTED);
            writeLabel(dc,e.getReminderTime()+(e.isReminderSent()?L"  sent":L"  set"),
                {r.right-206,r.top+19,r.right-94,r.bottom-1},smallFont,
                e.isReminderSent()?RGB(158,235,204):RGB(255,218,155));
        } else {
            writeLabel(dc,e.getDate(),{r.right-206,r.top,r.right-94,r.bottom},smallFont,MUTED);
        }
        RECT badge{r.right-86,r.top+6,r.right-8,r.bottom-6};
        COLORREF c = e.getPriority()==Priority::High ? RGB(105,53,75) :
            e.getPriority()==Priority::Medium ? RGB(93,71,44) : RGB(32,82,76);
        roundedCard(dc,badge,c,c,9);
        writeLabel(dc,priorityText(e.getPriority()),badge,smallFont,
            e.getPriority()==Priority::High ? RGB(255,181,198) :
            e.getPriority()==Priority::Medium ? RGB(255,221,161) : RGB(153,235,206),DT_CENTER);
    } else if (item->CtlID == ID_HISTORY && item->itemID < visibleHistoryIndexes.size() &&
        visibleHistoryIndexes[item->itemID]<manager.getHistory().size()) {
        const NotificationRecord& record=manager.getHistory()[visibleHistoryIndexes[item->itemID]];
        drawChannelIcon(dc,{r.left+9,r.top+9,r.left+39,r.top+39},record.channel);
        writeLabel(dc,record.message,{r.left+48,r.top+3,r.right-10,r.top+26},font,TEXT);
        writeLabel(dc,record.sentAt,{r.left+48,r.top+25,r.right-10,r.bottom-3},smallFont,MUTED);
    }
}

void drawCalendarIcon(HDC dc, RECT r, COLORREF color = RGB(221,235,255)) {
    int iconState=beginIconDrawing(dc);
    int x = r.left + (r.right-r.left)/2 - 10;
    int y = r.top + (r.bottom-r.top)/2 - 9;
    HPEN pen = CreatePen(PS_SOLID, 2, color);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(HOLLOW_BRUSH));
    RoundRect(dc, x,y+3,x+20,y+19,4,4);
    MoveToEx(dc,x,y+8,nullptr); LineTo(dc,x+20,y+8);
    MoveToEx(dc,x+5,y,nullptr); LineTo(dc,x+5,y+6);
    MoveToEx(dc,x+15,y,nullptr); LineTo(dc,x+15,y+6);
    HBRUSH dots = CreateSolidBrush(color);
    SelectObject(dc,dots);
    for (int i=0;i<3;++i)
        Ellipse(dc,x+3+i*6,y+11,x+6+i*6,y+14);
    SelectObject(dc,oldBrush);
    SelectObject(dc,oldPen);
    DeleteObject(dots);
    DeleteObject(pen);
    RestoreDC(dc,iconState);
}
// Կոճակների համար գունային անցում՝ իսկական gradient, առանց GDI+:
void gradientButton(HDC dc, RECT r, COLORREF left, COLORREF right) {
    r=pixels(r);
    int saved = SaveDC(dc);
    HRGN region = CreateRoundRectRgn(r.left,r.top,r.right,r.bottom,px(14),px(14));
    if (region) {
        ExtSelectClipRgn(dc,region,RGN_AND);
        DeleteObject(region);
    }
    TRIVERTEX vertices[2]{};
    vertices[0].x=r.left; vertices[0].y=r.top;
    vertices[0].Red=GetRValue(left)<<8; vertices[0].Green=GetGValue(left)<<8;
    vertices[0].Blue=GetBValue(left)<<8;
    vertices[1].x=r.right; vertices[1].y=r.bottom;
    vertices[1].Red=GetRValue(right)<<8; vertices[1].Green=GetGValue(right)<<8;
    vertices[1].Blue=GetBValue(right)<<8;
    GRADIENT_RECT gradient{0,1};
    GradientFill(dc,vertices,2,&gradient,1,GRADIENT_FILL_RECT_H);

    // Շարունակական gradient՝ առանց լղոզված փայլի շերտի։
    RestoreDC(dc,saved);
    HPEN rim=CreatePen(PS_SOLID,1,RGB(148,181,250));
    HGDIOBJ oldPen=SelectObject(dc,rim);
    HGDIOBJ oldBrush=SelectObject(dc,GetStockObject(HOLLOW_BRUSH));
    RoundRect(dc,r.left,r.top,r.right,r.bottom,px(14),px(14));
    SelectObject(dc,oldBrush);
    SelectObject(dc,oldPen);
    DeleteObject(rim);
}
void redrawChoices(HWND window, int firstId, int lastId) {
    for (int id=firstId;id<=lastId;++id)
        InvalidateRect(GetDlgItem(window,id),nullptr,TRUE);
}
void drawButton(DRAWITEMSTRUCT* item) {
    HDC dc=item->hDC;
    RECT deviceRect=item->rcItem;
    RECT r=logicalRect(deviceRect);
    int id=static_cast<int>(item->CtlID);
    bool pressed=(item->itemState & ODS_SELECTED)!=0;
    double hover=getHover(item->hwndItem);
    // Կալենդարի պատկերակը դաշտի ներսում է՝ առանց առանձին շրջանակի։
    if (id==ID_CALENDAR) {
        HBRUSH field=CreateSolidBrush(INPUT_COLOR);
        FillRect(dc,&deviceRect,field);
        DeleteObject(field);
        drawCalendarIcon(dc,r,tint(RGB(221,235,255),WHITE_TEXT,hover*.90));
        return;
    }
    HBRUSH bg=CreateSolidBrush(id==ID_MINIMIZE||id==ID_CLOSE?BG:CARD);
    FillRect(dc,&deviceRect,bg); DeleteObject(bg);
    if (id==ID_MINIMIZE || id==ID_CLOSE) {
        COLORREF base=pressed?RGB(57,81,125):RGB(48,65,103);
        COLORREF hoverColor=id==ID_CLOSE?RGB(157,54,79):RGB(74,100,161);
        roundedCard(dc,r,tint(base,hoverColor,hover),tint(BORDER,RGB(176,205,255),hover*.7),10);
        int iconState=beginIconDrawing(dc);
        int x=(r.left+r.right)/2, y=(r.top+r.bottom)/2;
        HPEN p=CreatePen(PS_SOLID,2,TEXT);
        HGDIOBJ old=SelectObject(dc,p);
        if(id==ID_MINIMIZE) {
            MoveToEx(dc,x-6,y+2,nullptr); LineTo(dc,x+6,y+2);
        } else {
            MoveToEx(dc,x-5,y-5,nullptr); LineTo(dc,x+6,y+6);
            MoveToEx(dc,x+5,y-5,nullptr); LineTo(dc,x-6,y+6);
        }
        SelectObject(dc,old); DeleteObject(p);
        RestoreDC(dc,iconState);
        return;
    }
    if((item->itemState&ODS_DISABLED)!=0) {
        roundedCard(dc,r,RGB(39,54,82),RGB(75,95,128),10);
        wchar_t label[48]{}; GetWindowTextW(item->hwndItem,label,48);
        writeLabel(dc,label,r,smallFont,RGB(155,170,194),DT_CENTER);
        return;
    }
    if(id==ID_HISTORY_FILTER) {
        COLORREF fill=historyFilter<0?RGB(45,65,105):RGB(71,87,163);
        roundedCard(dc,r,tint(fill,RGB(98,129,191),hover*.65),BORDER,10);
        writeLabel(dc,historyFilterLabel(),{r.left+9,r.top,r.right-24,r.bottom},smallFont,TEXT);
        int saved=beginIconDrawing(dc);
        HPEN pen=CreatePen(PS_SOLID,2,TEXT);
        HGDIOBJ old=SelectObject(dc,pen);
        int x=r.right-13,y=(r.top+r.bottom)/2;
        MoveToEx(dc,x-4,y-2,nullptr);LineTo(dc,x,y+2);LineTo(dc,x+4,y-2);
        SelectObject(dc,old);DeleteObject(pen);RestoreDC(dc,saved);
        return;
    }
    if(id==ID_EDIT || id==ID_DELETE || id==ID_CANCEL || id==ID_HISTORY_CLEAR) {
        bool destructive=id==ID_DELETE || id==ID_HISTORY_CLEAR;
        COLORREF fill=destructive?RGB(96,51,73):RGB(45,65,105);
        COLORREF edge=destructive?RGB(233,147,169):BORDER;
        roundedCard(dc,r,tint(fill,destructive?RGB(157,67,89):RGB(98,129,191),hover*.65),edge,10);
        wchar_t label[48]{}; GetWindowTextW(item->hwndItem,label,48);
        writeLabel(dc,label,r,smallFont,TEXT,DT_CENTER);
        return;
    }
    if (id==ID_ADD || id==ID_SEND) {
        COLORREF left=pressed?RGB(67,61,163):RGB(81,71,200);
        COLORREF right=pressed?RGB(27,77,139):RGB(29,96,161);
        gradientButton(dc,r,tint(left,RGB(137,129,244),hover*.37),
            tint(right,RGB(74,156,220),hover*.40));
        writeLabel(dc,id==ID_ADD?(editingIndex>=0?L"Save changes":L"+  Create event"):L"Send notification",r,font,WHITE_TEXT,DT_CENTER);
    } else {
        bool isPriority=id>=ID_LOW && id<=ID_HIGH;
        int choice=isPriority?id-ID_LOW:id-ID_EMAIL;
        bool active=isPriority?choice==priorityChoice:choice==channelChoice;
        COLORREF fill=active?RGB(71,87,163):CHIP;
        COLORREF border=active?RGB(155,176,255):BORDER;
        COLORREF base=pressed?RGB(79,96,159):fill;
        roundedCard(dc,r,tint(base,RGB(110,142,210),hover*.40),
            tint(border,RGB(174,203,255),hover*.75),12);
        wchar_t label[48]{};
        GetWindowTextW(item->hwndItem,label,48);
        writeLabel(dc,label,r,font,active?WHITE_TEXT:tint(MUTED,WHITE_TEXT,hover*.8),DT_CENTER);
    }
    if(item->itemState&ODS_FOCUS) {
        RECT focus=r; InflateRect(&focus,-5,-5); focus=pixels(focus); DrawFocusRect(dc,&focus);
    }
}
// Win32-ի հաղորդագրությունների մշակումը. Կոճակների սեղմումը WM_COMMAND է:
LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wp, LPARAM lp) {
    switch (message) {
    case WM_CREATE:
        createUI(window);
        return 0;
    case WM_TIMER:
        if(wp==REMINDER_TIMER) {checkReminderTimer(window);return 0;}
        if(wp==UI_TIMER) {tickAnimations(window);return 0;}
        if(wp==TOAST_TIMER) {
            KillTimer(window,TOAST_TIMER);
            toastStart=0;
            RECT header=pixels({495,8,900,78});
            InvalidateRect(window,&header,FALSE);
            return 0;
        }
        break;
    case WM_COMMAND:
        if(LOWORD(wp)==ID_SEARCH && HIWORD(wp)==EN_CHANGE && eventList && searchInput) {
            refreshEvents(window,selectedEvent());
            return 0;
        }
        if(LOWORD(wp)==ID_EVENTS && HIWORD(wp)==LBN_SELCHANGE) {
            updateActions(window);return 0;
        }
        if(LOWORD(wp)==ID_EVENTS && HIWORD(wp)==LBN_DBLCLK) {
            editEvent(window);return 0;
        }
        if ((LOWORD(wp)==ID_TITLE || LOWORD(wp)==ID_DATE ||
             LOWORD(wp)==ID_REMINDER || LOWORD(wp)==ID_SEARCH) &&
            (HIWORD(wp)==EN_SETFOCUS || HIWORD(wp)==EN_KILLFOCUS)) {
            RECT fields=LOWORD(wp)==ID_SEARCH?pixels({564,202,771,234}):
                pixels({47,262,352,525});
            InvalidateRect(window,&fields,FALSE);
        }
        if (HIWORD(wp) == BN_CLICKED) {
            if (LOWORD(wp) == ID_ADD) createEvent(window);
            if (LOWORD(wp) == ID_SEND) sendNotification(window);
            if (LOWORD(wp) == ID_CALENDAR) toggleCalendar();
            if (LOWORD(wp) == ID_EDIT) editEvent(window);
            if (LOWORD(wp) == ID_DELETE) deleteEvent(window);
            if (LOWORD(wp) == ID_HISTORY_FILTER) chooseHistoryFilter(window);
            if (LOWORD(wp) == ID_HISTORY_CLEAR) clearAllHistory(window);
            if (LOWORD(wp) == ID_CANCEL) {
                resetEdit(window,true);
                status=L"Editing cancelled.";
            }
            int id=LOWORD(wp);
            if (id>=ID_LOW && id<=ID_HIGH) {
                priorityChoice=id-ID_LOW;
                redrawChoices(window,ID_LOW,ID_HIGH);
            } else if (id>=ID_EMAIL && id<=ID_SYSTEM) {
                channelChoice=id-ID_EMAIL;
                redrawChoices(window,ID_EMAIL,ID_SYSTEM);
            } else if (id==ID_MINIMIZE) {
                ShowWindow(window,SW_MINIMIZE);
            } else if (id==ID_CLOSE) {
                DestroyWindow(window);
            }
        }
        return 0;
    case WM_MEASUREITEM: {
        auto* measure = reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
        if (measure->CtlType == ODT_LISTBOX) {
            measure->itemHeight = px(measure->CtlID==ID_HISTORY?48:38);
            return TRUE;
        }
        break;
    }
    case WM_PAINT:
        paintUI(window);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
        HDC dc = reinterpret_cast<HDC>(wp);
        SetTextColor(dc, TEXT);
        SetBkColor(dc, INPUT_COLOR);
        return reinterpret_cast<LRESULT>(inputBrush);
    }
    case WM_DRAWITEM: {
        auto* item=reinterpret_cast<DRAWITEMSTRUCT*>(lp);
        if (item->CtlType==ODT_LISTBOX) { drawListRow(item); return TRUE; }
        if (item->CtlType==ODT_BUTTON) { drawButton(item); return TRUE; }
        break;
    }
    case WM_NCHITTEST: {
        LRESULT hit=DefWindowProcW(window,message,wp,lp);
        POINT pt{static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};
        ScreenToClient(window,&pt);
        // Պատուհանը տեղափոխվում է վերնամասից բռնելով:
        if(hit==HTCLIENT && pt.y>=0 && pt.y<px(78) && pt.x<px(890)) return HTCAPTION;
        return hit;
    }
    case WM_DESTROY:
        KillTimer(window,UI_TIMER);
        KillTimer(window,TOAST_TIMER);
        KillTimer(window,REMINDER_TIMER);
        if(calendar && IsWindow(calendar)) DestroyWindow(calendar);
        DeleteObject(font);
        DeleteObject(smallFont);
        DeleteObject(headingFont);
        DeleteObject(titleFont);
        DeleteObject(numberFont);
        DeleteObject(inputBrush);
        if (glassBackground) DeleteObject(glassBackground);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wp, lp);
}

// Windows գրաֆիկական ծրագրի մեկնարկային ֆունկցիան:
int runEventHub(HINSTANCE instance, int show) {
    // Համակարգի մասշտաբավորումը հայտարարվում է մինչև որևէ պատուհան ստեղծելը։
    // 125% կամ 150% դեպքում Windows-ը այլևս չի ձգում պատրաստի bitmap-ը։
    SetProcessDPIAware();
    // Եթե manifest-ը արդեն սահմանել է ուրիշ DPI ռեժիմ՝ այս thread-ը դարձնում ենք
    // system-DPI-aware (Windows 10/11)։ Հին Windows-ում մնում է վերևի մեթոդը։
    using DpiContextFunction=HANDLE (WINAPI*)(HANDLE);
    auto setThreadContext=reinterpret_cast<DpiContextFunction>(
        GetProcAddress(GetModuleHandleW(L"user32.dll"),"SetThreadDpiAwarenessContext"));
    if(setThreadContext) setThreadContext(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-2)));
    HDC screen=GetDC(nullptr);
    if(screen) {
        int dpi=GetDeviceCaps(screen,LOGPIXELSX);
        if(dpi>0) uiDpi=dpi;
        ReleaseDC(nullptr,screen);
    }
    appInstance = instance;
    const wchar_t* className = L"EventHubWindow";

    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.lpszClassName = className;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    if (!RegisterClassW(&wc)) return 1;
    WNDCLASSW calendarClass{};
    calendarClass.lpfnWndProc=calendarProc;
    calendarClass.hInstance=instance;
    calendarClass.lpszClassName=L"EventHubCalendar";
    calendarClass.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    if(!RegisterClassW(&calendarClass)) return 1;

    DWORD style = WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    RECT size{0, 0, px(1000), px(700)};
    AdjustWindowRect(&size, style, FALSE);
    int w = size.right - size.left;
    int h = size.bottom - size.top;

    HWND window = CreateWindowExW(WS_EX_APPWINDOW, className, L"EventHub", style,
        (GetSystemMetrics(SM_CXSCREEN) - w) / 2,
        (GetSystemMetrics(SM_CYSCREEN) - h) / 2,
        w, h, nullptr, nullptr, instance, nullptr);

    if (!window) return 1;
    HRGN shape=CreateRoundRectRgn(0,0,w+1,h+1,px(24),px(24));
    if (shape && !SetWindowRgn(window,shape,TRUE)) DeleteObject(shape);
    ShowWindow(window, show);
    UpdateWindow(window);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(window, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return static_cast<int>(msg.wParam);
}
