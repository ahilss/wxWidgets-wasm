/////////////////////////////////////////////////////////////////////////////
// Name:        wx/wasm/graphics.cpp
// Purpose:     wxGraphicsContext implementation
// Author:      Adam Hilss
// Copyright:   (c) 2022 Adam Hilss
// Licence:     LGPL v2
/////////////////////////////////////////////////////////////////////////////

#include "wx/wxprec.h"

#include <cmath>

#include "wx/dc.h"
#include "wx/dcclient.h"
#include "wx/dcmemory.h"
#include "wx/graphics.h"

#include "wx/private/graphics.h"

#include <emscripten.h>

void SetBrushForGraphicsContext(const wxBrush& brush, int contextId)
{
    int bitmapId = -1;

    if (brush.GetStyle() == wxBRUSHSTYLE_STIPPLE)
    {
        wxBitmap *stippleBitmap = brush.GetStipple();
        wxASSERT_MSG(stippleBitmap != NULL, "stipple brush without bitmap");

        stippleBitmap->SyncToJs();
        bitmapId = stippleBitmap->GetJavascriptId();
    }

    EM_ASM({
        setBrush($0, $1, $2);
    }, contextId, brush.GetColour().GetRGBA(), bitmapId);
}

enum HTML5LineJoin
{
    HTML5_LINE_JOIN_ROUND = 0,
    HTML5_LINE_JOIN_BEVEL = 1,
    HTML5_LINE_JOIN_MITER = 2
};

enum HTML5LineCap
{
    HTML5_LINE_CAP_BUTT = 0,
    HTML5_LINE_CAP_ROUND = 1,
    HTML5_LINE_CAP_SQUARE = 2
};

HTML5LineJoin wxPenJoinToHTML5LineJoin(wxPenJoin penJoin)
{
    switch (penJoin)
    {
        case wxJOIN_BEVEL:
            return HTML5_LINE_JOIN_BEVEL;
            break;
        case wxJOIN_MITER:
            return HTML5_LINE_JOIN_MITER;
            break;
        case wxJOIN_ROUND:
            return HTML5_LINE_JOIN_ROUND;
            break;
        default:
            wxFAIL_MSG(wxT("Invalid pen join"));
            return HTML5_LINE_JOIN_ROUND;
            break;
    }
}

HTML5LineCap wxPenCapToHTML5LineCap(wxPenCap penCap)
{
    switch (penCap)
    {
        case wxCAP_ROUND:
            return HTML5_LINE_CAP_ROUND;
            break;
        case wxCAP_PROJECTING:
            return HTML5_LINE_CAP_SQUARE;
            break;
        case wxCAP_BUTT:
            return HTML5_LINE_CAP_BUTT;
            break;
        default:
            wxFAIL_MSG(wxT("Invalid pen cap"));
            return HTML5_LINE_CAP_ROUND;
            break;
    }
}

void SetPenForGraphicsContext(const wxPen& pen, int contextId)
{
    int bitmapId = -1;

    if (pen.GetStyle() == wxPENSTYLE_STIPPLE)
    {
        wxBitmap *stippleBitmap = pen.GetStipple();
        wxASSERT_MSG(stippleBitmap != NULL, "stipple pen without bitmap");

        stippleBitmap->SyncToJs();
        bitmapId = stippleBitmap->GetJavascriptId();
    }

    EM_ASM({
        setPen($0, $1, $2, $3, $4, $5, $6, $7);
    }, contextId,
       pen.GetColour().GetRGBA(),
       pen.GetWidth(),
       wxPenJoinToHTML5LineJoin(pen.GetJoin()),
       wxPenCapToHTML5LineCap(pen.GetCap()),
       pen.GetDashCount(),
       pen.GetDash(),
       bitmapId);
}

class wxWasmBrushData : public wxGraphicsObjectRefData
{
public:
    wxWasmBrushData(wxGraphicsRenderer* renderer)
        : wxGraphicsObjectRefData(renderer)
    {
    }

    wxWasmBrushData(wxGraphicsRenderer* renderer, const wxBrush& brush)
        : wxGraphicsObjectRefData(renderer),
          m_brush(brush)
    {
    }

    const wxBrush& GetBrush() const
    {
        return m_brush;
    }

private:
    wxBrush m_brush;

    wxDECLARE_NO_COPY_CLASS(wxWasmBrushData);
};

class wxWasmPenData : public wxGraphicsObjectRefData
{
public:
    wxWasmPenData(wxGraphicsRenderer* renderer, const wxGraphicsPenInfo& info)
        : wxGraphicsObjectRefData(renderer),
          m_pen(CreatePenFromInfo(info))
    {
    }

    const wxPen& GetPen() const
    {
        return m_pen;
    }

private:
    static wxPen CreatePenFromInfo(const wxGraphicsPenInfo& info)
    {
        wxPen pen(info.GetColour(), info.GetWidth(), info.GetStyle());
        pen.SetDashes(info.GetDashCount(), info.GetDash());
        pen.SetJoin(info.GetJoin());
        pen.SetCap(info.GetCap());
        switch (info.GetStyle())
        {
            case wxPENSTYLE_STIPPLE:
            case wxPENSTYLE_STIPPLE_MASK:
            case wxPENSTYLE_STIPPLE_MASK_OPAQUE:
            {
                pen.SetStipple(info.GetStipple());
                break;
            }
            default:
                break;
        }

        return pen;
    }

    wxPen m_pen;

    wxDECLARE_NO_COPY_CLASS(wxWasmPenData);
};

class wxWasmBitmapData : public wxGraphicsBitmapData
{
public :
    wxWasmBitmapData(wxGraphicsRenderer* renderer, const wxBitmap& bitmap) :
       wxGraphicsBitmapData(renderer),
       m_bitmap(bitmap)
    {
    }

    virtual ~wxWasmBitmapData() {}

    const wxBitmap& GetBitmap() const
    {
        return m_bitmap;
    }

    virtual void* GetNativeBitmap() const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetNativeBitmap is not implemented"));
        return NULL;
    }

private:
    wxBitmap m_bitmap;

    wxDECLARE_NO_COPY_CLASS(wxWasmBitmapData);
};

class wxWasmMatrixData : public wxGraphicsMatrixData {
public:
    wxWasmMatrixData(wxGraphicsRenderer* renderer)
    : wxGraphicsMatrixData(renderer)
    {
        SetIdentity();
    }

    virtual ~wxWasmMatrixData() {}

    virtual wxGraphicsObjectRefData* Clone() const wxOVERRIDE
    {
        wxWasmMatrixData* clone = new wxWasmMatrixData(m_renderer);
        std::copy(&m_matrix[0][0], &m_matrix[0][0] + 3*3, &clone->m_matrix[0][0]);
        return clone;
    }

    virtual void Concat(const wxGraphicsMatrixData* t) wxOVERRIDE
    {
        const wxWasmMatrixData* other = dynamic_cast<const wxWasmMatrixData*>(t);
        wxASSERT(other);
        Concat(other->m_matrix);
    }

    virtual void Set(wxDouble a=1.0, wxDouble b=0.0, wxDouble c=0.0, wxDouble d=1.0, wxDouble tx=0.0, wxDouble ty=0.0) wxOVERRIDE
    {
        m_matrix[0][0] = a;
        m_matrix[0][1] = b;
        m_matrix[0][2] = 0;
        m_matrix[1][0] = c;
        m_matrix[1][1] = d;
        m_matrix[1][2] = 0;
        m_matrix[2][0] = tx;
        m_matrix[2][1] = ty;
        m_matrix[2][2] = 1;
    }

    virtual void Get(wxDouble* a=NULL, wxDouble* b=NULL, wxDouble* c=NULL, wxDouble* d=NULL, wxDouble* tx=NULL, wxDouble* ty=NULL) const wxOVERRIDE
    {
        if (a) *a = m_matrix[0][0];
        if (b) *b = m_matrix[0][1];
        if (c) *c = m_matrix[1][0];
        if (d) *d = m_matrix[1][1];
        if (tx) *tx = m_matrix[2][0];
        if (ty) *ty = m_matrix[2][1];
    }

    virtual void Invert() wxOVERRIDE {
        // Calculate the determinant of the matrix
        wxDouble det = m_matrix[0][0] * (m_matrix[1][1] * m_matrix[2][2] - m_matrix[2][1] * m_matrix[1][2]) -
                       m_matrix[0][1] * (m_matrix[1][0] * m_matrix[2][2] - m_matrix[1][2] * m_matrix[2][0]) +
                       m_matrix[0][2] * (m_matrix[1][0] * m_matrix[2][1] - m_matrix[1][1] * m_matrix[2][0]);

        if (det == 0)
        {
            // The matrix is not invertible (singular matrix).
            return;
        }

        // Calculate the inverse of the matrix
        wxDouble invDet = 1.0 / det;
        wxDouble inverse[3][3];

        inverse[0][0] =  (m_matrix[1][1] * m_matrix[2][2] - m_matrix[2][1] * m_matrix[1][2]) * invDet;
        inverse[0][1] = -(m_matrix[0][1] * m_matrix[2][2] - m_matrix[0][2] * m_matrix[2][1]) * invDet;
        inverse[0][2] =  (m_matrix[0][1] * m_matrix[1][2] - m_matrix[0][2] * m_matrix[1][1]) * invDet;
        inverse[1][0] = -(m_matrix[1][0] * m_matrix[2][2] - m_matrix[1][2] * m_matrix[2][0]) * invDet;
        inverse[1][1] =  (m_matrix[0][0] * m_matrix[2][2] - m_matrix[0][2] * m_matrix[2][0]) * invDet;
        inverse[1][2] = -(m_matrix[0][0] * m_matrix[1][2] - m_matrix[1][0] * m_matrix[0][2]) * invDet;
        inverse[2][0] =  (m_matrix[1][0] * m_matrix[2][1] - m_matrix[2][0] * m_matrix[1][1]) * invDet;
        inverse[2][1] = -(m_matrix[0][0] * m_matrix[2][1] - m_matrix[2][0] * m_matrix[0][1]) * invDet;
        inverse[2][2] =  (m_matrix[0][0] * m_matrix[1][1] - m_matrix[1][0] * m_matrix[0][1]) * invDet;

        // Copy the inverse matrix back to m_matrix
        std::copy(&inverse[0][0], &inverse[0][0] + 3*3, &m_matrix[0][0]);
    }

    virtual bool IsEqual(const wxGraphicsMatrixData* t) const wxOVERRIDE
    {
        const wxWasmMatrixData* other = dynamic_cast<const wxWasmMatrixData*>(t);
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                if (m_matrix[i][j] != other->m_matrix[i][j])
                {
                    return false;
                }
            }
        }
        return true;
    }

    virtual bool IsIdentity() const wxOVERRIDE
    {
        return m_matrix[0][0] == 1.0 && m_matrix[0][1] == 0.0 && m_matrix[1][0] == 0.0 && m_matrix[1][1] == 1.0 &&
               m_matrix[2][0] == 0.0 && m_matrix[2][1] == 0.0 && m_matrix[2][2] == 1.0;
    }

    virtual void Translate(wxDouble dx, wxDouble dy) wxOVERRIDE
    {
        wxDouble matrix[3][3] = {
            {1.0, 0.0, 0.0},
            {0.0, 1.0, 0.0},
            {dx, dy, 1.0}
        };
        Concat(matrix);
    }

    virtual void Scale(wxDouble xScale, wxDouble yScale) wxOVERRIDE
    {
        wxDouble matrix[3][3] = {
            {xScale, 0.0, 0.0},
            {0.0, yScale, 0.0},
            {0.0, 0.0, 1.0}
        };
        Concat(matrix);
    }

    virtual void Rotate(wxDouble angle) wxOVERRIDE
    {
        wxDouble matrix[3][3] = {
            {std::cos(angle), -std::sin(angle), 0.0},
            {std::sin(angle), std::cos(angle), 0.0},
            {0.0, 0.0, 1.0}
        };
        Concat(matrix);
    }

    virtual void TransformPoint(wxDouble* x, wxDouble* y) const wxOVERRIDE
    {
        wxDouble tx = *x * m_matrix[0][0] + *y * m_matrix[1][0] + m_matrix[2][0];
        wxDouble ty = *x * m_matrix[0][1] + *y * m_matrix[1][1] + m_matrix[2][1];
        *x = tx;
        *y = ty;
    }

    virtual void TransformDistance(wxDouble* dx, wxDouble* dy) const wxOVERRIDE
    {
        wxDouble tdx = *dx * m_matrix[0][0] + *dy * m_matrix[1][0];
        wxDouble tdy = *dx * m_matrix[0][1] + *dy * m_matrix[1][1];
        *dx = tdx;
        *dy = tdy;
    }

    virtual void* GetNativeMatrix() const wxOVERRIDE
    {
        return NULL;
    }

private:
    void Concat(const wxDouble other[3][3])
    {
        wxDouble result[3][3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}};

        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                for (int k = 0; k < 3; ++k)
                {
                    result[i][j] += m_matrix[i][k] * other[k][j];
                }
            }
        }

        std::copy(&result[0][0], &result[0][0] + 3 * 3, &m_matrix[0][0]);
    }

    void SetIdentity()
    {
        Set();
    }

    wxDouble m_matrix[3][3];
};

class wxWasmFontData : public wxGraphicsObjectRefData
{
public:
    wxWasmFontData(wxGraphicsRenderer* renderer,
                   const wxFont& font,
                   const wxColour& col)
        : wxGraphicsObjectRefData(renderer),
          m_font(font),
          m_color(col)
    {
    }

    const wxFont& GetFont() const
    {
        return m_font;
    }

    const wxColour& GetColor() const
    {
        return m_color;
    }

private:
    wxFont m_font;
    wxColor m_color;

    wxDECLARE_NO_COPY_CLASS(wxWasmFontData);
};

enum PathCommand {
  PATH_COMMAND_MOVE = 0,
  PATH_COMMAND_LINE,
  PATH_COMMAND_QUAD_CURVE,
  PATH_COMMAND_CUBIC_CURVE,
  PATH_COMMAND_ARC,
  PATH_COMMAND_RECT,
  PATH_COMMAND_ROUND_RECT,
  PATH_COMMAND_ELLIPSE,
  PATH_COMMAND_CLOSE
};

class wxWasmGraphicsPathData : public wxGraphicsPathData {
public:
    wxWasmGraphicsPathData(wxGraphicsRenderer* renderer) : wxGraphicsPathData(renderer) {}
    virtual ~wxWasmGraphicsPathData() {}

    virtual wxGraphicsObjectRefData *Clone() const wxOVERRIDE
    {
        return new wxWasmGraphicsPathData(*this);
    }

    virtual void MoveToPoint(wxDouble x, wxDouble y) wxOVERRIDE
    {
        m_commandBuffer.push_back(PATH_COMMAND_MOVE);
        m_commandBuffer.push_back(x);
        m_commandBuffer.push_back(y);
    }

    virtual void AddLineToPoint(wxDouble x, wxDouble y) wxOVERRIDE
    {
        m_commandBuffer.push_back(PATH_COMMAND_LINE);
        m_commandBuffer.push_back(x);
        m_commandBuffer.push_back(y);
    }

    virtual void AddCurveToPoint(wxDouble cx1, wxDouble cy1, wxDouble cx2, wxDouble cy2, wxDouble x, wxDouble y) wxOVERRIDE
    {
        m_commandBuffer.push_back(PATH_COMMAND_CUBIC_CURVE);
        m_commandBuffer.push_back(cx1);
        m_commandBuffer.push_back(cy1);
        m_commandBuffer.push_back(cx2);
        m_commandBuffer.push_back(cy2);
        m_commandBuffer.push_back(x);
        m_commandBuffer.push_back(y);
    }

    virtual void AddPath(const wxGraphicsPathData* path) wxOVERRIDE
    {
        const wxWasmGraphicsPathData* wasmPath =
            dynamic_cast<const wxWasmGraphicsPathData*>(path);
        wxASSERT(wasmPath);

        m_commandBuffer.insert(m_commandBuffer.end(),
                               wasmPath->m_commandBuffer.begin(),
                               wasmPath->m_commandBuffer.end());
    }

    virtual void CloseSubpath() wxOVERRIDE
    {
        m_commandBuffer.push_back(PATH_COMMAND_CLOSE);
    }

    virtual void GetCurrentPoint(wxDouble* WXUNUSED(x), wxDouble* WXUNUSED(y)) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetCurrentPoint is not implemented"));
    }

    virtual void AddArc(wxDouble x, wxDouble y, wxDouble r, wxDouble startAngle, wxDouble endAngle, bool clockwise) wxOVERRIDE
    {
        m_commandBuffer.push_back(PATH_COMMAND_ARC);
        m_commandBuffer.push_back(x);
        m_commandBuffer.push_back(y);
        m_commandBuffer.push_back(r);
        m_commandBuffer.push_back(startAngle);
        m_commandBuffer.push_back(endAngle);
        m_commandBuffer.push_back(clockwise ? 0.0 : 1.0);
    }

    virtual void AddQuadCurveToPoint(wxDouble cx, wxDouble cy, wxDouble x, wxDouble y) wxOVERRIDE
    {
        m_commandBuffer.push_back(PATH_COMMAND_QUAD_CURVE);
        m_commandBuffer.push_back(cx);
        m_commandBuffer.push_back(cy);
        m_commandBuffer.push_back(x);
        m_commandBuffer.push_back(y);
    }

    virtual void AddRectangle(wxDouble x, wxDouble y, wxDouble w, wxDouble h) wxOVERRIDE
    {
        m_commandBuffer.push_back(PATH_COMMAND_RECT);
        m_commandBuffer.push_back(x);
        m_commandBuffer.push_back(y);
        m_commandBuffer.push_back(w);
        m_commandBuffer.push_back(h);
    }

    virtual void AddCircle(wxDouble x, wxDouble y, wxDouble r) wxOVERRIDE
    {
        m_commandBuffer.push_back(PATH_COMMAND_ELLIPSE);
        m_commandBuffer.push_back(x);
        m_commandBuffer.push_back(y);
        m_commandBuffer.push_back(r);
        m_commandBuffer.push_back(r);
    }

    virtual void AddEllipse( wxDouble x, wxDouble y, wxDouble w, wxDouble h) wxOVERRIDE
    {
        if (w > 0.0 && h > 0.0)
        {
            const wxDouble rx = w / 2.0;
            const wxDouble ry = h / 2.0;

            m_commandBuffer.push_back(PATH_COMMAND_ELLIPSE);
            m_commandBuffer.push_back(x + rx);
            m_commandBuffer.push_back(y + ry);
            m_commandBuffer.push_back(rx);
            m_commandBuffer.push_back(ry);
        }
    }

    virtual void AddRoundedRectangle( wxDouble x, wxDouble y, wxDouble w, wxDouble h, wxDouble radius) wxOVERRIDE
    {
        m_commandBuffer.push_back(PATH_COMMAND_ROUND_RECT);
        m_commandBuffer.push_back(x);
        m_commandBuffer.push_back(y);
        m_commandBuffer.push_back(w);
        m_commandBuffer.push_back(h);
        m_commandBuffer.push_back(radius);
    }

    virtual void* GetNativePath() const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetNativePath is not implemented"));
        return NULL;
    }

    virtual void UnGetNativePath(void *WXUNUSED(p)) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("UnGetNativePath is not implemented"));
    }

    virtual void Transform(const wxGraphicsMatrixData* WXUNUSED(matrix)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Transform is not implemented"));
    }

    virtual void GetBox(wxDouble *WXUNUSED(x), wxDouble *WXUNUSED(y), wxDouble *WXUNUSED(w), wxDouble *WXUNUSED(h)) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetBox is not implemented"));
    }

    virtual bool Contains(wxDouble WXUNUSED(x), wxDouble WXUNUSED(y), wxPolygonFillMode WXUNUSED(fillStyle) = wxODDEVEN_RULE) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Contains is not implemented"));
        return false;
    }

    inline const std::vector<double>& GetCommandBuffer() const {
      return m_commandBuffer;
    }

private:
    wxWasmGraphicsPathData(const wxWasmGraphicsPathData& rhs)
        : wxWasmGraphicsPathData(rhs.GetRenderer())
    {
        m_commandBuffer = rhs.m_commandBuffer;
    }

    std::vector<double> m_commandBuffer;
};

class wxWasmGraphicsContext : public wxGraphicsContext
{
public:
    wxWasmGraphicsContext(wxGraphicsRenderer* renderer, const wxWindowDC& dc)
       : wxGraphicsContext(renderer)
    {
        InitFromDC(dc);
    }

    wxWasmGraphicsContext(wxGraphicsRenderer* renderer, const wxMemoryDC& dc)
       : wxGraphicsContext(renderer)
    {
        InitFromDC(dc);
    }

    void InitFromDC(const wxDC& dc)
    {
        m_jsId = reinterpret_cast<int>(dc.GetHandle());
    }

    virtual void PushState() wxOVERRIDE
    {
        EM_ASM({
          pushState($0);
        }, GetJavascriptId());
    }

    virtual void PopState() wxOVERRIDE
    {
        EM_ASM({
          popState($0);
        }, GetJavascriptId());
    }

    virtual void Clip(const wxRegion& region) wxOVERRIDE
    {
        // TODO: implement for non-rectangular regions
        wxRect rect = region.GetBox();
        Clip(rect.x, rect.y, rect.width, rect.height);
    }

    virtual void Clip(wxDouble x, wxDouble y, wxDouble w, wxDouble h) wxOVERRIDE
    {
        EM_ASM({
            clipRect($0, $1, $2, $3, $4);
        }, GetJavascriptId(), x, y, w, h);
    }

    virtual void ResetClip() wxOVERRIDE
    {
        EM_ASM({
            destroyClip($0);
        }, GetJavascriptId());
    }

    virtual void GetClipBox(wxDouble* WXUNUSED(x), wxDouble* WXUNUSED(y), wxDouble* WXUNUSED(w), wxDouble* WXUNUSED(h)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetClipBox is not implemented"));
    }

    virtual void* GetNativeContext() wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetNativeContext is not implemented"));
        return NULL;
    }

    virtual bool SetAntialiasMode(wxAntialiasMode WXUNUSED(antialias)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("SetAntialiasMode is not implemented"));
        return false;
    }

    virtual bool SetInterpolationQuality(wxInterpolationQuality WXUNUSED(interpolation)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("SetInterpolationQuality is not implemented"));
        return false;
    }

    virtual bool SetCompositionMode(wxCompositionMode WXUNUSED(op)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("SetCompositionMode is not implemented"));
        return false;
    }

    virtual void BeginLayer(wxDouble WXUNUSED(opacity)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("BeginLayer is not implemented"));
    }

    virtual void EndLayer() wxOVERRIDE
    {
        wxFAIL_MSG(wxT("EndLayer is not implemented"));
    }

    virtual void Translate(wxDouble dx, wxDouble dy) wxOVERRIDE
    {
        EM_ASM({
          translate($0, $1, $2);
        }, GetJavascriptId(), dx, dy);
    }

    virtual void Scale(wxDouble xScale, wxDouble yScale) wxOVERRIDE
    {
        EM_ASM({
          scale($0, $1, $2);
        }, GetJavascriptId(), xScale, yScale);
    }

    virtual void Rotate(wxDouble angle) wxOVERRIDE
    {
        EM_ASM({
          rotate($0, $1);
        }, GetJavascriptId(), angle);
    }

    virtual void ConcatTransform(const wxGraphicsMatrix& matrix) wxOVERRIDE
    {
        double a, b, c, d, tx, ty;
        matrix.Get(&a, &b, &c, &d, &tx, &ty);

        // b and c are intentionally swapped
        EM_ASM({
          transform($0, $1, $2, $3, $4, $5, $6);
        }, GetJavascriptId(), a, c, b, d, tx, ty);
    }

    virtual void SetTransform(const wxGraphicsMatrix& matrix) wxOVERRIDE
    {
        double a, b, c, d, tx, ty;
        matrix.Get(&a, &b, &c, &d, &tx, &ty);

        // b and c are intentionally swapped
        EM_ASM({
          setTransform($0, $1, $2, $3, $4, $5, $6);
        }, GetJavascriptId(), a, c, b, d, tx, ty);
    }

    virtual wxGraphicsMatrix GetTransform() const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetTransform is not implemented"));
        return wxGraphicsMatrix();
    }

    virtual void SetPen(const wxGraphicsPen& pen) wxOVERRIDE
    {
        wxGraphicsContext::SetPen(pen);
        if (!m_pen.IsNull())
        {
            const wxPen& wxpen = GetWXPen();
            SetPenForGraphicsContext(wxpen, GetJavascriptId());
        }
    }

    virtual void SetBrush(const wxGraphicsBrush& brush) wxOVERRIDE
    {
        wxGraphicsContext::SetBrush(brush);
        if (!m_brush.IsNull())
        {
            SetBrushForGraphicsContext(GetWXBrush(), GetJavascriptId());
        }
    }

    virtual void SetFont(const wxGraphicsFont& font) wxOVERRIDE
    {
        wxGraphicsContext::SetFont(font);
        if (!m_font.IsNull())
        {
            const wxFont& font = GetWXFont();
            wxString fontInfoDesc = font.GetNativeFontInfoDesc();
            const char *fontString = fontInfoDesc.utf8_str();

            // TODO: set underline and strikethrough when context supports textDecoration attribute
            EM_ASM({
                setFont($0, UTF8ToString($1));
            }, GetJavascriptId(), fontString);
        }
    }

    virtual void StrokePath(const wxGraphicsPath& path) wxOVERRIDE
    {
        if (!m_pen.IsNull() && GetWXPen().IsNonTransparent())
        {
            const wxWasmGraphicsPathData* pathData = static_cast<const wxWasmGraphicsPathData*>(path.GetPathData());
            const std::vector<double>& commandBuffer = pathData->GetCommandBuffer();
            EM_ASM({
                drawPath($0, $1, $2, true, false, true);
            }, GetJavascriptId(),
               commandBuffer.size(),
               commandBuffer.data());
        }
    }

    virtual void FillPath(const wxGraphicsPath& path, wxPolygonFillMode fillStyle = wxODDEVEN_RULE) wxOVERRIDE
    {
        if (!m_brush.IsNull() && GetWXBrush().IsNonTransparent())
        {
            const wxWasmGraphicsPathData* pathData = static_cast<const wxWasmGraphicsPathData*>(path.GetPathData());
            const std::vector<double>& commandBuffer = pathData->GetCommandBuffer();
            EM_ASM({
                drawPath($0, $1, $2, $3, true, false);
            }, GetJavascriptId(),
               commandBuffer.size(),
               commandBuffer.data(),
               fillStyle == wxODDEVEN_RULE);
        }
    }

    virtual void DrawPath(const wxGraphicsPath& path, wxPolygonFillMode fillStyle = wxODDEVEN_RULE) wxOVERRIDE
    {
        bool fill = !m_brush.IsNull() && GetWXBrush().IsNonTransparent();
        bool stroke = !m_pen.IsNull() && GetWXPen().IsNonTransparent();

        if (fill || stroke)
        {
            const wxWasmGraphicsPathData* pathData = static_cast<const wxWasmGraphicsPathData*>(path.GetPathData());
            const std::vector<double>& commandBuffer = pathData->GetCommandBuffer();
            EM_ASM({
                drawPath($0, $1, $2, $3, $4, $5);
            }, GetJavascriptId(),
               commandBuffer.size(),
               commandBuffer.data(),
               fillStyle == wxODDEVEN_RULE,
               fill,
               stroke);
        }
    }

    virtual void GetTextExtent(const wxString &text, wxDouble *width, wxDouble *height,
          wxDouble *descent = NULL, wxDouble *externalLeading = NULL) const wxOVERRIDE
    {
        if (!m_font.IsNull())
        {
            const wxFont& font = GetWXFont();
            wxCoord w, h, d, e;

            font.GetTextExtent(text,
                               width ? &w : NULL,
                               height ? &h : NULL,
                               descent ? &d : NULL,
                               externalLeading ? &e : NULL);

            if (width) *width = w;
            if (height) *height = h;
            if (descent) *descent = d;
            if (externalLeading) *externalLeading = e;
        }
        else
        {
            if (width) *width = 0;
            if (height) *height = 0;
            if (descent) *descent = 0;
            if (externalLeading) *externalLeading = 0;
        }
    }

    virtual void GetPartialTextExtents(const wxString& WXUNUSED(text), wxArrayDouble& WXUNUSED(widths)) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetPartialTextExtents is not implemented"));
    }

    virtual void DrawBitmap(const wxGraphicsBitmap &bmp,
                            wxDouble x, wxDouble y,
                            wxDouble w, wxDouble h) wxOVERRIDE
    {
        if (!bmp.IsNull())
        {
            const wxWasmBitmapData* data = static_cast<const wxWasmBitmapData*>(bmp.GetRefData());
            const wxBitmap& bitmap = data->GetBitmap();
            DrawBitmap(bitmap, x, y, w, h);
        }
    }

    virtual void DrawBitmap(const wxBitmap &bitmap,
                            wxDouble x, wxDouble y,
                            wxDouble w, wxDouble h) wxOVERRIDE
    {
        bitmap.SyncToJs();

        EM_ASM({
            drawBitmap($0, $1, $2, $3, $4, $5);
        }, GetJavascriptId(), bitmap.GetJavascriptId(), x, y, w, h);
    }

    virtual void DrawIcon(const wxIcon &icon, wxDouble x, wxDouble y, wxDouble w, wxDouble h) wxOVERRIDE
    {
        wxBitmap bitmap;
        bitmap.CopyFromIcon(icon);
        DrawBitmap(bitmap, x, y, w, h);
    }

    virtual void DrawRectangle(wxDouble x, wxDouble y, wxDouble w, wxDouble h) wxOVERRIDE
    {
        EM_ASM({
            drawRect($0, $1, $2, $3, $4, $5, $6);
        }, GetJavascriptId(),
           x,
           y,
           w,
           h,
           !m_brush.IsNull() && GetWXBrush().IsNonTransparent(),
           !m_pen.IsNull() && GetWXPen().IsNonTransparent());
    }

    virtual void DrawEllipse(wxDouble x, wxDouble y, wxDouble w, wxDouble h) wxOVERRIDE
    {
        EM_ASM({
            drawEllipse($0, $1, $2, $3, $4, $5, $6);
        }, GetJavascriptId(),
           x,
           y,
           w,
           h,
           !m_brush.IsNull() && GetWXBrush().IsNonTransparent(),
           !m_pen.IsNull() && GetWXPen().IsNonTransparent());
    }

protected:
    virtual void DoDrawText(const wxString& str, wxDouble x, wxDouble y) wxOVERRIDE
    {
        if (!m_font.IsNull())
        {
            const wxWasmFontData* fontData =
                static_cast<const wxWasmFontData*>(m_font.GetRefData());
            const wxColour& textColor = fontData->GetColor();

            const char* s = str.utf8_str();

            wxDouble textHeight;
            GetTextExtent(str, NULL, &textHeight);

            y += textHeight * (5.0 / 6.0);

            EM_ASM({
                drawText($0, UTF8ToString($1), $2, $3, $4);
            }, GetJavascriptId(), s, x, y, textColor.GetRGBA());
        }
    }

    inline const wxBrush& GetWXBrush() const {
        wxASSERT(!m_brush.IsNull());
        wxWasmBrushData* data = static_cast<wxWasmBrushData*>(m_brush.GetRefData());
        return data->GetBrush();
    }

    inline const wxPen& GetWXPen() const {
        wxASSERT(!m_pen.IsNull());
        wxWasmPenData* data = static_cast<wxWasmPenData*>(m_pen.GetRefData());
        return data->GetPen();
    }

    inline const wxFont& GetWXFont() const {
        wxASSERT(!m_font.IsNull());
        wxWasmFontData* data = static_cast<wxWasmFontData*>(m_font.GetRefData());
        return data->GetFont();
    }

    inline int GetJavascriptId() const { return m_jsId; }

private:
    int m_jsId;
};

class WXDLLIMPEXP_CORE wxWasmGraphicsRenderer : public wxGraphicsRenderer
{
public:
    wxWasmGraphicsRenderer() {}

    virtual ~wxWasmGraphicsRenderer() {}

    virtual wxGraphicsContext* CreateContext(const wxWindowDC& dc) wxOVERRIDE
    {
        return new wxWasmGraphicsContext(this, dc);
    }

    virtual wxGraphicsContext* CreateContext(const wxMemoryDC& dc) wxOVERRIDE
    {
        return new wxWasmGraphicsContext(this, dc);
    }

#if wxUSE_PRINTING_ARCHITECTURE
    virtual wxGraphicsContext* CreateContext(
        const wxPrinterDC& WXUNUSED(dc)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("CreateContext for a printer is not implemented"));
        return NULL;
    }
#endif

    virtual wxGraphicsContext* CreateContextFromNativeContext(void* WXUNUSED(context)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("CreateContextFromNativeContext is not implemented"));
        return NULL;
    }

    virtual wxGraphicsContext* CreateContextFromNativeWindow(void* WXUNUSED(window)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("CreateContextFromNativeWindow is not implemented"));
        return NULL;
    }

#if wxUSE_IMAGE
    virtual wxGraphicsContext* CreateContextFromImage(wxImage& WXUNUSED(image)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("CreateContextFromImage is not implemented"));
        return NULL;
    }
#endif // wxUSE_IMAGE

    virtual wxGraphicsContext* CreateContext(wxWindow* WXUNUSED(window)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("CreateContext is not implemented"));
        return NULL;
    }

    virtual wxGraphicsContext* CreateMeasuringContext() wxOVERRIDE
    {
        wxFAIL_MSG(wxT("CreateMeasuringContext is not implemented"));
        return NULL;
    }

    // Path

    virtual wxGraphicsPath CreatePath() wxOVERRIDE {
        wxGraphicsPath path;
        path.SetRefData(new wxWasmGraphicsPathData(this));
        return path;
    }

    // Matrix

    virtual wxGraphicsMatrix CreateMatrix(wxDouble a = 1.0, wxDouble b = 0.0,
                                          wxDouble c = 0.0, wxDouble d = 1.0,
                                          wxDouble tx = 0.0, wxDouble ty = 0.0) wxOVERRIDE {
        wxGraphicsMatrix m;
        wxWasmMatrixData* data = new wxWasmMatrixData(this);
        data->Set(a, b, c, d, tx, ty);
        m.SetRefData(data);
        return m;
    }

    virtual wxGraphicsPen CreatePen(const wxGraphicsPenInfo& info) wxOVERRIDE {
        wxGraphicsPen pen;
        pen.SetRefData(new wxWasmPenData(this, info));
        return pen;
    }

    virtual wxGraphicsBrush CreateBrush(const wxBrush& wxbrush) wxOVERRIDE {
        wxGraphicsBrush brush;
        brush.SetRefData(new wxWasmBrushData(this, wxbrush));
        return brush;
    }

    virtual wxGraphicsBrush
        CreateLinearGradientBrush(wxDouble WXUNUSED(x1), wxDouble WXUNUSED(y1),
        wxDouble WXUNUSED(x2), wxDouble WXUNUSED(y2),
        const wxGraphicsGradientStops& WXUNUSED(stops),
        const wxGraphicsMatrix& WXUNUSED(matrix) = wxNullGraphicsMatrix) wxOVERRIDE {
        wxFAIL_MSG(wxT("CreateLinearGradientBrush is not implemented"));
        return wxGraphicsBrush();
    }

    virtual wxGraphicsBrush
        CreateRadialGradientBrush(wxDouble WXUNUSED(startX), wxDouble WXUNUSED(startY),
        wxDouble WXUNUSED(endX), wxDouble WXUNUSED(endY),
        wxDouble WXUNUSED(radius),
        const wxGraphicsGradientStops& WXUNUSED(stops),
        const wxGraphicsMatrix& WXUNUSED(matrix) = wxNullGraphicsMatrix) wxOVERRIDE {
        wxFAIL_MSG(wxT("CreateRadialGradientBrush is not implemented"));
        return wxGraphicsBrush();
    }

    // sets the font
    virtual wxGraphicsFont CreateFont(const wxFont& wxfont,
                                      const wxColour& col = *wxBLACK) wxOVERRIDE {
        wxGraphicsFont font;
        if (wxfont.IsOk())
        {
            font.SetRefData(new wxWasmFontData(this, wxfont, col));
        }
        return font;
    }

    virtual wxGraphicsFont CreateFont(double sizeInPixels,
        const wxString& facename,
        int flags = wxFONTFLAG_DEFAULT,
        const wxColour& col = *wxBLACK) wxOVERRIDE {
        wxFont wxfont(wxFontInfo(sizeInPixels).FaceName(facename).AllFlags(flags));

        wxGraphicsFont font;
        font.SetRefData(new wxWasmFontData(this, wxfont, col));
        return wxGraphicsFont();
    }

    virtual wxGraphicsFont CreateFontAtDPI(const wxFont& wxfont,
                                           const wxRealPoint& WXUNUSED(dpi),
                                           const wxColour& col) wxOVERRIDE {
        wxGraphicsFont font;
        if (wxfont.IsOk())
        {
            font.SetRefData(new wxWasmFontData(this, wxfont, col));
        }
        return font;
    }

    // create a native bitmap representation
    virtual wxGraphicsBitmap CreateBitmap(const wxBitmap& wxbitmap) wxOVERRIDE {
        wxGraphicsBitmap bitmap;
        if (wxbitmap.IsOk())
        {
            bitmap.SetRefData(new wxWasmBitmapData(this, wxbitmap));
        }
        return bitmap;
    }

#if wxUSE_IMAGE
    virtual wxGraphicsBitmap CreateBitmapFromImage(const wxImage& WXUNUSED(image)) wxOVERRIDE {
        wxFAIL_MSG(wxT("CreateBitmapFromImage is not implemented"));
        return wxGraphicsBitmap();
    }

    virtual wxImage CreateImageFromBitmap(const wxGraphicsBitmap& WXUNUSED(bmp)) wxOVERRIDE {
        wxFAIL_MSG(wxT("CreateImageFromBitmap is not implemented"));
        return wxImage();
    }
#endif // wxUSE_IMAGE

    // create a graphics bitmap from a native bitmap
    virtual wxGraphicsBitmap CreateBitmapFromNativeBitmap(void* WXUNUSED(bitmap)) wxOVERRIDE {
        wxFAIL_MSG(wxT("CreateBitmapFromNativeBitmap is not implemented"));
        return wxGraphicsBitmap();
    }

    // create a subimage from a native image representation
    virtual wxGraphicsBitmap CreateSubBitmap(const wxGraphicsBitmap& WXUNUSED(bitmap),
                                             wxDouble WXUNUSED(x), wxDouble WXUNUSED(y),
                                             wxDouble WXUNUSED(w), wxDouble WXUNUSED(h)) wxOVERRIDE {
        wxFAIL_MSG(wxT("CreateSubBitmap is not implemented"));
        return wxGraphicsBitmap();
    }

    virtual wxString GetName() const wxOVERRIDE {
        return wxEmptyString;
    }

    virtual void GetVersion(int *major,
                            int *minor,
                            int *micro) const wxOVERRIDE {
        if (major) *major = 1;
        if (minor) *minor = 0;
        if (micro) *micro = 0;
    }

    wxDECLARE_DYNAMIC_CLASS_NO_COPY(wxWasmGraphicsRenderer);
};

wxIMPLEMENT_DYNAMIC_CLASS(wxWasmGraphicsRenderer, wxGraphicsRenderer);

static wxWasmGraphicsRenderer gs_wasmGraphicsRenderer;

wxGraphicsRenderer* wxGraphicsRenderer::GetDefaultRenderer()
{
    return &gs_wasmGraphicsRenderer;
}
