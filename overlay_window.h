#pragma once

#include <windows.h>
#include <gdiplus.h>
#include "drawing_manager.h"

class OverlayWindow {
public:
    OverlayWindow();
    ~OverlayWindow();

    bool Create(HINSTANCE hInst, DrawingManager* dm);
    void Destroy();
    void Show();
    void Hide();
    void UpdateDisplay();
    HWND GetHwnd() const { return m_hwnd; }
    Gdiplus::Bitmap* GetBackgroundBitmap() const { return m_bgBitmap; }

    void CaptureCurrentMonitor();

    int GetScreenX() const { return m_screenX; }
    int GetScreenY() const { return m_screenY; }
    int GetScreenW() const { return m_screenW; }
    int GetScreenH() const { return m_screenH; }

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

private:
    HWND m_hwnd = nullptr;
    DrawingManager* m_dm = nullptr;

    HBITMAP m_hBitmap = nullptr;
    HDC m_hdcMem = nullptr;
    void* m_pBits = nullptr;
    int m_bmpW = 0;
    int m_bmpH = 0;

    int m_screenX = 0;
    int m_screenY = 0;
    int m_screenW = 0;
    int m_screenH = 0;

    Gdiplus::Bitmap* m_bgBitmap = nullptr;

    bool CreateBitmap();
    void FreeBitmap();

    static const wchar_t* CLASS_NAME;
    static OverlayWindow* GetThis(HWND hwnd);
};
