#include "drawing_manager.h"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

DrawingManager::DrawingManager() {}

DrawingManager::~DrawingManager() {}

void DrawingManager::SetTool(ToolType t) { m_tool = t; }
ToolType DrawingManager::GetTool() const { return m_tool; }

void DrawingManager::SetColor(const Gdiplus::Color& c) { m_color = c; }
Gdiplus::Color DrawingManager::GetColor() const { return m_color; }

void DrawingManager::SetWidth(float w) { m_width = w; }
float DrawingManager::GetWidth() const { return m_width; }

void DrawingManager::SetBackground(Gdiplus::Bitmap* bg) { m_bgBitmap = bg; }

bool DrawingManager::IsDrawing() const { return m_drawing; }

void DrawingManager::BeginDraw(int x, int y) {
    m_drawing = true;
    m_cur.tool = m_tool;
    m_cur.color = m_color;
    m_cur.width = m_width;
    m_cur.start = Gdiplus::Point(x, y);
    m_cur.end = Gdiplus::Point(x, y);
    m_cur.points.clear();
    m_cur.points.push_back(Gdiplus::Point(x, y));

    if (m_tool == ToolType::Highlighter) {
        m_cur.width = std::max(m_width * 4.0f, 16.0f);
        BYTE a = 80;
        m_cur.color = Gdiplus::Color(a, m_color.GetRed(), m_color.GetGreen(), m_color.GetBlue());
    }
}

void DrawingManager::ContinueDraw(int x, int y) {
    if (!m_drawing) return;
    m_cur.end = Gdiplus::Point(x, y);
    m_cur.points.push_back(Gdiplus::Point(x, y));
}

void DrawingManager::EndDraw(int x, int y) {
    if (!m_drawing) return;
    m_drawing = false;
    m_cur.end = Gdiplus::Point(x, y);
    if (!m_cur.points.empty()) {
        m_cur.points.back() = Gdiplus::Point(x, y);
    }
    m_ops.push_back(m_cur);
    m_cur.points.clear();
}

void DrawingManager::Undo() {
    if (!m_ops.empty()) {
        m_ops.pop_back();
    }
}

void DrawingManager::Clear() {
    m_ops.clear();
}

bool DrawingManager::HasOperations() const {
    return !m_ops.empty();
}

void DrawingManager::Render(Gdiplus::Graphics& g) {
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    for (const auto& op : m_ops) {
        RenderOp(g, op);
    }

    if (m_drawing) {
        RenderOp(g, m_cur);
    }
}

void DrawingManager::RenderOp(Gdiplus::Graphics& g, const DrawOp& op) {
    if (op.tool == ToolType::Eraser) {
        if (!m_bgBitmap) return;

        float eraserW = op.width + 10.0f;

        Gdiplus::TextureBrush texBrush(m_bgBitmap);
        Gdiplus::Pen erasePen(&texBrush, eraserW);
        erasePen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
        erasePen.SetLineJoin(Gdiplus::LineJoinRound);

        if (op.points.size() >= 2) {
            g.DrawLines(&erasePen, op.points.data(), (INT)op.points.size());
        } else if (op.points.size() == 1) {
            float r = eraserW / 2.0f;
            g.FillEllipse(&texBrush,
                (float)(op.points[0].X) - r,
                (float)(op.points[0].Y) - r,
                eraserW, eraserW);
        }
        return;
    }

    Gdiplus::Pen pen(op.color, op.width);
    pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
    pen.SetLineJoin(Gdiplus::LineJoinRound);

    switch (op.tool) {
    case ToolType::Pen:
    case ToolType::Highlighter: {
        if (op.points.size() >= 2) {
            g.DrawLines(&pen, op.points.data(), (INT)op.points.size());
        } else if (op.points.size() == 1) {
            Gdiplus::SolidBrush brush(op.color);
            g.FillEllipse(&brush,
                (float)(op.points[0].X) - op.width / 2.0f,
                (float)(op.points[0].Y) - op.width / 2.0f,
                op.width, op.width);
        }
        break;
    }
    case ToolType::Line: {
        g.DrawLine(&pen, op.start, op.end);
        break;
    }
    case ToolType::Arrow: {
        g.DrawLine(&pen, op.start, op.end);
        DrawArrowHead(g, op.start, op.end, op.color, op.width);
        break;
    }
    case ToolType::Rectangle: {
        int x = (std::min)(op.start.X, op.end.X);
        int y = (std::min)(op.start.Y, op.end.Y);
        int w = abs(op.end.X - op.start.X);
        int h = abs(op.end.Y - op.start.Y);
        g.DrawRectangle(&pen, x, y, w, h);
        break;
    }
    case ToolType::Ellipse: {
        int x = (std::min)(op.start.X, op.end.X);
        int y = (std::min)(op.start.Y, op.end.Y);
        int w = abs(op.end.X - op.start.X);
        int h = abs(op.end.Y - op.start.Y);
        g.DrawEllipse(&pen, x, y, w, h);
        break;
    }
    default:
        break;
    }
}

void DrawingManager::DrawArrowHead(Gdiplus::Graphics& g, const Gdiplus::Point& from,
                                    const Gdiplus::Point& to,
                                    const Gdiplus::Color& color, float width) {
    double dx = to.X - from.X;
    double dy = to.Y - from.Y;
    double len = sqrt(dx * dx + dy * dy);
    if (len < 1.0) return;

    double angle = atan2(dy, dx);
    double arrowLen = (std::max)(width * 3.0, 14.0);

    double a1 = angle + M_PI * 5.0 / 6.0;
    double a2 = angle - M_PI * 5.0 / 6.0;

    Gdiplus::Point p1(
        to.X + (int)(arrowLen * cos(a1)),
        to.Y + (int)(arrowLen * sin(a1)));
    Gdiplus::Point p2(
        to.X + (int)(arrowLen * cos(a2)),
        to.Y + (int)(arrowLen * sin(a2)));

    Gdiplus::GraphicsPath path;
    path.AddLine(to, p1);
    path.AddLine(p1, p2);
    path.CloseFigure();

    Gdiplus::SolidBrush brush(color);
    g.FillPath(&brush, &path);
}
