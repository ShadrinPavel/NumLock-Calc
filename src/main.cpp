/*
 * NumLock Calculator
 * Версия программы: 1.3.7
 * Создал программу: Павел Шадрин (pavel.shadrin@gmail.com), ООО "Азбука" (azbuka24.ru)
 * Программа бесплатна, на правах "Как есть"
 */

#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <windowsx.h>
#include <richedit.h>
#include <gdiplus.h>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <locale.h>
#include <commctrl.h>
#include <fstream>
#include <shellapi.h>
#include <shobjidl.h>
#include <objbase.h>
#include <propsys.h>
#include <propkey.h>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define APP_VERSION "1.3.7"

HWND g_hwnd = NULL;
bool g_isVisible = false;
HHOOK g_hHook = NULL;
HWND hToolTip = NULL;
TOOLINFOW tiLogo = { 0 }, tiReset = { 0 }, tiClose = { 0 };

bool g_isResultDisplayed = false;
std::vector<std::string> g_historyData;

#define ID_DISPLAY 100
#define ID_HISTORY 101
#define ID_BTN_BASE 200
#define ID_BTN_EQ 219
#define ID_BTN_CLOSE 300
#define ID_BTN_RESET 301
#define ID_BTN_COPY 302
#define ID_TRAY_EXIT 303
#define ID_BTN_DONATE 304
#define WM_APP_TOGGLE_VISIBILITY (WM_APP + 1)
#define WM_APP_TRAYMSG (WM_APP + 2)

NOTIFYICONDATAW nid = { 0 }; 

const float BASE_W = 375.0f;
const float BASE_H = 780.0f;
const float ASPECT_RATIO = BASE_W / BASE_H;

int currentW = 250;
int currentH = 520;
int defaultX = 0;
int defaultY = 0;

RECT rcLogoHit;
RECT rcResetHit;
RECT rcCloseHit;

const COLORREF COL_BORDER = RGB(128, 128, 128); 
const COLORREF COL_BG = RGB(0, 0, 0);           
const COLORREF COL_TITLE_BG = RGB(128, 128, 128); 
const COLORREF COL_CLOSE_BG = RGB(51, 51, 51);  
const COLORREF COL_HISTORY = RGB(51, 51, 51);   
const COLORREF COL_DISPLAY = RGB(77, 77, 77);   
const COLORREF COL_BTN_NUM = RGB(77, 77, 77);   
const COLORREF COL_BTN_OP = RGB(51, 51, 51);    
const COLORREF COL_BTN_EQ = RGB(236, 105, 31);  
const COLORREF COL_TEXT_WHITE = RGB(255, 255, 255);
const COLORREF COL_TEXT_ORANGE = RGB(236, 105, 31);
const COLORREF COL_TEXT_HIST_OLD = RGB(128, 128, 128); 
const COLORREF COL_TEXT_HIST_LINE = RGB(0, 0, 0); 

HBRUSH hbrDisplay;
HFONT hFontBtn, hFontBtnLarge, hFontDisplay, hFontCopy, hFontTitle, hFontBtnEq;

float animProgress[24] = {0}; 
int hoverState = 0; 

struct CalcButton {
    std::string label;
    COLORREF bg;
    COLORREF fg;
    HWND hwnd;
    float rx, ry, rw, rh; 
};

std::vector<CalcButton> buttons = {
    {"%", COL_BTN_OP, COL_TEXT_WHITE, NULL, 17.5f/BASE_W, 331.0f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"CE", COL_BTN_OP, COL_TEXT_WHITE, NULL, 104.8f/BASE_W, 331.0f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"C", COL_BTN_OP, COL_TEXT_WHITE, NULL, 191.7f/BASE_W, 331.0f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"/", COL_BTN_OP, COL_TEXT_WHITE, NULL, 278.6f/BASE_W, 331.0f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H},
    {"7", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 17.5f/BASE_W, 408.8f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"8", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 104.8f/BASE_W, 408.8f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"9", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 191.7f/BASE_W, 408.8f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"*", COL_BTN_OP, COL_TEXT_WHITE, NULL, 278.6f/BASE_W, 408.8f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H},
    {"4", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 17.5f/BASE_W, 486.6f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"5", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 104.8f/BASE_W, 486.6f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"6", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 191.7f/BASE_W, 486.6f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"-", COL_BTN_OP, COL_TEXT_WHITE, NULL, 278.6f/BASE_W, 486.6f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H},
    {"1", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 17.5f/BASE_W, 564.4f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"2", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 104.8f/BASE_W, 564.4f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"3", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 191.7f/BASE_W, 564.4f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"+", COL_BTN_OP, COL_TEXT_WHITE, NULL, 278.6f/BASE_W, 564.4f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H},
    {"0", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 17.5f/BASE_W, 642.2f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"00", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 104.8f/BASE_W, 642.2f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {".", COL_BTN_NUM, COL_TEXT_WHITE, NULL, 191.7f/BASE_W, 642.2f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}, 
    {"=", COL_BTN_EQ, COL_TEXT_WHITE, NULL, 278.6f/BASE_W, 642.2f/BASE_H, 77.4f/BASE_W, 67.8f/BASE_H}
};

CalcButton btnCopy = {"СКОПИРОВАТЬ", COL_BTN_OP, COL_TEXT_WHITE, NULL, 190.9f/BASE_W, 718.5f/BASE_H, 165.0f/BASE_W, 41.3f/BASE_H}; 
CalcButton btnDonate = {"ПОДДЕРЖАТЬ", COL_BTN_OP, COL_TEXT_ORANGE, NULL, 17.9f/BASE_W, 718.5f/BASE_H, 165.0f/BASE_W, 41.3f/BASE_H}; 
HWND hDisplay, hHistory;

WNDPROC oldEditProc;
WNDPROC oldHistoryProc;

std::string GetConfigPath() {
    char path[MAX_PATH];
    GetModuleFileNameA(NULL, path, MAX_PATH);
    std::string strPath(path);
    size_t pos = strPath.find_last_of("\\/");
    if (pos != std::string::npos) return strPath.substr(0, pos) + "\\config.txt";
    return "config.txt";
}

void SaveState() {
    std::ofstream out(GetConfigPath());
    if (out.is_open()) {
        RECT rc; 
        GetWindowRect(g_hwnd, &rc);
        out << rc.left << " " << rc.top << " " << currentW << " " << currentH << "\n";
        for (const auto& h : g_historyData) out << h << "\n";
        out.close();
    }
}

void LoadState(int& x, int& y, int& w, int& h) {
    std::ifstream in(GetConfigPath());
    if (in.is_open()) {
        if (in >> x >> y >> w >> h) {
            std::string line;
            std::getline(in, line); 
            g_historyData.clear();
            while (std::getline(in, line)) {
                if (!line.empty()) g_historyData.push_back(line);
            }
        }
        in.close();
    }
}

void CreateJumpList() {
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (SUCCEEDED(hr)) {
        ICustomDestinationList *pcdl;
        hr = CoCreateInstance(CLSID_DestinationList, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pcdl));
        if (SUCCEEDED(hr)) {
            UINT cMinSlots;
            IObjectArray *poaRemoved;
            hr = pcdl->BeginList(&cMinSlots, IID_PPV_ARGS(&poaRemoved));
            if (SUCCEEDED(hr)) {
                IObjectCollection *poc;
                hr = CoCreateInstance(CLSID_EnumerableObjectCollection, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&poc));
                if (SUCCEEDED(hr)) {
                    IShellLinkW *psl;
                    hr = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&psl));
                    if (SUCCEEDED(hr)) {
                        wchar_t exePath[MAX_PATH];
                        GetModuleFileNameW(NULL, exePath, MAX_PATH);
                        psl->SetPath(exePath);
                        psl->SetArguments(L"-reset");
                        psl->SetDescription(L"Восстановить начальный вид калькулятора");
                        
                        IPropertyStore *pps;
                        hr = psl->QueryInterface(IID_PPV_ARGS(&pps));
                        if (SUCCEEDED(hr)) {
                            PROPVARIANT pv;
                            PropVariantInit(&pv);
                            pv.vt = VT_LPWSTR;
                            const wchar_t* title = L"Восстановить вид Калькулятора";
                            pv.pwszVal = (LPWSTR)CoTaskMemAlloc((wcslen(title) + 1) * sizeof(wchar_t));
                            wcscpy_s(pv.pwszVal, wcslen(title) + 1, title);
                            
                            pps->SetValue(PKEY_Title, pv);
                            pps->Commit();
                            PropVariantClear(&pv);
                            pps->Release();
                        }
                        poc->AddObject(psl);
                        psl->Release();
                    }
                    IObjectArray *poa;
                    hr = poc->QueryInterface(IID_PPV_ARGS(&poa));
                    if (SUCCEEDED(hr)) {
                        pcdl->AddUserTasks(poa);
                        poa->Release();
                    }
                    poc->Release();
                }
                pcdl->CommitList();
                poaRemoved->Release();
            }
            pcdl->Release();
        }
        CoUninitialize();
    }
}

COLORREF BlendColor(COLORREF base, float progress) {
    COLORREF target = RGB(GetRValue(base) * 0.5f, GetGValue(base) * 0.5f, GetBValue(base) * 0.5f);
    return RGB(
        (BYTE)(GetRValue(base) + progress * (GetRValue(target) - GetRValue(base))),
        (BYTE)(GetGValue(base) + progress * (GetGValue(target) - GetGValue(base))),
        (BYTE)(GetBValue(base) + progress * (GetBValue(target) - GetBValue(base)))
    );
}

#ifndef LLKHF_LOWER_IL_INJECTED
#define LLKHF_LOWER_IL_INJECTED 0x00000002
#endif

bool IsVirtualBoxForeground() {
    HWND hFg = GetForegroundWindow();
    if (!hFg) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(hFg, &pid);
    if (pid == 0) return false;
    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!hProc) return false;
    wchar_t exePath[MAX_PATH] = { 0 };
    DWORD size = MAX_PATH;
    bool isVBox = false;
    if (QueryFullProcessImageNameW(hProc, 0, exePath, &size)) {
        const wchar_t* fileName = wcsrchr(exePath, L'\\');
        fileName = fileName ? (fileName + 1) : exePath;
        if (_wcsicmp(fileName, L"VirtualBoxVM.exe") == 0 ||
            _wcsicmp(fileName, L"VirtualBox.exe") == 0) {
            isVBox = true;
        }
    }
    CloseHandle(hProc);
    return isVBox;
}

void EnsureNumLockOn(bool forceImmediate = false) {
    if ((GetKeyState(VK_NUMLOCK) & 1) != 0) return;
    if (IsVirtualBoxForeground()) return;

    static ULONGLONG s_lastToggleTick = 0;
    ULONGLONG now = GetTickCount64();
    if (!forceImmediate && (now - s_lastToggleTick) < 400) return;
    s_lastToggleTick = now;

    INPUT inputs[2] = { 0 };
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = VK_NUMLOCK;
    inputs[0].ki.wScan = 0x45;
    inputs[0].ki.dwFlags = KEYEVENTF_EXTENDEDKEY;

    inputs[1].type = INPUT_KEYBOARD;
    inputs[1].ki.wVk = VK_NUMLOCK;
    inputs[1].ki.wScan = 0x45;
    inputs[1].ki.dwFlags = KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP;

    SendInput(2, inputs, sizeof(INPUT));
}

WORD MapNumpadNavToDigit(DWORD vkCode, WORD& outScan) {
    switch (vkCode) {
        case VK_INSERT: outScan = 0x52; return VK_NUMPAD0;
        case VK_END:    outScan = 0x4F; return VK_NUMPAD1;
        case VK_DOWN:   outScan = 0x50; return VK_NUMPAD2;
        case VK_NEXT:   outScan = 0x51; return VK_NUMPAD3;
        case VK_LEFT:   outScan = 0x4B; return VK_NUMPAD4;
        case VK_CLEAR:  outScan = 0x4C; return VK_NUMPAD5;
        case VK_RIGHT:  outScan = 0x4D; return VK_NUMPAD6;
        case VK_HOME:   outScan = 0x47; return VK_NUMPAD7;
        case VK_UP:     outScan = 0x48; return VK_NUMPAD8;
        case VK_PRIOR:  outScan = 0x49; return VK_NUMPAD9;
        case VK_DELETE: outScan = 0x53; return VK_DECIMAL;
        default:        outScan = 0;    return 0;
    }
}

LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        KBDLLHOOKSTRUCT* p = (KBDLLHOOKSTRUCT*)lParam;
        if ((p->flags & (LLKHF_INJECTED | LLKHF_LOWER_IL_INJECTED)) != 0) {
            return CallNextHookEx(g_hHook, nCode, wParam, lParam);
        }
        if (p->vkCode == VK_NUMLOCK) {
            if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
                PostMessage(g_hwnd, WM_APP_TOGGLE_VISIBILITY, 0, 0);
                return 1; 
            }
            if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) return 1;
        }
        if ((p->flags & LLKHF_EXTENDED) == 0) {
            WORD numScan = 0;
            WORD numVk = MapNumpadNavToDigit(p->vkCode, numScan);
            if (numVk != 0) {
                bool isKeyUp = (wParam == WM_KEYUP || wParam == WM_SYSKEYUP);
                if (!isKeyUp) {
                    EnsureNumLockOn(false);
                }
                INPUT in = { 0 };
                in.type = INPUT_KEYBOARD;
                in.ki.wVk = numVk;
                in.ki.wScan = numScan;
                in.ki.dwFlags = isKeyUp ? KEYEVENTF_KEYUP : 0;
                SendInput(1, &in, sizeof(INPUT));
                return 1;
            }
        }
    }
    return CallNextHookEx(g_hHook, nCode, wParam, lParam);
}

double Eval(const char*& s);
double Factor(const char*& s) {
    while (*s == ' ') s++;
    double val = 0;
    if (*s == '(') {
        s++; val = Eval(s); if (*s == ')') s++;
    } else {
        char* end;
        val = strtod(s, &end);
        s = end;
        if (*s == '%') { val *= 0.01; s++; }
    }
    while (*s == ' ') s++;
    return val;
}
double Term(const char*& s) {
    double val = Factor(s);
    while (*s == '*' || *s == '/') {
        char op = *s++;
        double next = Factor(s);
        if (op == '*') val *= next; 
        else if (next != 0.0) val /= next; 
        else val = 0.0;
    }
    return val;
}
double Eval(const char*& s) {
    double val = Term(s);
    while (*s == '+' || *s == '-') {
        char op = *s++;
        double next = Term(s);
        if (op == '+') val += next; else val -= next;
    }
    return val;
}

void CopyToClipboard(const std::string& text) {
    if (OpenClipboard(g_hwnd)) {
        EmptyClipboard();
        HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, text.size() + 1);
        if (hg) {
            memcpy(GlobalLock(hg), text.c_str(), text.size() + 1);
            GlobalUnlock(hg);
            SetClipboardData(CF_TEXT, hg);
        }
        CloseClipboard();
    }
}

void AlignHistoryBottom() {
    if (!hHistory) return;
    SendMessage(hHistory, WM_SETREDRAW, FALSE, 0);

    float scaleW = currentW / BASE_W;
    float scaleH = currentH / BASE_H;

    int maxH = (int)(213.8f * scaleH);
    int topOffset = (int)(50.5f * scaleH); 
    int histW = (int)(338.0f * scaleW);
    int histLeft = (int)(17.9f * scaleW);
    
    MoveWindow(hHistory, histLeft, topOffset, histW, maxH, TRUE);

    RECT rcClient;
    GetClientRect(hHistory, &rcClient);
    RECT rcFormat = rcClient;
    rcFormat.left += 6;
    rcFormat.right -= 6;
    rcFormat.top = 0;
    rcFormat.bottom = 10000;
    SendMessage(hHistory, EM_SETRECT, 0, (LPARAM)&rcFormat);
    
    int len = GetWindowTextLength(hHistory);
    if (len == 0) {
        MoveWindow(hHistory, histLeft, topOffset + maxH, histW, 0, TRUE); 
    } else {
        SendMessage(hHistory, WM_VSCROLL, SB_TOP, 0);
        POINT pt = {0};
        SendMessage(hHistory, EM_POSFROMCHAR, (WPARAM)&pt, len - 1);
        int yPos = pt.y;
        if (yPos <= 0) {
            LRESULT res = SendMessage(hHistory, EM_POSFROMCHAR, len - 1, 0);
            yPos = (short)HIWORD(res);
        }
        
        int textHeight = yPos + (int)(28.0f * scaleH); 
        int targetH = textHeight + (int)(5.0f * scaleH);

        if (targetH > 0 && targetH < maxH) {
            MoveWindow(hHistory, histLeft, topOffset + maxH - targetH, histW, targetH, TRUE);
        } else {
            MoveWindow(hHistory, histLeft, topOffset, histW, maxH, TRUE);
        }
        
        GetClientRect(hHistory, &rcClient);
        rcFormat = rcClient;
        rcFormat.left += 6;
        rcFormat.right -= 6;
        SendMessage(hHistory, EM_SETRECT, 0, (LPARAM)&rcFormat);
        SendMessage(hHistory, WM_VSCROLL, SB_BOTTOM, 0);
    }
    SendMessage(hHistory, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hHistory, NULL, TRUE);

    RECT rcHistBg = {histLeft, topOffset, histLeft + histW, topOffset + maxH};
    InvalidateRect(GetParent(hHistory), &rcHistBg, TRUE);
}

void RenderHistory() {
    SetWindowTextA(hHistory, ""); 

    PARAFORMAT2 pf2;
    ZeroMemory(&pf2, sizeof(pf2));
    pf2.cbSize = sizeof(pf2);
    pf2.dwMask = PFM_LINESPACING;
    pf2.bLineSpacingRule = 5; 
    pf2.dyLineSpacing = 16; 
    SendMessage(hHistory, EM_SETPARAFORMAT, 0, (LPARAM)&pf2);

    CHARFORMAT2A cf;
    ZeroMemory(&cf, sizeof(cf));
    cf.cbSize = sizeof(cf);
    cf.dwMask = CFM_COLOR | CFM_SIZE | CFM_BOLD | CFM_FACE;
    strcpy_s(cf.szFaceName, "Calibri"); 

    float scale = currentH / BASE_H;

    for (size_t i = 0; i < g_historyData.size(); i++) {
        cf.dwEffects = 0; 
        cf.yHeight = (int)(336 * scale); 
        if (i == g_historyData.size() - 1) {
            cf.crTextColor = COL_TEXT_WHITE;
            cf.dwEffects = CFE_BOLD;
            cf.yHeight = (int)(432 * scale); 
        } else {
            cf.crTextColor = COL_TEXT_HIST_OLD;
        }
        SendMessage(hHistory, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
        SendMessageA(hHistory, EM_REPLACESEL, FALSE, (LPARAM)g_historyData[i].c_str());

        if (i < g_historyData.size() - 1) {
            SendMessageA(hHistory, EM_REPLACESEL, FALSE, (LPARAM)"\n");
            cf.crTextColor = COL_TEXT_HIST_LINE; 
            cf.dwEffects = 0;
            cf.yHeight = (int)(150 * scale); 
            SendMessage(hHistory, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
            SendMessageA(hHistory, EM_REPLACESEL, FALSE, (LPARAM)"----------------------\n");
        }
    }
    AlignHistoryBottom();
}

void ProcessCalculation() {
    char buf[512];
    GetWindowTextA(hDisplay, buf, 512);
    std::string current(buf);

    if (!current.empty() && current != "Error") {
        std::string cleanExpr = current;
        for (char& c : cleanExpr) if (c == ',') c = '.';
        
        const char* ptr = cleanExpr.c_str();
        double res = Eval(ptr);
        
        if (isinf(res) || isnan(res)) {
            SetWindowTextA(hDisplay, "Error");
            return;
        }

        char resStr[64];
        snprintf(resStr, sizeof(resStr), "%.3f", res); 
        
        std::string sRes(resStr);
        if (sRes.find('.') != std::string::npos) {
            sRes.erase(sRes.find_last_not_of('0') + 1, std::string::npos);
            if (sRes.back() == '.') sRes.pop_back();
        }

        g_historyData.push_back(current + " = " + sRes);
        if (g_historyData.size() > 20) g_historyData.erase(g_historyData.begin()); 
        
        RenderHistory();
        SetWindowTextA(hDisplay, sRes.c_str());
        
        int len = GetWindowTextLength(hDisplay);
        SendMessage(hDisplay, EM_SETSEL, len, len);
        SendMessage(hDisplay, EM_SCROLLCARET, 0, 0);
        
        g_isResultDisplayed = true;
        SaveState();
    }
}

LRESULT CALLBACK HistoryProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_MOUSEWHEEL) {
        RECT rc; GetClientRect(hwnd, &rc);
        if (rc.bottom >= (int)(150 * (currentH / BASE_H))) {
            short zDelta = GET_WHEEL_DELTA_WPARAM(wParam);
            int lines = (zDelta > 0) ? -3 : 3;
            SendMessage(hwnd, EM_LINESCROLL, 0, lines);
        }
        return 0;
    }
    return CallWindowProc(oldHistoryProc, hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK EditProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_MOUSEWHEEL) {
        RECT rc; GetClientRect(hHistory, &rc);
        if (rc.bottom >= (int)(150 * (currentH / BASE_H))) {
            short zDelta = GET_WHEEL_DELTA_WPARAM(wParam);
            int lines = (zDelta > 0) ? -3 : 3;
            SendMessage(hHistory, EM_LINESCROLL, 0, lines);
        }
        return 0;
    }
    if (msg == WM_KEYDOWN) {
        if (wParam == VK_BACK && g_isResultDisplayed) {
            SetWindowTextA(hwnd, "");
            g_isResultDisplayed = false;
            return 0;
        }
        if (wParam == 'C' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            SendMessage(GetParent(hwnd), WM_COMMAND, MAKEWPARAM(ID_BTN_COPY, BN_CLICKED), 0);
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            SendMessage(GetParent(hwnd), WM_COMMAND, MAKEWPARAM(ID_BTN_CLOSE, BN_CLICKED), 0); 
            return 0;
        }
        bool isExtended = (lParam & (1 << 24)) != 0;
        if (!isExtended) {
            int btnId = -1;
            switch (wParam) {
                case VK_HOME: btnId = ID_BTN_BASE + 4; break; 
                case VK_UP: btnId = ID_BTN_BASE + 5; break;  
                case VK_PRIOR: btnId = ID_BTN_BASE + 6; break; 
                case VK_LEFT: btnId = ID_BTN_BASE + 8; break;  
                case VK_CLEAR: btnId = ID_BTN_BASE + 9; break;  
                case VK_RIGHT: btnId = ID_BTN_BASE + 10; break; 
                case VK_END: btnId = ID_BTN_BASE + 12; break; 
                case VK_DOWN: btnId = ID_BTN_BASE + 13; break; 
                case VK_NEXT: btnId = ID_BTN_BASE + 14; break; 
                case VK_INSERT: btnId = ID_BTN_BASE + 16; break; 
                case VK_DELETE: btnId = ID_BTN_BASE + 18; break; 
            }
            if (btnId != -1) {
                SendMessage(GetParent(hwnd), WM_COMMAND, MAKEWPARAM(btnId, BN_CLICKED), 0);
                return 0; 
            }
        }
        if (wParam == VK_RETURN) {
            SendMessage(GetParent(hwnd), WM_COMMAND, MAKEWPARAM(ID_BTN_EQ, BN_CLICKED), 0);
            return 0;
        }
    }
    if (msg == WM_CHAR) {
        if (wParam == VK_RETURN) return 0; 
        if (wParam == VK_BACK) return CallWindowProc(oldEditProc, hwnd, msg, wParam, lParam);
        if (wParam == ',') wParam = '.';
        
        int btnId = -1;
        switch(wParam) {
            case '%': btnId = 0; break; case '/': btnId = 3; break;
            case '7': btnId = 4; break; case '8': btnId = 5; break; case '9': btnId = 6; break; case '*': btnId = 7; break;
            case '4': btnId = 8; break; case '5': btnId = 9; break; case '6': btnId = 10; break; case '-': btnId = 11; break;
            case '1': btnId = 12; break; case '2': btnId = 13; break; case '3': btnId = 14; break; case '+': btnId = 15; break;
            case '0': btnId = 16; break; case '.': btnId = 18; break; case '=': btnId = 19; break;
        }
        if (btnId != -1) SendMessage(GetParent(hwnd), WM_COMMAND, MAKEWPARAM(ID_BTN_BASE + btnId, BN_CLICKED), 0);
        return 0; 
    }
    return CallWindowProc(oldEditProc, hwnd, msg, wParam, lParam);
}

void UpdateFonts() {
    if(hFontBtn) DeleteObject(hFontBtn);
    if(hFontBtnEq) DeleteObject(hFontBtnEq);
    if(hFontBtnLarge) DeleteObject(hFontBtnLarge);
    if(hFontDisplay) DeleteObject(hFontDisplay);
    if(hFontCopy) DeleteObject(hFontCopy);
    if(hFontTitle) DeleteObject(hFontTitle);

    float scale = currentH / BASE_H;

    hFontBtn = CreateFontW((int)(-36 * scale), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Calibri");
    hFontBtnEq = CreateFontW((int)(-37 * scale), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Calibri");
    hFontBtnLarge = CreateFontW((int)(-60 * scale), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Calibri");
    hFontDisplay = CreateFontW((int)(-34 * scale), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Calibri");
    hFontCopy = CreateFontW((int)(-22 * scale), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Calibri");
    hFontTitle = CreateFontW((int)(-22 * scale), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Calibri");
    
    if (hDisplay) SendMessage(hDisplay, WM_SETFONT, (WPARAM)hFontDisplay, TRUE);
    RenderHistory();
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE: {
            hbrDisplay = CreateSolidBrush(COL_DISPLAY);

            hHistory = CreateWindowExW(0, L"RichEdit20W", L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | ES_LEFT | WS_VSCROLL | ES_AUTOVSCROLL, 0, 0, 0, 0, hwnd, (HMENU)ID_HISTORY, NULL, NULL);
            SendMessage(hHistory, EM_SHOWSCROLLBAR, SB_VERT, FALSE);
            SendMessage(hHistory, EM_SHOWSCROLLBAR, SB_HORZ, FALSE);
            SendMessage(hHistory, EM_SETTARGETDEVICE, NULL, 0);
            oldHistoryProc = (WNDPROC)SetWindowLongPtr(hHistory, GWLP_WNDPROC, (LONG_PTR)HistoryProc);
            SendMessage(hHistory, EM_SETBKGNDCOLOR, 0, COL_HISTORY);

            hDisplay = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_RIGHT | ES_AUTOHSCROLL, 0, 0, 0, 0, hwnd, (HMENU)ID_DISPLAY, NULL, NULL);
            oldEditProc = (WNDPROC)SetWindowLongPtr(hDisplay, GWLP_WNDPROC, (LONG_PTR)EditProc);

            for (int i = 0; i < 20; i++) {
                buttons[i].hwnd = CreateWindowExA(0, "BUTTON", buttons[i].label.c_str(), WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)(INT_PTR)(ID_BTN_BASE + i), NULL, NULL);
            }
            btnCopy.hwnd = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BTN_COPY, NULL, NULL);
            btnDonate.hwnd = CreateWindowExW(0, L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BTN_DONATE, NULL, NULL);

            hToolTip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, hwnd, NULL, GetModuleHandle(NULL), NULL);
            SetWindowPos(hToolTip, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            
            tiLogo.cbSize = sizeof(TOOLINFOW); tiLogo.uFlags = 0; tiLogo.hwnd = hwnd; tiLogo.uId = 1; tiLogo.lpszText = (LPWSTR)L"www.azbuka24.ru";
            tiReset.cbSize = sizeof(TOOLINFOW); tiReset.uFlags = 0; tiReset.hwnd = hwnd; tiReset.uId = 2; tiReset.lpszText = (LPWSTR)L"Сброс вида";
            tiClose.cbSize = sizeof(TOOLINFOW); tiClose.uFlags = 0; tiClose.hwnd = hwnd; tiClose.uId = 3; tiClose.lpszText = (LPWSTR)L"Закрыть программу";
            
            rcLogoHit = {0, 0, 45, 37};
            rcResetHit = {296, 5, 325, 31};
            rcCloseHit = {330, 5, 355, 31};
            tiLogo.rect = rcLogoHit;
            tiReset.rect = rcResetHit;
            tiClose.rect = rcCloseHit;

            SendMessageW(hToolTip, TTM_ADDTOOLW, 0, (LPARAM)&tiLogo);
            SendMessageW(hToolTip, TTM_ADDTOOLW, 0, (LPARAM)&tiReset);
            SendMessageW(hToolTip, TTM_ADDTOOLW, 0, (LPARAM)&tiClose);

            UpdateFonts();
            SetTimer(hwnd, 2, 16, NULL);
            EnsureNumLockOn(true);
            
            nid.cbSize = sizeof(NOTIFYICONDATAW);
            nid.hWnd = hwnd;
            nid.uID = 1;
            nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
            nid.uCallbackMessage = WM_APP_TRAYMSG;
            nid.hIcon = (HICON)LoadImageA(GetModuleHandle(NULL), MAKEINTRESOURCEA(101), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR | LR_SHARED);
            wcscpy_s(nid.szTip, L"NumLock Calculator");
            Shell_NotifyIconW(NIM_ADD, &nid);

            return 0;
        }

        case WM_APP_TRAYMSG: {
            if (lParam == WM_LBUTTONUP) {
                PostMessage(hwnd, WM_APP_TOGGLE_VISIBILITY, 0, 0);
            } else if (lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU) {
                POINT pt;
                GetCursorPos(&pt);
                HMENU hMenu = CreatePopupMenu();
                AppendMenuW(hMenu, MF_STRING, ID_BTN_RESET, L"Сброс вида");
                AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT, L"Выход");
                SetForegroundWindow(hwnd);
                TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
                DestroyMenu(hMenu);
            }
            return 0;
        }

        case WM_APP_TOGGLE_VISIBILITY: {
            if (g_isVisible) {
                ShowWindow(hwnd, SW_HIDE);
                g_isVisible = false;
            } else {
                ShowWindow(hwnd, SW_SHOW);
                SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
                
                HWND hForeground = GetForegroundWindow();
                DWORD dwForegroundThread = GetWindowThreadProcessId(hForeground, NULL);
                DWORD dwMyThread = GetCurrentThreadId();
                
                if (hForeground != NULL && dwForegroundThread != dwMyThread) {
                    AttachThreadInput(dwForegroundThread, dwMyThread, TRUE);
                    BringWindowToTop(hwnd);
                    SetForegroundWindow(hwnd);
                    SetActiveWindow(hwnd);
                    SetFocus(hDisplay);
                    AttachThreadInput(dwForegroundThread, dwMyThread, FALSE);
                } else {
                    BringWindowToTop(hwnd);
                    SetForegroundWindow(hwnd);
                    SetActiveWindow(hwnd);
                    SetFocus(hDisplay);
                }
                
                g_isVisible = true;
            }
            EnsureNumLockOn(false);
            return 0;
        }

        case WM_MOUSEWHEEL: {
            if (hHistory) {
                RECT rc; GetClientRect(hHistory, &rc);
                if (rc.bottom >= (int)(150 * (currentH / BASE_H))) {
                    short zDelta = GET_WHEEL_DELTA_WPARAM(wParam);
                    int lines = (zDelta > 0) ? -3 : 3;
                    SendMessage(hHistory, EM_LINESCROLL, 0, lines);
                }
            }
            return 0;
        }
        
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_LBUTTONUP:
        case WM_MOUSEMOVE: {
            if (hToolTip) {
                MSG msgHover;
                msgHover.hwnd = hwnd;
                msgHover.message = uMsg;
                msgHover.wParam = wParam;
                msgHover.lParam = lParam;
                msgHover.time = GetMessageTime();
                GetCursorPos(&msgHover.pt); 
                SendMessageW(hToolTip, TTM_RELAYEVENT, 0, (LPARAM)&msgHover);
            }

            if (uMsg == WM_MOUSEMOVE) {
                POINT pt; pt.x = GET_X_LPARAM(lParam); pt.y = GET_Y_LPARAM(lParam);
                int newState = 0;
                if (PtInRect(&rcLogoHit, pt)) newState = 1;
                else if (PtInRect(&rcResetHit, pt)) newState = 2;
                else if (PtInRect(&rcCloseHit, pt)) newState = 3;
                
                if (newState != hoverState) {
                    hoverState = newState;
                    RECT rcTitle = {0, 0, currentW, (int)(37.4f * (currentH/BASE_H))};
                    InvalidateRect(hwnd, &rcTitle, FALSE);
                    
                    TRACKMOUSEEVENT tme;
                    tme.cbSize = sizeof(tme);
                    tme.dwFlags = TME_LEAVE;
                    tme.hwndTrack = hwnd;
                    TrackMouseEvent(&tme);
                }
            }
            break;
        }

        case WM_MOUSELEAVE: {
            hoverState = 0;
            RECT rcTitle = {0, 0, currentW, (int)(37.4f * (currentH/BASE_H))};
            InvalidateRect(hwnd, &rcTitle, FALSE);
            break;
        }
        
        case WM_LBUTTONDOWN: {
            if (hToolTip) {
                MSG msgHover; msgHover.hwnd = hwnd; msgHover.message = uMsg; msgHover.wParam = wParam; msgHover.lParam = lParam; msgHover.time = GetMessageTime(); GetCursorPos(&msgHover.pt);
                SendMessageW(hToolTip, TTM_RELAYEVENT, 0, (LPARAM)&msgHover);
            }

            POINT pt; pt.x = GET_X_LPARAM(lParam); pt.y = GET_Y_LPARAM(lParam);
            if (PtInRect(&rcLogoHit, pt)) {
                ShellExecuteA(NULL, "open", "http://www.azbuka24.ru", NULL, NULL, SW_SHOWNORMAL);
            } else if (PtInRect(&rcResetHit, pt)) {
                SendMessage(hwnd, WM_COMMAND, MAKEWPARAM(ID_BTN_RESET, BN_CLICKED), 0);
            } else if (PtInRect(&rcCloseHit, pt)) {
                SendMessage(hwnd, WM_COMMAND, MAKEWPARAM(ID_BTN_CLOSE, BN_CLICKED), 0);
            } else if (pt.y < (int)(37.0f * (currentH/BASE_H))) {
                SendMessage(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
            }
            break;
        }

        case WM_TIMER: {
            if (wParam == 2) {
                bool needsUpdate = false;
                for (int i = 0; i < 24; i++) {
                    if (animProgress[i] > 0.0f) {
                        animProgress[i] -= (16.0f / 300.0f); 
                        if (animProgress[i] < 0.0f) animProgress[i] = 0.0f;
                        if (i < 20) InvalidateRect(buttons[i].hwnd, NULL, FALSE);
                        else if (i == 20) InvalidateRect(btnCopy.hwnd, NULL, FALSE);
                        else if (i == 23) InvalidateRect(btnDonate.hwnd, NULL, FALSE);
                        else needsUpdate = true;
                    }
                }
                if(needsUpdate) {
                    RECT rcTitle = {0, 0, currentW, (int)(37.4f * (currentH/BASE_H))};
                    InvalidateRect(hwnd, &rcTitle, FALSE);
                }
                static int s_numLockTick = 0;
                if (++s_numLockTick >= 12) {
                    s_numLockTick = 0;
                    EnsureNumLockOn(false);
                }
            }
            return 0;
        }
        
        case WM_COMMAND: {
            int wmId = LOWORD(wParam);
            int wmEvent = HIWORD(wParam);
            
            if (wmId == ID_TRAY_EXIT) {
                DestroyWindow(hwnd);
                return 0;
            }

            if (wmId == ID_BTN_RESET) {
                animProgress[21] = 1.0f;
                InvalidateRect(hwnd, &rcResetHit, FALSE);
                SetWindowPos(hwnd, NULL, defaultX, defaultY, 250, 520, SWP_NOZORDER);
                SaveState();
                return 0;
            }

            if (wmId == ID_BTN_CLOSE) {
                animProgress[22] = 1.0f;
                InvalidateRect(hwnd, &rcCloseHit, FALSE);
                ShowWindow(hwnd, SW_HIDE);
                g_isVisible = false;
                return 0;
            }

            if (wmEvent == BN_CLICKED) {
                int btnIdx = -1;
                if (wmId >= ID_BTN_BASE && wmId < ID_BTN_BASE + 20) btnIdx = wmId - ID_BTN_BASE;
                else if (wmId == ID_BTN_COPY) btnIdx = 20;
                else if (wmId == ID_BTN_DONATE) btnIdx = 23;
                
                if (btnIdx != -1) {
                    animProgress[btnIdx] = 1.0f;
                    HWND hBtn = (btnIdx == 20) ? btnCopy.hwnd : (btnIdx == 23) ? btnDonate.hwnd : buttons[btnIdx].hwnd;
                    InvalidateRect(hBtn, NULL, FALSE);
                }

                if (wmId >= ID_BTN_BASE && wmId < ID_BTN_BASE + 20) {
                    std::string val = buttons[wmId - ID_BTN_BASE].label;
                    char buf[512];
                    GetWindowTextA(hDisplay, buf, 512);
                    std::string current(buf);

                    if (val == "C") {
                        SetWindowTextA(hDisplay, "");
                        g_historyData.clear();
                        RenderHistory();
                        g_isResultDisplayed = false;
                        SaveState();
                    } else if (val == "CE") {
                        SetWindowTextA(hDisplay, "");
                        g_isResultDisplayed = false;
                    } else if (val == "=") {
                        ProcessCalculation();
                    } else {
                        if (current == "Error") current = "";
                        if (g_isResultDisplayed) {
                            if (val == "+" || val == "-" || val == "*" || val == "/" || val == "%") {
                                g_isResultDisplayed = false;
                            } else {
                                current = "";
                                g_isResultDisplayed = false;
                            }
                        }
                        current += val;
                        SetWindowTextA(hDisplay, current.c_str());
                        int len = GetWindowTextLength(hDisplay);
                        SendMessage(hDisplay, EM_SETSEL, len, len);
                        SendMessage(hDisplay, EM_SCROLLCARET, 0, 0);
                    }
                    SetFocus(hDisplay);
                } else if (wmId == ID_BTN_COPY) {
                    if (!g_historyData.empty()) {
                        std::string last = g_historyData.back();
                        size_t pos = last.find(" = ");
                        if (pos != std::string::npos) CopyToClipboard(last.substr(pos + 3));
                    } else {
                        char buf[512];
                        GetWindowTextA(hDisplay, buf, 512);
                        CopyToClipboard(buf);
                    }
                    SetFocus(hDisplay);
                } else if (wmId == ID_BTN_DONATE) {
                    ShellExecuteA(NULL, "open", "https://boosty.to/pavelshadrin", NULL, NULL, SW_SHOWNORMAL);
                    SetFocus(hDisplay);
                }
            }
            break;
        }

        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam;
            HWND hCtl = (HWND)lParam;
            if (hCtl == hDisplay) {
                SetBkColor(hdc, COL_DISPLAY);
                SetTextColor(hdc, COL_TEXT_WHITE);
                return (LRESULT)hbrDisplay;
            }
            break;
        }

        case WM_DRAWITEM: {
            LPDRAWITEMSTRUCT pdis = (LPDRAWITEMSTRUCT)lParam;
            if (pdis->CtlType == ODT_BUTTON) {
                CalcButton* btn = nullptr;
                int btnIdx = -1;
                if (pdis->CtlID >= ID_BTN_BASE && pdis->CtlID < ID_BTN_BASE + 20) {
                    btnIdx = pdis->CtlID - ID_BTN_BASE;
                    btn = &buttons[btnIdx];
                } else if (pdis->CtlID == ID_BTN_COPY) {
                    btnIdx = 20;
                    btn = &btnCopy;
                } else if (pdis->CtlID == ID_BTN_DONATE) {
                    btnIdx = 23;
                    btn = &btnDonate;
                }

                if (btn) {
                    COLORREF curBg = BlendColor(btn->bg, animProgress[btnIdx]);
                    HBRUSH hbr = CreateSolidBrush(curBg);
                    FillRect(pdis->hDC, &pdis->rcItem, hbr);
                    DeleteObject(hbr);

                    SetBkMode(pdis->hDC, TRANSPARENT);
                    SetTextColor(pdis->hDC, btn->fg);
                    
                    SelectObject(pdis->hDC, hFontBtn);
                    if (btn == &btnCopy || btn == &btnDonate) SelectObject(pdis->hDC, hFontCopy);
                    else if (btn->label == "=") SelectObject(pdis->hDC, hFontBtnEq);
                    else if (btn->label == "*" || btn->label == "-" || btn->label == "+" || btn->label == ".") SelectObject(pdis->hDC, hFontBtnLarge);
                    
                    RECT rcText = pdis->rcItem;
                    if (btn->label == "*") {
                        rcText.top += (int)(10 * (currentH/BASE_H));
                        rcText.bottom += (int)(10 * (currentH/BASE_H));
                    }
                    
                    if (btn == &btnCopy) {
                        DrawTextW(pdis->hDC, L"СКОПИРОВАТЬ", -1, &rcText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    } else if (btn == &btnDonate) {
                        DrawTextW(pdis->hDC, L"ПОДДЕРЖАТЬ", -1, &rcText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    } else {
                        DrawTextA(pdis->hDC, btn->label.c_str(), -1, &rcText, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    }
                    return TRUE;
                }
            }
            break;
        }

                case WM_NCCALCSIZE:
            if (wParam == TRUE) return 0;
            break;

        case WM_NCHITTEST: {
            POINT pt; pt.x = GET_X_LPARAM(lParam); pt.y = GET_Y_LPARAM(lParam);
            RECT rc; GetWindowRect(hwnd, &rc);
            int b = 15; 
            int x = pt.x - rc.left;
            int y = pt.y - rc.top;
            int w = rc.right - rc.left;
            int h = rc.bottom - rc.top;

            if (x < b && y < b) return HTTOPLEFT;
            if (x > w - b && y < b) return HTTOPRIGHT;
            if (x < b && y > h - b) return HTBOTTOMLEFT;
            if (x > w - b && y > h - b) return HTBOTTOMRIGHT;
            if (x < b) return HTLEFT;
            if (x > w - b) return HTRIGHT;
            if (y < b) return HTTOP;
            if (y > h - b) return HTBOTTOM;
            
            POINT ptClient = pt;
            ScreenToClient(hwnd, &ptClient);
            if (y < (int)(37.4f * (currentH/BASE_H))) {
                if (PtInRect(&rcLogoHit, ptClient)) return HTCLIENT;
                if (PtInRect(&rcResetHit, ptClient)) return HTCLIENT;
                if (PtInRect(&rcCloseHit, ptClient)) return HTCLIENT;
                return HTCAPTION;
            }
            return HTCLIENT; 
        }

        case WM_SIZING: {
            RECT* pRect = (RECT*)lParam;
            int reqW = pRect->right - pRect->left;
            int reqH = pRect->bottom - pRect->top;

            if (wParam == WMSZ_LEFT || wParam == WMSZ_RIGHT) {
                int newH = (int)(reqW / ASPECT_RATIO);
                pRect->bottom = pRect->top + newH;
            } else if (wParam == WMSZ_TOP || wParam == WMSZ_BOTTOM) {
                int newW = (int)(reqH * ASPECT_RATIO);
                pRect->right = pRect->left + newW;
            } else if (wParam == WMSZ_TOPLEFT) {
                int newW = (int)(reqH * ASPECT_RATIO);
                if (newW > reqW) { pRect->top = pRect->bottom - (int)(reqW / ASPECT_RATIO); } 
                else { pRect->left = pRect->right - newW; }
            } else if (wParam == WMSZ_TOPRIGHT) {
                int newW = (int)(reqH * ASPECT_RATIO);
                if (newW > reqW) { pRect->top = pRect->bottom - (int)(reqW / ASPECT_RATIO); } 
                else { pRect->right = pRect->left + newW; }
            } else if (wParam == WMSZ_BOTTOMLEFT) {
                int newW = (int)(reqH * ASPECT_RATIO);
                if (newW > reqW) { pRect->bottom = pRect->top + (int)(reqW / ASPECT_RATIO); } 
                else { pRect->left = pRect->right - newW; }
            } else if (wParam == WMSZ_BOTTOMRIGHT) {
                int newW = (int)(reqH * ASPECT_RATIO);
                if (newW > reqW) { pRect->bottom = pRect->top + (int)(reqW / ASPECT_RATIO); } 
                else { pRect->right = pRect->left + newW; }
            }
            return TRUE;
        }
case WM_SIZE: {
            currentW = LOWORD(lParam);
            currentH = HIWORD(lParam);
            
            float scaleW = currentW / BASE_W;
            float scaleH = currentH / BASE_H;

            rcLogoHit = {0, 0, (int)(45*scaleW), (int)(37.4f*scaleH)};
            rcResetHit = {(int)(296*scaleW), (int)(5*scaleH), (int)(325*scaleW), (int)(31*scaleH)};
            rcCloseHit = {(int)(330*scaleW), (int)(5*scaleH), (int)(355*scaleW), (int)(31*scaleH)};

            tiLogo.rect = rcLogoHit;
            tiReset.rect = rcResetHit;
            tiClose.rect = rcCloseHit;
            SendMessageW(hToolTip, TTM_NEWTOOLRECTW, 0, (LPARAM)&tiLogo);
            SendMessageW(hToolTip, TTM_NEWTOOLRECTW, 0, (LPARAM)&tiReset);
            SendMessageW(hToolTip, TTM_NEWTOOLRECTW, 0, (LPARAM)&tiClose);

            for (int i = 0; i < 20; i++) {
                MoveWindow(buttons[i].hwnd, (int)(buttons[i].rx * currentW), (int)(buttons[i].ry * currentH), (int)(buttons[i].rw * currentW), (int)(buttons[i].rh * currentH), TRUE);
            }
            MoveWindow(btnCopy.hwnd, (int)(btnCopy.rx * currentW), (int)(btnCopy.ry * currentH), (int)(btnCopy.rw * currentW), (int)(btnCopy.rh * currentH), TRUE);
            MoveWindow(btnDonate.hwnd, (int)(btnDonate.rx * currentW), (int)(btnDonate.ry * currentH), (int)(btnDonate.rw * currentW), (int)(btnDonate.rh * currentH), TRUE);
            
            MoveWindow(hDisplay, (int)(17.9f*scaleW), (int)(264.3f*scaleH), (int)(338.0f*scaleW), (int)(47.2f*scaleH), TRUE);
            int margin = (int)(7 * scaleW);
            SendMessage(hDisplay, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(margin, margin));

            UpdateFonts();
            SaveState();
            
            InvalidateRect(hwnd, NULL, TRUE); 
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            
            float scaleW = currentW / BASE_W;
            float scaleH = currentH / BASE_H;

            HBRUSH brBorder = CreateSolidBrush(COL_BORDER);
            RECT rcWnd = {0, 0, currentW, currentH};
            FillRect(hdc, &rcWnd, brBorder);
            DeleteObject(brBorder);

            HBRUSH brBg = CreateSolidBrush(COL_BG);
            RECT rcInner = {(int)(2.9f*scaleW), (int)(37.4f*scaleH), (int)(currentW - 2.9f*scaleW), (int)(currentH - 2.9f*scaleH)};
            FillRect(hdc, &rcInner, brBg);
            DeleteObject(brBg);
            
            HBRUSH brTitleBg = CreateSolidBrush(COL_TITLE_BG);
            RECT rcTitle = {0, 0, currentW, (int)(37.4f*scaleH)};
            FillRect(hdc, &rcTitle, brTitleBg);
            DeleteObject(brTitleBg);

            {
                Gdiplus::Graphics graphics(hdc);
                graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

                Gdiplus::GraphicsPath pathLogo(Gdiplus::FillModeAlternate);
                float s = 13.5f * scaleH; 
                float dx = 14.0f * scaleW; 
                float dy = ((37.4f * scaleH - 1.51f * s) / 2.0f) - 1.0f; 
                
                pathLogo.AddLine(dx + 0.252f*s, dy + 0.0f*s, dx + 0.252f*s, dy + 0.252f*s); 
                pathLogo.AddLine(dx + 0.252f*s, dy + 0.252f*s, dx + 0.944f*s, dy + 0.252f*s); 
                pathLogo.AddLine(dx + 0.944f*s, dy + 0.252f*s, dx + 0.944f*s, dy + 0.629f*s); 
                pathLogo.AddLine(dx + 0.944f*s, dy + 0.629f*s, dx + 0.252f*s, dy + 0.629f*s); 
                pathLogo.AddBezier(dx + 0.252f*s, dy + 0.629f*s, dx + 0.113f*s, dy + 0.629f*s, dx + 0.0f*s, dy + 0.742f*s, dx + 0.0f*s, dy + 0.881f*s);
                pathLogo.AddLine(dx + 0.0f*s, dy + 0.881f*s, dx + 0.0f*s, dy + 1.259f*s);
                pathLogo.AddBezier(dx + 0.0f*s, dy + 1.259f*s, dx + 0.0f*s, dy + 1.398f*s, dx + 0.113f*s, dy + 1.51f*s, dx + 0.252f*s, dy + 1.51f*s);
                pathLogo.AddLine(dx + 0.252f*s, dy + 1.51f*s, dx + 0.944f*s, dy + 1.51f*s);
                pathLogo.AddBezier(dx + 0.944f*s, dy + 1.51f*s, dx + 1.083f*s, dy + 1.51f*s, dx + 1.196f*s, dy + 1.398f*s, dx + 1.196f*s, dy + 1.259f*s);
                pathLogo.AddLine(dx + 1.196f*s, dy + 1.259f*s, dx + 1.196f*s, dy + 0.881f*s);
                pathLogo.AddBezier(dx + 1.196f*s, dy + 0.881f*s, dx + 1.196f*s, dy + 0.742f*s, dx + 1.083f*s, dy + 0.629f*s, dx + 0.944f*s, dy + 0.629f*s);
                pathLogo.AddLine(dx + 0.944f*s, dy + 0.629f*s, dx + 1.196f*s, dy + 0.629f*s);
                pathLogo.AddLine(dx + 1.196f*s, dy + 0.629f*s, dx + 1.196f*s, dy + 0.252f*s);
                pathLogo.AddBezier(dx + 1.196f*s, dy + 0.252f*s, dx + 1.196f*s, dy + 0.113f*s, dx + 1.083f*s, dy + 0.0f*s, dx + 0.944f*s, dy + 0.0f*s);
                pathLogo.AddLine(dx + 0.944f*s, dy + 0.0f*s, dx + 0.252f*s, dy + 0.0f*s);
                pathLogo.CloseFigure();
                pathLogo.StartFigure();
                pathLogo.AddLine(dx + 0.252f*s, dy + 0.881f*s, dx + 0.944f*s, dy + 0.881f*s);
                pathLogo.AddLine(dx + 0.944f*s, dy + 0.881f*s, dx + 0.944f*s, dy + 1.259f*s);
                pathLogo.AddLine(dx + 0.944f*s, dy + 1.259f*s, dx + 0.252f*s, dy + 1.259f*s);
                pathLogo.AddLine(dx + 0.252f*s, dy + 1.259f*s, dx + 0.252f*s, dy + 0.881f*s);
                pathLogo.CloseFigure();
                
                Gdiplus::SolidBrush whiteBrush(Gdiplus::Color(255, 255, 255, 255));
                Gdiplus::SolidBrush hoverBrush(Gdiplus::Color(255, 220, 220, 220));
                graphics.FillPath((hoverState == 1) ? &hoverBrush : &whiteBrush, &pathLogo);

                float rS = 8.5f * scaleH;
                float rx = 296.0f * scaleW;
                float ry = 6.0f * scaleH;
                Gdiplus::SolidBrush resetBg(Gdiplus::Color(255, 236, 105, 31));
                Gdiplus::SolidBrush resetBgHover(Gdiplus::Color(255, 255, 125, 51));
                graphics.FillRectangle((hoverState == 2 || animProgress[21]>0) ? &resetBgHover : &resetBg, rx, ry, 2.963f*rS, 2.963f*rS);
                
                Gdiplus::GraphicsPath pathReset;
                pathReset.AddLine(rx + 1.517f*rS, ry + 1.609f*rS, rx + 1.117f*rS, ry + 1.276f*rS);
                pathReset.AddLine(rx + 1.117f*rS, ry + 1.276f*rS, rx + 0.786f*rS, ry + 1.002f*rS);
                pathReset.AddLine(rx + 0.786f*rS, ry + 1.002f*rS, rx + 0.787f*rS, ry + 1.002f*rS);
                pathReset.AddLine(rx + 0.787f*rS, ry + 1.002f*rS, rx + 0.720f*rS, ry + 0.946f*rS);
                pathReset.AddLine(rx + 0.720f*rS, ry + 0.946f*rS, rx + 1.517f*rS, ry + 0.284f*rS);
                pathReset.AddLine(rx + 1.517f*rS, ry + 0.284f*rS, rx + 1.517f*rS, ry + 0.714f*rS);
                pathReset.AddBezier(rx + 1.517f*rS, ry + 0.714f*rS, rx + 2.043f*rS, ry + 0.733f*rS, rx + 2.464f*rS, ry + 1.166f*rS, rx + 2.464f*rS, ry + 1.696f*rS);
                pathReset.AddBezier(rx + 2.464f*rS, ry + 1.696f*rS, rx + 2.464f*rS, ry + 2.239f*rS, rx + 2.024f*rS, ry + 2.679f*rS, rx + 1.481f*rS, ry + 2.679f*rS);
                pathReset.AddBezier(rx + 1.481f*rS, ry + 2.679f*rS, rx + 0.939f*rS, ry + 2.679f*rS, rx + 0.499f*rS, ry + 2.239f*rS, rx + 0.499f*rS, ry + 1.696f*rS);
                pathReset.AddBezier(rx + 0.499f*rS, ry + 1.696f*rS, rx + 0.499f*rS, ry + 1.555f*rS, rx + 0.529f*rS, ry + 1.420f*rS, rx + 0.583f*rS, ry + 1.299f*rS);
                pathReset.AddLine(rx + 0.583f*rS, ry + 1.299f*rS, rx + 0.935f*rS, ry + 1.592f*rS);
                pathReset.AddBezier(rx + 0.935f*rS, ry + 1.592f*rS, rx + 0.929f*rS, ry + 1.626f*rS, rx + 0.925f*rS, ry + 1.661f*rS, rx + 0.925f*rS, ry + 1.696f*rS);
                pathReset.AddBezier(rx + 0.925f*rS, ry + 1.696f*rS, rx + 0.925f*rS, ry + 2.003f*rS, rx + 1.174f*rS, ry + 2.252f*rS, rx + 1.481f*rS, ry + 2.252f*rS);
                pathReset.AddBezier(rx + 1.481f*rS, ry + 2.252f*rS, rx + 1.788f*rS, ry + 2.252f*rS, rx + 2.037f*rS, ry + 2.003f*rS, rx + 2.037f*rS, ry + 1.696f*rS);
                pathReset.AddBezier(rx + 2.037f*rS, ry + 1.696f*rS, rx + 2.037f*rS, ry + 1.401f*rS, rx + 1.807f*rS, ry + 1.160f*rS, rx + 1.517f*rS, ry + 1.142f*rS);
                pathReset.AddLine(rx + 1.517f*rS, ry + 1.142f*rS, rx + 1.517f*rS, ry + 1.609f*rS);
                pathReset.CloseFigure();
                Gdiplus::SolidBrush blackBrush(Gdiplus::Color(255, 0, 0, 0));
                graphics.FillPath(&blackBrush, &pathReset);

                float cS = 11.0f * scaleH;
                float cx = 330.6f * scaleW;
                float cy = 6.0f * scaleH;
                Gdiplus::SolidBrush closeBg(Gdiplus::Color(255, 51, 51, 51));
                Gdiplus::SolidBrush closeBgHover(Gdiplus::Color(255, 71, 71, 71));
                graphics.FillRectangle((hoverState == 3 || animProgress[22]>0) ? &closeBgHover : &closeBg, cx, cy, 2.31f*cS, 2.31f*cS);
                Gdiplus::Pen orangePen(Gdiplus::Color(255, 236, 105, 31), 0.272f * cS);
                graphics.DrawLine(&orangePen, cx + 0.496f*cS, cy + 0.496f*cS, cx + 1.814f*cS, cy + 1.814f*cS);
                graphics.DrawLine(&orangePen, cx + 0.496f*cS, cy + 1.814f*cS, cx + 1.814f*cS, cy + 0.496f*cS);
            }

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(0, 0, 0)); 
            SelectObject(hdc, hFontTitle);
            RECT rcText = { (int)(50*scaleW), 0, (int)(240*scaleW), (int)(37.4f*scaleH) }; 
            DrawTextA(hdc, "NumLock Calculator", -1, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            HBRUSH brHistBg = CreateSolidBrush(COL_HISTORY);
            RECT rcHistBg = {(int)(17.9f*scaleW), (int)(50.5f*scaleH), (int)(356.0f*scaleW), (int)(264.3f*scaleH)}; 
            FillRect(hdc, &rcHistBg, brHistBg);
            DeleteObject(brHistBg);

            HBRUSH brDispBg = CreateSolidBrush(COL_DISPLAY);
            RECT rcDispBg = {(int)(17.9f*scaleW), (int)(264.3f*scaleH), (int)(356.0f*scaleW), (int)(311.5f*scaleH)};
            FillRect(hdc, &rcDispBg, brDispBg);
            DeleteObject(brDispBg);

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            Shell_NotifyIconW(NIM_DELETE, &nid);
            UnhookWindowsHookEx(g_hHook);
            KillTimer(hwnd, 2);
            DeleteObject(hbrDisplay);
            DeleteObject(hFontBtn); DeleteObject(hFontBtnEq); DeleteObject(hFontBtnLarge); DeleteObject(hFontDisplay); DeleteObject(hFontCopy); DeleteObject(hFontTitle);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);
    UNREFERENCED_PARAMETER(nCmdShow);

    setlocale(LC_NUMERIC, "C");
    LoadLibraryA("Riched20.dll");
    InitCommonControls();

    if (strstr(GetCommandLineA(), "-reset")) {
        HWND hExisting = FindWindowA("NumLockCalcClass_Native", "NumLock Calculator");
        if (hExisting) {
            ShowWindow(hExisting, SW_RESTORE);
            SetForegroundWindow(hExisting);
            PostMessageA(hExisting, WM_COMMAND, MAKEWPARAM(ID_BTN_RESET, BN_CLICKED), 0);
            return 0; 
        } else {
            std::string cfg = GetConfigPath();
            DeleteFileA(cfg.c_str());
        }
    }

    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    defaultX = (GetSystemMetrics(SM_CXSCREEN) - 250) / 2;
    defaultY = (GetSystemMetrics(SM_CYSCREEN) - 520) / 2;
    int startX = defaultX;
    int startY = defaultY;
    
    LoadState(startX, startY, currentW, currentH);

    const char CLASS_NAME[] = "NumLockCalcClass_Native";
    WNDCLASSEXA wc = { 0 };
    wc.cbSize        = sizeof(WNDCLASSEXA);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WindowProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hIcon         = (HICON)LoadImageA(hInstance, MAKEINTRESOURCEA(101), IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_DEFAULTCOLOR | LR_SHARED);
    wc.hIconSm       = (HICON)LoadImageA(hInstance, MAKEINTRESOURCEA(101), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR | LR_SHARED);
    
    if (!RegisterClassExA(&wc)) return 0;
    
    g_hwnd = CreateWindowExA(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, CLASS_NAME, "NumLock Calculator", WS_POPUP | WS_CLIPCHILDREN | WS_SYSMENU | WS_THICKFRAME, startX, startY, currentW, currentH, NULL, NULL, hInstance, NULL);
    if (g_hwnd == NULL) return 0;
    
    g_hHook = SetWindowsHookEx(WH_KEYBOARD_LL, LowLevelKeyboardProc, hInstance, 0);

    CreateJumpList();

    MSG msg = { 0 };
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    Gdiplus::GdiplusShutdown(gdiplusToken);
    return 0;
}