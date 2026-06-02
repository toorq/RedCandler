#include "toolbar_window.h"
#include "resource.h"
#include <windowsx.h>

const wchar_t* ToolbarWindow::CLASS_NAME = L"RedCandlerToolbar";

ToolbarWindow::ToolbarWindow() {}

ToolbarWindow::~ToolbarWindow() {}

ToolbarWindow* ToolbarWindow::GetThis(HWND hwnd) {
    return reinterpret_cast<ToolbarWindow*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));
}

bool ToolbarWindow::Create(HINSTANCE hInst, HWND hCmdTarget, HWND hOwner) {
    m_hInst = hInst;
    m_hCmdTarget = hCmdTarget;

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_HAND);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = CLASS_NAME;
    RegisterClassEx(&wc);

    BuildButtons();

    int totalW = PADDING;
    if (!m_btns.empty()) {
        totalW = m_btns.back().rect.right + PADDING;
    }

    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int x = (screenW - totalW) / 2;
    int y = 10;

    DWORD exStyle = WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE;
    DWORD style = WS_POPUP;

    m_hwnd = CreateWindowEx(exStyle, CLASS_NAME, L"RedCandlerToolbar",
        style, x, y, totalW, TB_HEIGHT, nullptr, nullptr, hInst, this);

    if (!m_hwnd) return false;

    SetWindowLongPtr(m_hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
    return true;
}

void ToolbarWindow::Destroy() {
    if (m_hwnd) {
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
}

void ToolbarWindow::Show() {
    ShowWindow(m_hwnd, SW_SHOWNOACTIVATE);
    SetWindowPos(m_hwnd, HWND_TOPMOST, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    InvalidateRect(m_hwnd, nullptr, FALSE);
    UpdateWindow(m_hwnd);
}

void ToolbarWindow::Hide() {
    ShowWindow(m_hwnd, SW_HIDE);
}

void ToolbarWindow::RepositionToMonitor(int screenX, int screenY, int screenW) {
    RECT rc;
    GetWindowRect(m_hwnd, &rc);
    int totalW = rc.right - rc.left;
    int x = screenX + (screenW - totalW) / 2;
    int y = screenY + 10;
    SetWindowPos(m_hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void ToolbarWindow::BuildButtons() {
    m_btns.clear();
    int x = PADDING;
    int y = (TB_HEIGHT - BTN_SIZE) / 2;

    struct Def { int id; const wchar_t* label; int group; };
    Def tools[] = {
        { ID_TOOL_PEN,        L"Pen",   1 },
        { ID_TOOL_LINE,       L"Line",  1 },
        { ID_TOOL_ARROW,      L"Arrow", 1 },
        { ID_TOOL_RECT,       L"Rect",  1 },
        { ID_TOOL_ELLIPSE,    L"Oval",  1 },
        { ID_TOOL_HIGHLIGHTER,L"High",  1 },
        { ID_TOOL_ERASER,     L"Erase", 1 },
    };

    for (auto& d : tools) {
        m_btns.push_back({ {x, y, x + BTN_SIZE, y + BTN_SIZE}, d.id, d.label, d.group });
        x += BTN_SIZE + 1;
    }

    x += SEP_WIDTH;

    Def colors[] = {
        { ID_COLOR_RED,    L"R", 2 },
        { ID_COLOR_GREEN,  L"G", 2 },
        { ID_COLOR_BLUE,   L"B", 2 },
        { ID_COLOR_YELLOW, L"Y", 2 },
        { ID_COLOR_WHITE,  L"W", 2 },
        { ID_COLOR_CYAN,   L"C", 2 },
    };

    int cy = (TB_HEIGHT - COLOR_SIZE) / 2;
    for (auto& d : colors) {
        m_btns.push_back({ {x, cy, x + COLOR_SIZE, cy + COLOR_SIZE}, d.id, d.label, d.group });
        x += COLOR_SIZE + 1;
    }

    x += SEP_WIDTH;

    Def widths[] = {
        { ID_WIDTH_1, L"1", 3 },
        { ID_WIDTH_3, L"3", 3 },
        { ID_WIDTH_5, L"5", 3 },
        { ID_WIDTH_8, L"8", 3 },
    };

    for (auto& d : widths) {
        m_btns.push_back({ {x, y, x + BTN_SIZE, y + BTN_SIZE}, d.id, d.label, d.group });
        x += BTN_SIZE + 1;
    }

    x += SEP_WIDTH;

    Def actions[] = {
        { ID_ACTION_UNDO,  L"Undo", 0 },
        { ID_ACTION_CLEAR, L"Clear", 0 },
        { ID_ACTION_SAVE,  L"Save", 0 },
        { ID_ACTION_CLOSE, L"X",    0 },
    };

    for (auto& d : actions) {
        m_btns.push_back({ {x, y, x + BTN_SIZE, y + BTN_SIZE}, d.id, d.label, d.group });
        x += BTN_SIZE + 1;
    }
}

void ToolbarWindow::Paint(HDC hdc) {
    RECT rc;
    GetClientRect(m_hwnd, &rc);

    Gdiplus::Graphics g(hdc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    Gdiplus::SolidBrush bgBrush(Gdiplus::Color(240, 45, 45, 48));
    Gdiplus::GraphicsPath bgPath;
    int r = 6;
    bgPath.AddArc(rc.left, rc.top, r * 2, r * 2, 180, 90);
    bgPath.AddArc(rc.right - r * 2, rc.top, r * 2, r * 2, 270, 90);
    bgPath.AddArc(rc.right - r * 2, rc.bottom - r * 2, r * 2, r * 2, 0, 90);
    bgPath.AddArc(rc.left, rc.bottom - r * 2, r * 2, r * 2, 90, 90);
    bgPath.CloseFigure();
    g.FillPath(&bgBrush, &bgPath);

    Gdiplus::Pen borderPen(Gdiplus::Color(255, 80, 80, 80));
    g.DrawPath(&borderPen, &bgPath);

    POINT mp;
    GetCursorPos(&mp);
    ScreenToClient(m_hwnd, &mp);

    for (int i = 0; i < (int)m_btns.size(); i++) {
        bool hover = PtInRect(&m_btns[i].rect, mp) != 0;
        bool active = false;

        if (m_btns[i].groupId == 1) {
            ToolType t = ToolType::Pen;
            switch (m_btns[i].id) {
            case ID_TOOL_PEN:        t = ToolType::Pen; break;
            case ID_TOOL_LINE:       t = ToolType::Line; break;
            case ID_TOOL_ARROW:      t = ToolType::Arrow; break;
            case ID_TOOL_RECT:       t = ToolType::Rectangle; break;
            case ID_TOOL_ELLIPSE:    t = ToolType::Ellipse; break;
            case ID_TOOL_HIGHLIGHTER:t = ToolType::Highlighter; break;
            case ID_TOOL_ERASER:     t = ToolType::Eraser; break;
            }
            active = (m_selTool == t);
        } else if (m_btns[i].groupId == 3) {
            float w = 0;
            switch (m_btns[i].id) {
            case ID_WIDTH_1: w = 1; break;
            case ID_WIDTH_3: w = 3; break;
            case ID_WIDTH_5: w = 5; break;
            case ID_WIDTH_8: w = 8; break;
            }
            active = (m_selWidth == w);
        }

        DrawButton(g, m_btns[i], hover, active);
    }
}

void ToolbarWindow::DrawButton(Gdiplus::Graphics& g, const TbBtn& btn, bool hover, bool active) {
    Gdiplus::Rect r(btn.rect.left, btn.rect.top,
        btn.rect.right - btn.rect.left, btn.rect.bottom - btn.rect.top);

    if (btn.groupId == 2) {
        Gdiplus::Color c;
        switch (btn.id) {
        case ID_COLOR_RED:    c = Gdiplus::Color(255, 255, 0, 0); break;
        case ID_COLOR_GREEN:  c = Gdiplus::Color(255, 0, 200, 0); break;
        case ID_COLOR_BLUE:   c = Gdiplus::Color(255, 0, 100, 255); break;
        case ID_COLOR_YELLOW: c = Gdiplus::Color(255, 255, 255, 0); break;
        case ID_COLOR_WHITE:  c = Gdiplus::Color(255, 255, 255, 255); break;
        case ID_COLOR_CYAN:   c = Gdiplus::Color(255, 0, 255, 255); break;
        default: c = Gdiplus::Color(255, 128, 128, 128); break;
        }

        Gdiplus::SolidBrush brush(c);
        g.FillEllipse(&brush, r);

        bool selColor = (m_selColor.GetRed() == c.GetRed() &&
                         m_selColor.GetGreen() == c.GetGreen() &&
                         m_selColor.GetBlue() == c.GetBlue());

        if (selColor) {
            Gdiplus::Pen selPen(Gdiplus::Color(255, 0, 122, 204), 2.5f);
            g.DrawEllipse(&selPen, Gdiplus::Rect(r.X - 2, r.Y - 2, r.Width + 4, r.Height + 4));
        } else if (hover) {
            Gdiplus::Pen hovPen(Gdiplus::Color(200, 200, 200, 200), 1.0f);
            g.DrawEllipse(&hovPen, r);
        }
        return;
    }

    Gdiplus::Color bgColor;
    if (active) {
        bgColor = Gdiplus::Color(255, 0, 122, 204);
    } else if (hover) {
        bgColor = Gdiplus::Color(255, 62, 62, 66);
    } else {
        bgColor = Gdiplus::Color(0, 0, 0, 0);
    }

    if (bgColor.GetAlpha() > 0) {
        Gdiplus::SolidBrush bgBrush(bgColor);
        Gdiplus::GraphicsPath btnPath;
        int cr = 4;
        Gdiplus::Rect br(r.X, r.Y, r.Width, r.Height);
        btnPath.AddArc(br.X, br.Y, cr * 2, cr * 2, 180, 90);
        btnPath.AddArc(br.X + br.Width - cr * 2, br.Y, cr * 2, cr * 2, 270, 90);
        btnPath.AddArc(br.X + br.Width - cr * 2, br.Y + br.Height - cr * 2, cr * 2, cr * 2, 0, 90);
        btnPath.AddArc(br.X, br.Y + br.Height - cr * 2, cr * 2, cr * 2, 90, 90);
        btnPath.CloseFigure();
        g.FillPath(&bgBrush, &btnPath);
    }

    if (btn.groupId == 3) {
        float w = 0;
        switch (btn.id) {
        case ID_WIDTH_1: w = 1; break;
        case ID_WIDTH_3: w = 3; break;
        case ID_WIDTH_5: w = 5; break;
        case ID_WIDTH_8: w = 8; break;
        }
        Gdiplus::Pen linePen(Gdiplus::Color(255, 220, 220, 220), w);
        int cy = r.Y + r.Height / 2;
        g.DrawLine(&linePen, r.X + 6, cy, r.X + r.Width - 6, cy);
        return;
    }

    Gdiplus::Font font(L"Segoe UI", 9.0f);
    Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 220, 220, 220));
    Gdiplus::StringFormat sf;
    sf.SetAlignment(Gdiplus::StringAlignmentCenter);
    sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);
    g.DrawString(btn.label, -1, &font,
        Gdiplus::RectF((float)r.X, (float)r.Y, (float)r.Width, (float)r.Height),
        &sf, &textBrush);
}

int ToolbarWindow::HitTest(int x, int y) {
    for (int i = 0; i < (int)m_btns.size(); i++) {
        if (PtInRect(&m_btns[i].rect, { x, y })) return i;
    }
    return -1;
}

void ToolbarWindow::OnClick(int btnId) {
    switch (btnId) {
    case ID_TOOL_PEN:        m_selTool = ToolType::Pen; break;
    case ID_TOOL_LINE:       m_selTool = ToolType::Line; break;
    case ID_TOOL_ARROW:      m_selTool = ToolType::Arrow; break;
    case ID_TOOL_RECT:       m_selTool = ToolType::Rectangle; break;
    case ID_TOOL_ELLIPSE:    m_selTool = ToolType::Ellipse; break;
    case ID_TOOL_HIGHLIGHTER:m_selTool = ToolType::Highlighter; break;
    case ID_TOOL_ERASER:     m_selTool = ToolType::Eraser; break;

    case ID_COLOR_RED:    m_selColor = Gdiplus::Color(255, 255, 0, 0); break;
    case ID_COLOR_GREEN:  m_selColor = Gdiplus::Color(255, 0, 200, 0); break;
    case ID_COLOR_BLUE:   m_selColor = Gdiplus::Color(255, 0, 100, 255); break;
    case ID_COLOR_YELLOW: m_selColor = Gdiplus::Color(255, 255, 255, 0); break;
    case ID_COLOR_WHITE:  m_selColor = Gdiplus::Color(255, 255, 255, 255); break;
    case ID_COLOR_CYAN:   m_selColor = Gdiplus::Color(255, 0, 255, 255); break;

    case ID_WIDTH_1: m_selWidth = 1; break;
    case ID_WIDTH_3: m_selWidth = 3; break;
    case ID_WIDTH_5: m_selWidth = 5; break;
    case ID_WIDTH_8: m_selWidth = 8; break;
    }

    PostMessage(m_hCmdTarget, WM_COMMAND, btnId, 0);
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

LRESULT CALLBACK ToolbarWindow::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    ToolbarWindow* self = GetThis(hwnd);

    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (self) self->Paint(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return TRUE;

    case WM_LBUTTONDOWN: {
        if (!self) break;
        int x = GET_X_LPARAM(lp);
        int y = GET_Y_LPARAM(lp);
        int idx = self->HitTest(x, y);
        if (idx >= 0) {
            self->OnClick(self->m_btns[idx].id);
        } else {
            self->m_dragging = true;
            self->m_dragStart = { x, y };
            SetCapture(hwnd);
        }
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!self) break;
        if (self->m_dragging) {
            POINT pt = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            RECT rc;
            GetWindowRect(hwnd, &rc);
            int nx = rc.left + pt.x - self->m_dragStart.x;
            int ny = rc.top + pt.y - self->m_dragStart.y;
            SetWindowPos(hwnd, nullptr, nx, ny, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
        } else {
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        if (!self) break;
        if (self->m_dragging) {
            self->m_dragging = false;
            ReleaseCapture();
        }
        return 0;
    }
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    }

    return DefWindowProc(hwnd, msg, wp, lp);
}
