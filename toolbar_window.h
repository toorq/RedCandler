#pragma once

#include <windows.h>
#include <gdiplus.h>
#include <vector>
#include "drawing_manager.h"

struct TbBtn {
    RECT rect;
    int id;
    const wchar_t* label;
    int groupId;
};

class ToolbarWindow {
public:
    ToolbarWindow();
    ~ToolbarWindow();

    bool Create(HINSTANCE hInst, HWND hCmdTarget, HWND hOwner);
    void Destroy();
    void Show();
    void Hide();
    HWND GetHwnd() const { return m_hwnd; }

    ToolType GetSelectedTool() const { return m_selTool; }
    Gdiplus::Color GetSelectedColor() const { return m_selColor; }
    float GetSelectedWidth() const { return m_selWidth; }

    void SetSelectedTool(ToolType t) { m_selTool = t; }
    void SetSelectedColor(const Gdiplus::Color& c) { m_selColor = c; }
    void SetSelectedWidth(float w) { m_selWidth = w; }

    void RepositionToMonitor(int screenX, int screenY, int screenW);

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

private:
    HWND m_hwnd = nullptr;
    HWND m_hCmdTarget = nullptr;
    HINSTANCE m_hInst = nullptr;

    ToolType m_selTool = ToolType::Pen;
    Gdiplus::Color m_selColor = Gdiplus::Color(255, 255, 0, 0);
    float m_selWidth = 3.0f;

    std::vector<TbBtn> m_btns;

    bool m_dragging = false;
    POINT m_dragStart = {};

    static const int TB_HEIGHT = 42;
    static const int BTN_SIZE = 34;
    static const int COLOR_SIZE = 22;
    static const int PADDING = 4;
    static const int SEP_WIDTH = 8;

    static const wchar_t* CLASS_NAME;
    static ToolbarWindow* GetThis(HWND hwnd);

    void BuildButtons();
    void Paint(HDC hdc);
    void DrawButton(Gdiplus::Graphics& g, const TbBtn& btn, bool hover, bool active);
    int HitTest(int x, int y);
    void OnClick(int btnId);
};
