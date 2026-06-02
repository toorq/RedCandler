#pragma once

#include <windows.h>
#include <gdiplus.h>
#include <vector>

enum class ToolType {
    Pen,
    Line,
    Arrow,
    Rectangle,
    Ellipse,
    Eraser,
    Highlighter
};

struct DrawOp {
    ToolType tool;
    Gdiplus::Color color;
    float width;
    std::vector<Gdiplus::Point> points;
    Gdiplus::Point start;
    Gdiplus::Point end;
};

class DrawingManager {
public:
    DrawingManager();
    ~DrawingManager();

    void SetTool(ToolType t);
    ToolType GetTool() const;

    void SetColor(const Gdiplus::Color& c);
    Gdiplus::Color GetColor() const;

    void SetWidth(float w);
    float GetWidth() const;

    void SetBackground(Gdiplus::Bitmap* bg);

    void BeginDraw(int x, int y);
    void ContinueDraw(int x, int y);
    void EndDraw(int x, int y);
    bool IsDrawing() const;

    void Undo();
    void Clear();
    bool HasOperations() const;

    void Render(Gdiplus::Graphics& g);

private:
    ToolType m_tool = ToolType::Pen;
    Gdiplus::Color m_color = Gdiplus::Color(255, 255, 0, 0);
    float m_width = 3.0f;

    Gdiplus::Bitmap* m_bgBitmap = nullptr;

    std::vector<DrawOp> m_ops;
    DrawOp m_cur;
    bool m_drawing = false;

    void RenderOp(Gdiplus::Graphics& g, const DrawOp& op);
    void DrawArrowHead(Gdiplus::Graphics& g, const Gdiplus::Point& from,
                       const Gdiplus::Point& to, const Gdiplus::Color& color, float width);
};
