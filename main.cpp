#include <windows.h>
#include <shellapi.h>
#include <gdiplus.h>

#include "resource.h"
#include "drawing_manager.h"
#include "overlay_window.h"
#include "toolbar_window.h"

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "shell32.lib")

HICON CreateCandleIcon();

static const wchar_t* SETTINGS_FILE = L"settings.ini";

static int ToolToId(ToolType t) {
    switch (t) {
    case ToolType::Pen:        return ID_TOOL_PEN;
    case ToolType::Line:       return ID_TOOL_LINE;
    case ToolType::Arrow:      return ID_TOOL_ARROW;
    case ToolType::Rectangle:  return ID_TOOL_RECT;
    case ToolType::Ellipse:    return ID_TOOL_ELLIPSE;
    case ToolType::Highlighter:return ID_TOOL_HIGHLIGHTER;
    case ToolType::Eraser:     return ID_TOOL_ERASER;
    }
    return ID_TOOL_PEN;
}

static ToolType IdToTool(int id) {
    switch (id) {
    case ID_TOOL_LINE:       return ToolType::Line;
    case ID_TOOL_ARROW:      return ToolType::Arrow;
    case ID_TOOL_RECT:       return ToolType::Rectangle;
    case ID_TOOL_ELLIPSE:    return ToolType::Ellipse;
    case ID_TOOL_HIGHLIGHTER:return ToolType::Highlighter;
    case ID_TOOL_ERASER:     return ToolType::Eraser;
    default:                 return ToolType::Pen;
    }
}

static int ColorToId(const Gdiplus::Color& c) {
    if (c.GetRed() == 255 && c.GetGreen() == 0   && c.GetBlue() == 0)   return ID_COLOR_RED;
    if (c.GetRed() == 0   && c.GetGreen() == 200 && c.GetBlue() == 0)   return ID_COLOR_GREEN;
    if (c.GetRed() == 0   && c.GetGreen() == 100 && c.GetBlue() == 255) return ID_COLOR_BLUE;
    if (c.GetRed() == 255 && c.GetGreen() == 255 && c.GetBlue() == 0)   return ID_COLOR_YELLOW;
    if (c.GetRed() == 255 && c.GetGreen() == 255 && c.GetBlue() == 255) return ID_COLOR_WHITE;
    if (c.GetRed() == 0   && c.GetGreen() == 255 && c.GetBlue() == 255) return ID_COLOR_CYAN;
    return ID_COLOR_RED;
}

static Gdiplus::Color IdToColor(int id) {
    switch (id) {
    case ID_COLOR_RED:    return Gdiplus::Color(255, 255, 0, 0);
    case ID_COLOR_GREEN:  return Gdiplus::Color(255, 0, 200, 0);
    case ID_COLOR_BLUE:   return Gdiplus::Color(255, 0, 100, 255);
    case ID_COLOR_YELLOW: return Gdiplus::Color(255, 255, 255, 0);
    case ID_COLOR_WHITE:  return Gdiplus::Color(255, 255, 255, 255);
    case ID_COLOR_CYAN:   return Gdiplus::Color(255, 0, 255, 255);
    default:              return Gdiplus::Color(255, 255, 0, 0);
    }
}

static int WidthToId(float w) {
    if (w <= 1) return ID_WIDTH_1;
    if (w <= 3) return ID_WIDTH_3;
    if (w <= 5) return ID_WIDTH_5;
    return ID_WIDTH_8;
}

static float IdToWidth(int id) {
    switch (id) {
    case ID_WIDTH_1: return 1;
    case ID_WIDTH_3: return 3;
    case ID_WIDTH_5: return 5;
    case ID_WIDTH_8: return 8;
    default:         return 3;
    }
}

class App {
public:
    static App& Instance() {
        static App inst;
        return inst;
    }

    bool Init(HINSTANCE hInst, HWND hMsgWnd) {
        m_hInst = hInst;
        m_hMsgWnd = hMsgWnd;

        Gdiplus::GdiplusStartupInput si;
        if (Gdiplus::Ok != Gdiplus::GdiplusStartup(&m_gdiToken, &si, nullptr))
            return false;

        if (!m_overlay.Create(hInst, &m_dm)) return false;
        if (!m_tb.Create(hInst, hMsgWnd, m_overlay.GetHwnd())) return false;

        if (!RegisterHotKey(hMsgWnd, ID_HOTKEY_TOGGLE, MOD_NOREPEAT, VK_F9)) {
            MessageBox(nullptr,
                L"Failed to register F9 hotkey.\nAnother program may be using it.",
                L"RedCandler", MB_OK | MB_ICONWARNING);
        }

        CreateTrayIcon();

        LoadSettings();
        SyncDrawSettings();

        EnterDrawMode();

        return true;
    }

    void Cleanup() {
        SaveSettings();
        RemoveTrayIcon();
        UnregisterHotKey(m_hMsgWnd, ID_HOTKEY_TOGGLE);
        m_tb.Destroy();
        m_overlay.Destroy();
        Gdiplus::GdiplusShutdown(m_gdiToken);
    }

    void Toggle() {
        if (m_active) {
            ExitDrawMode();
        } else {
            EnterDrawMode();
        }
    }

    void EnterDrawMode() {
        if (m_active) return;
        m_active = true;
        m_overlay.CaptureCurrentMonitor();
        m_dm.SetBackground(m_overlay.GetBackgroundBitmap());
        m_dm.Clear();
        m_overlay.Show();
        m_tb.RepositionToMonitor(
            m_overlay.GetScreenX(),
            m_overlay.GetScreenY(),
            m_overlay.GetScreenW());
        m_tb.Show();
    }

    void ExitDrawMode() {
        if (!m_active) return;
        m_active = false;
        m_overlay.Hide();
        m_tb.Hide();
    }

    void HandleCommand(int cmdId) {
        switch (cmdId) {
        case ID_TOOL_PEN:        m_dm.SetTool(ToolType::Pen); break;
        case ID_TOOL_LINE:       m_dm.SetTool(ToolType::Line); break;
        case ID_TOOL_ARROW:      m_dm.SetTool(ToolType::Arrow); break;
        case ID_TOOL_RECT:       m_dm.SetTool(ToolType::Rectangle); break;
        case ID_TOOL_ELLIPSE:    m_dm.SetTool(ToolType::Ellipse); break;
        case ID_TOOL_HIGHLIGHTER:m_dm.SetTool(ToolType::Highlighter); break;
        case ID_TOOL_ERASER:     m_dm.SetTool(ToolType::Eraser); break;

        case ID_COLOR_RED:    m_dm.SetColor(Gdiplus::Color(255, 255, 0, 0)); break;
        case ID_COLOR_GREEN:  m_dm.SetColor(Gdiplus::Color(255, 0, 200, 0)); break;
        case ID_COLOR_BLUE:   m_dm.SetColor(Gdiplus::Color(255, 0, 100, 255)); break;
        case ID_COLOR_YELLOW: m_dm.SetColor(Gdiplus::Color(255, 255, 255, 0)); break;
        case ID_COLOR_WHITE:  m_dm.SetColor(Gdiplus::Color(255, 255, 255, 255)); break;
        case ID_COLOR_CYAN:   m_dm.SetColor(Gdiplus::Color(255, 0, 255, 255)); break;

        case ID_WIDTH_1: m_dm.SetWidth(1); break;
        case ID_WIDTH_3: m_dm.SetWidth(3); break;
        case ID_WIDTH_5: m_dm.SetWidth(5); break;
        case ID_WIDTH_8: m_dm.SetWidth(8); break;

        case ID_ACTION_UNDO:
            m_dm.Undo();
            m_overlay.UpdateDisplay();
            break;
        case ID_ACTION_CLEAR:
            m_dm.Clear();
            m_overlay.UpdateDisplay();
            break;
        case ID_ACTION_SAVE:
            SaveToFile();
            break;
        case ID_ACTION_CLOSE:
            PostQuitMessage(0);
            break;
        }

        SyncDrawSettings();
    }

    void ShowTrayMenu() {
        POINT pt;
        GetCursorPos(&pt);
        HMENU hMenu = CreatePopupMenu();
        AppendMenu(hMenu, MF_STRING | (m_active ? MF_CHECKED : 0),
            IDM_TRAY_TOGGLE, L"Active (F9)");
        AppendMenu(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenu(hMenu, MF_STRING, IDM_TRAY_CLEAR, L"Clear Drawing");
        AppendMenu(hMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenu(hMenu, MF_STRING, IDM_TRAY_EXIT, L"Exit");

        SetForegroundWindow(m_hMsgWnd);
        int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY,
            pt.x, pt.y, 0, m_hMsgWnd, nullptr);
        DestroyMenu(hMenu);

        switch (cmd) {
        case IDM_TRAY_TOGGLE: Toggle(); break;
        case IDM_TRAY_CLEAR:
            m_dm.Clear();
            m_overlay.UpdateDisplay();
            break;
        case IDM_TRAY_EXIT:
            PostQuitMessage(0);
            break;
        }
    }

private:
    App() = default;

    HINSTANCE m_hInst = nullptr;
    HWND m_hMsgWnd = nullptr;
    ULONG_PTR m_gdiToken = 0;
    bool m_active = false;

    DrawingManager m_dm;
    OverlayWindow m_overlay;
    ToolbarWindow m_tb;

    NOTIFYICONDATAW m_nid = {};

    void SyncDrawSettings() {
        m_dm.SetTool(m_tb.GetSelectedTool());
        m_dm.SetColor(m_tb.GetSelectedColor());
        m_dm.SetWidth(m_tb.GetSelectedWidth());
    }

    void LoadSettings() {
        wchar_t path[MAX_PATH];
        GetModuleFileName(nullptr, path, MAX_PATH);
        wchar_t* p = wcsrchr(path, L'\\');
        if (p) *(p + 1) = 0;
        wcscat_s(path, SETTINGS_FILE);

        if (GetFileAttributes(path) == INVALID_FILE_ATTRIBUTES) return;

        int toolId  = GetPrivateProfileInt(L"Settings", L"Tool",  ID_TOOL_PEN,  path);
        int colorId = GetPrivateProfileInt(L"Settings", L"Color", ID_COLOR_RED,  path);
        int widthId = GetPrivateProfileInt(L"Settings", L"Width", ID_WIDTH_3,    path);

        m_tb.SetSelectedTool(IdToTool(toolId));
        m_tb.SetSelectedColor(IdToColor(colorId));
        m_tb.SetSelectedWidth(IdToWidth(widthId));
    }

    void SaveSettings() {
        wchar_t path[MAX_PATH];
        GetModuleFileName(nullptr, path, MAX_PATH);
        wchar_t* p = wcsrchr(path, L'\\');
        if (p) *(p + 1) = 0;
        wcscat_s(path, SETTINGS_FILE);

        wchar_t buf[16];
        swprintf_s(buf, L"%d", ToolToId(m_tb.GetSelectedTool()));
        WritePrivateProfileString(L"Settings", L"Tool", buf, path);

        swprintf_s(buf, L"%d", ColorToId(m_tb.GetSelectedColor()));
        WritePrivateProfileString(L"Settings", L"Color", buf, path);

        swprintf_s(buf, L"%d", WidthToId(m_tb.GetSelectedWidth()));
        WritePrivateProfileString(L"Settings", L"Width", buf, path);
    }

    void CreateTrayIcon() {
        m_nid.cbSize = sizeof(m_nid);
        m_nid.hWnd = m_hMsgWnd;
        m_nid.uID = 1;
        m_nid.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;
        m_nid.uCallbackMessage = WM_TRAYICON;
        m_nid.hIcon = CreateCandleIcon();
        wcscpy_s(m_nid.szTip, L"RedCandler - Press F9");
        Shell_NotifyIconW(NIM_ADD, &m_nid);
    }

    void RemoveTrayIcon() {
        Shell_NotifyIconW(NIM_DELETE, &m_nid);
        if (m_nid.hIcon) {
            DestroyIcon(m_nid.hIcon);
            m_nid.hIcon = nullptr;
        }
    }

    void SaveToFile() {
        int w = m_overlay.GetBackgroundBitmap() ? m_overlay.GetBackgroundBitmap()->GetWidth() : 0;
        int h = m_overlay.GetBackgroundBitmap() ? m_overlay.GetBackgroundBitmap()->GetHeight() : 0;
        if (w == 0 || h == 0) return;

        wchar_t dir[MAX_PATH];
        GetModuleFileName(nullptr, dir, MAX_PATH);
        wchar_t* p = wcsrchr(dir, L'\\');
        if (p) *(p + 1) = 0;
        wcscat_s(dir, L"pics\\");

        CreateDirectory(dir, nullptr);

        SYSTEMTIME st;
        GetLocalTime(&st);
        wchar_t filename[MAX_PATH];
        swprintf_s(filename, L"%s%04d-%02d-%02d(%02d-%02d-%02d).png", dir,
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

        HDC hdcScreen = GetDC(nullptr);
        HDC hdcMem = CreateCompatibleDC(hdcScreen);
        HBITMAP hBmp = CreateCompatibleBitmap(hdcScreen, w, h);
        HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hBmp);

        Gdiplus::Graphics g(hdcMem);
        if (m_overlay.GetBackgroundBitmap()) {
            g.DrawImage(m_overlay.GetBackgroundBitmap(), 0, 0, w, h);
        }
        m_dm.Render(g);

        SelectObject(hdcMem, hOld);

        Gdiplus::Bitmap* bmp = Gdiplus::Bitmap::FromHBITMAP(hBmp, nullptr);
        CLSID pngClsid;
        if (GetEncoderClsid(L"image/png", &pngClsid) >= 0) {
            bmp->Save(filename, &pngClsid, nullptr);
        }
        delete bmp;

        DeleteObject(hBmp);
        DeleteDC(hdcMem);
        ReleaseDC(nullptr, hdcScreen);
    }

    static int GetEncoderClsid(const wchar_t* format, CLSID* pClsid) {
        UINT num = 0, size = 0;
        Gdiplus::GetImageEncodersSize(&num, &size);
        if (size == 0) return -1;
        Gdiplus::ImageCodecInfo* pCodecInfo = (Gdiplus::ImageCodecInfo*)malloc(size);
        if (!pCodecInfo) return -1;
        Gdiplus::GetImageEncoders(num, size, pCodecInfo);
        for (UINT j = 0; j < num; ++j) {
            if (wcscmp(pCodecInfo[j].MimeType, format) == 0) {
                *pClsid = pCodecInfo[j].Clsid;
                free(pCodecInfo);
                return j;
            }
        }
        free(pCodecInfo);
        return -1;
    }
};

HICON CreateCandleIcon() {
    const int size = 64;
    Gdiplus::Bitmap bmp(size, size);
    Gdiplus::Graphics g(&bmp);
    g.Clear(Gdiplus::Color(0, 0, 0, 0));

    int cx = size / 2;
    int wickH = 8;
    int waxH = 30;
    int waxW = 18;

    Gdiplus::Pen wickPen(Gdiplus::Color(255, 50, 50, 50), 3);
    wickPen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
    g.DrawLine(&wickPen, cx, 5, cx, 5 + wickH);

    Gdiplus::SolidBrush flameBrush(Gdiplus::Color(255, 255, 100, 0));
    Gdiplus::GraphicsPath flamePath;
    Gdiplus::PointF p1((float)cx, 5.0f);
    Gdiplus::PointF p2((float)cx + 20.0f, -15.0f);
    Gdiplus::PointF p3((float)cx, -40.0f);
    Gdiplus::PointF p4((float)cx - 20.0f, -15.0f);
    flamePath.AddBezier(p1, p2, p3, p1);
    flamePath.AddBezier(p1, p4, p3, p1);
    flamePath.CloseFigure();
    g.FillPath(&flameBrush, &flamePath);

    Gdiplus::SolidBrush flameCore(Gdiplus::Color(255, 255, 255, 230));
    Gdiplus::GraphicsPath corePath;
    Gdiplus::PointF c1((float)cx, 5.0f);
    Gdiplus::PointF c2((float)cx + 8.0f, -8.0f);
    Gdiplus::PointF c3((float)cx, -22.0f);
    Gdiplus::PointF c4((float)cx - 8.0f, -8.0f);
    corePath.AddBezier(c1, c2, c3, c1);
    corePath.AddBezier(c1, c4, c3, c1);
    corePath.CloseFigure();
    g.FillPath(&flameCore, &corePath);

    Gdiplus::SolidBrush flameOuter(Gdiplus::Color(255, 255, 200, 100));
    Gdiplus::GraphicsPath outerPath;
    Gdiplus::PointF o1((float)cx, 5.0f);
    Gdiplus::PointF o2((float)cx + 28.0f, -10.0f);
    Gdiplus::PointF o3((float)cx, -50.0f);
    Gdiplus::PointF o4((float)cx - 28.0f, -10.0f);
    outerPath.AddBezier(o1, o2, o3, o1);
    outerPath.AddBezier(o1, o4, o3, o1);
    outerPath.CloseFigure();
    g.FillPath(&flameOuter, &outerPath);

    Gdiplus::LinearGradientBrush waxBrush(
        Gdiplus::Point(cx - waxW/2, wickH + 5),
        Gdiplus::Point(cx + waxW/2, wickH + 5),
        Gdiplus::Color(255, 255, 80, 80),
        Gdiplus::Color(255, 180, 30, 30));

    Gdiplus::GraphicsPath waxPath;
    int waxY = wickH + 5;
    int r = 3;
    waxPath.AddArc(cx - waxW/2, waxY, r*2, r*2, 180, 90);
    waxPath.AddArc(cx + waxW/2 - r*2, waxY, r*2, r*2, 270, 90);
    waxPath.AddArc(cx + waxW/2 - r*2, waxY + waxH - r*2, r*2, r*2, 0, 90);
    waxPath.AddArc(cx - waxW/2, waxY + waxH - r*2, r*2, r*2, 90, 90);
    waxPath.CloseFigure();
    g.FillPath(&waxBrush, &waxPath);

    Gdiplus::Pen waxPen(Gdiplus::Color(255, 200, 60, 60), 2);
    g.DrawPath(&waxPen, &waxPath);

    int meltX = cx - waxW/2 + 2;
    Gdiplus::SolidBrush meltBrush(Gdiplus::Color(255, 220, 60, 60));
    g.FillEllipse(&meltBrush, meltX, waxY, 6, 6);

    HICON hIcon = NULL;
    bmp.GetHICON(&hIcon);
    return hIcon;
}

static LRESULT CALLBACK MsgWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    App& app = App::Instance();

    switch (msg) {
    case WM_HOTKEY:
        if (wp == ID_HOTKEY_TOGGLE) {
            app.Toggle();
        }
        return 0;

    case WM_TRAYICON:
        if (LOWORD(lp) == WM_RBUTTONUP) {
            app.ShowTrayMenu();
        } else if (LOWORD(lp) == WM_LBUTTONDBLCLK) {
            app.Toggle();
        }
        return 0;

    case WM_COMMAND:
        app.HandleCommand(LOWORD(wp));
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int) {
    HANDLE hMutex = CreateMutex(nullptr, TRUE, L"RedCandler_SingleInstance_Mutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND hExistingWnd = FindWindow(L"RedCandlerMsgWnd", nullptr);
        if (hExistingWnd) {
            SendMessage(hExistingWnd, WM_HOTKEY, ID_HOTKEY_TOGGLE, 0);
        }
        return 0;
    }

    Gdiplus::GdiplusStartupInput gdiplusInput;
    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusInput, nullptr);

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MsgWndProc;
    wc.hInstance = hInst;
    wc.hIcon = CreateCandleIcon();
    wc.lpszClassName = L"RedCandlerMsgWnd";
    RegisterClassEx(&wc);

    HWND hMsgWnd = CreateWindow(L"RedCandlerMsgWnd", L"RedCandler",
        0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, hInst, nullptr);

    App& app = App::Instance();
    if (!app.Init(hInst, hMsgWnd)) {
        MessageBox(nullptr, L"Failed to initialize RedCandler.", L"Error",
            MB_OK | MB_ICONERROR);
        Gdiplus::GdiplusShutdown(gdiplusToken);
        return -1;
    }

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    app.Cleanup();
    Gdiplus::GdiplusShutdown(gdiplusToken);
    CloseHandle(hMutex);
    return (int)msg.wParam;
}
