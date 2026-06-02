#include "overlay_window.h"
#include "resource.h"
#include <windowsx.h>

const wchar_t* OverlayWindow::CLASS_NAME = L"RedCandlerOverlay";

OverlayWindow::OverlayWindow() {}

OverlayWindow::~OverlayWindow() {
    FreeBitmap();
    delete m_bgBitmap;
    m_bgBitmap = nullptr;
}

OverlayWindow* OverlayWindow::GetThis(HWND hwnd) {
    return reinterpret_cast<OverlayWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
}

bool OverlayWindow::Create(HINSTANCE hInst, DrawingManager* dm) {
    m_dm = dm;

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_CROSS);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = CLASS_NAME;
    RegisterClassEx(&wc);

    m_screenX = 0;
    m_screenY = 0;
    m_screenW = GetSystemMetrics(SM_CXSCREEN);
    m_screenH = GetSystemMetrics(SM_CYSCREEN);

    DWORD exStyle = WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    DWORD style = WS_POPUP;

    m_hwnd = CreateWindowEx(
        exStyle, CLASS_NAME, L"RedCandlerOverlay",
        style,
        m_screenX, m_screenY, m_screenW, m_screenH,
        nullptr, nullptr, hInst, this);

    if (!m_hwnd) return false;

    SetWindowLongPtr(m_hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

    if (!CreateBitmap()) return false;

    return true;
}

void OverlayWindow::Destroy() {
    if (m_hwnd) {
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
}

void OverlayWindow::CaptureCurrentMonitor() {
    delete m_bgBitmap;
    m_bgBitmap = nullptr;

    POINT cursorPos;
    GetCursorPos(&cursorPos);

    HMONITOR hMonitor = MonitorFromPoint(cursorPos, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    GetMonitorInfo(hMonitor, &mi);

    m_screenX = mi.rcMonitor.left;
    m_screenY = mi.rcMonitor.top;
    m_screenW = mi.rcMonitor.right - mi.rcMonitor.left;
    m_screenH = mi.rcMonitor.bottom - mi.rcMonitor.top;

    if (m_bmpW != m_screenW || m_bmpH != m_screenH) {
        FreeBitmap();
        CreateBitmap();
    }

    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    HBITMAP hBmp = CreateCompatibleBitmap(hdcScreen, m_screenW, m_screenH);
    HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hBmp);

    BitBlt(hdcMem, 0, 0, m_screenW, m_screenH,
        hdcScreen, m_screenX, m_screenY, SRCCOPY);

    m_bgBitmap = Gdiplus::Bitmap::FromHBITMAP(hBmp, nullptr);

    SelectObject(hdcMem, hOld);
    DeleteObject(hBmp);
    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);
}

void OverlayWindow::Show() {
    SetWindowPos(m_hwnd, HWND_TOPMOST,
        m_screenX, m_screenY, m_screenW, m_screenH,
        SWP_SHOWWINDOW | SWP_NOACTIVATE);
    UpdateDisplay();
}

void OverlayWindow::Hide() {
    ShowWindow(m_hwnd, SW_HIDE);
}

bool OverlayWindow::CreateBitmap() {
    HDC hdcScreen = GetDC(nullptr);
    m_hdcMem = CreateCompatibleDC(hdcScreen);

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = m_screenW;
    bmi.bmiHeader.biHeight = -m_screenH;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    m_hBitmap = CreateDIBSection(m_hdcMem, &bmi, DIB_RGB_COLORS, &m_pBits, nullptr, 0);
    if (!m_hBitmap) {
        DeleteDC(m_hdcMem);
        m_hdcMem = nullptr;
        ReleaseDC(nullptr, hdcScreen);
        return false;
    }

    SelectObject(m_hdcMem, m_hBitmap);
    m_bmpW = m_screenW;
    m_bmpH = m_screenH;

    ReleaseDC(nullptr, hdcScreen);
    return true;
}

void OverlayWindow::FreeBitmap() {
    if (m_hBitmap) {
        DeleteObject(m_hBitmap);
        m_hBitmap = nullptr;
    }
    if (m_hdcMem) {
        DeleteDC(m_hdcMem);
        m_hdcMem = nullptr;
    }
    m_pBits = nullptr;
    m_bmpW = 0;
    m_bmpH = 0;
}

void OverlayWindow::UpdateDisplay() {
    if (!m_hwnd || !m_hdcMem || !m_hBitmap) return;

    {
        Gdiplus::Graphics g(m_hdcMem);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

        if (m_bgBitmap) {
            g.DrawImage(m_bgBitmap, 0, 0, m_bmpW, m_bmpH);
        } else {
            Gdiplus::SolidBrush black(Gdiplus::Color(255, 0, 0, 0));
            g.FillRectangle(&black, 0, 0, m_bmpW, m_bmpH);
        }

        m_dm->Render(g);
    }

    HDC hdcScreen = GetDC(nullptr);
    POINT ptDst = { m_screenX, m_screenY };
    POINT ptSrc = { 0, 0 };
    SIZE sz = { m_bmpW, m_bmpH };
    BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(m_hwnd, hdcScreen, &ptDst, &sz,
        m_hdcMem, &ptSrc, 0, &blend, ULW_ALPHA);
    ReleaseDC(nullptr, hdcScreen);
}

LRESULT CALLBACK OverlayWindow::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    OverlayWindow* self = GetThis(hwnd);

    switch (msg) {
    case WM_LBUTTONDOWN: {
        if (!self) break;
        int x = GET_X_LPARAM(lp);
        int y = GET_Y_LPARAM(lp);
        self->m_dm->BeginDraw(x, y);
        SetCapture(hwnd);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!self) break;
        if (self->m_dm->IsDrawing()) {
            int x = GET_X_LPARAM(lp);
            int y = GET_Y_LPARAM(lp);
            self->m_dm->ContinueDraw(x, y);
            self->UpdateDisplay();
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        if (!self) break;
        if (self->m_dm->IsDrawing()) {
            int x = GET_X_LPARAM(lp);
            int y = GET_Y_LPARAM(lp);
            self->m_dm->EndDraw(x, y);
            ReleaseCapture();
            self->UpdateDisplay();
        }
        return 0;
    }
    case WM_SETCURSOR: {
        if (self && LOWORD(lp) == HTCLIENT) {
            SetCursor(LoadCursor(nullptr, IDC_CROSS));
            return TRUE;
        }
        break;
    }
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    }

    return DefWindowProc(hwnd, msg, wp, lp);
}
