/////////////////////////////////////////////////////////////////////////////
// Name:        wx/wasm/graphics.cpp
// Purpose:     wxGraphicsContext implementation
// Author:      Adam Hilss
// Copyright:   (c) 2022 Adam Hilss
// Licence:     LGPL v2
/////////////////////////////////////////////////////////////////////////////

#include "wx/wxprec.h"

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

    virtual void* GetNativeBitmap() const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetNativeBitmap is not implemented"));
        return NULL;
    }

private:
    wxBitmap m_bitmap;

    wxDECLARE_NO_COPY_CLASS(wxWasmBitmapData);
};

class wxWasmMatrixData : public wxGraphicsMatrixData
{
public :
    wxWasmMatrixData(wxGraphicsRenderer* renderer) :
       wxGraphicsMatrixData(renderer) {}

    virtual ~wxWasmMatrixData() {}

    virtual wxGraphicsObjectRefData* Clone() const wxOVERRIDE
    {
        return new wxWasmMatrixData(m_renderer);
    }

    virtual void Concat(const wxGraphicsMatrixData *WXUNUSED(t)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Concat is not implemented"));
    }

    virtual void Set(wxDouble WXUNUSED(a)=1.0, wxDouble WXUNUSED(b)=0.0, wxDouble WXUNUSED(c)=0.0, wxDouble WXUNUSED(d)=1.0,
         wxDouble WXUNUSED(tx)=0.0, wxDouble WXUNUSED(ty)=0.0) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Set is not implemented"));
    }

    virtual void Get(wxDouble* WXUNUSED(a)=NULL, wxDouble* WXUNUSED(b)=NULL,  wxDouble* WXUNUSED(c)=NULL,
                     wxDouble* WXUNUSED(d)=NULL, wxDouble* WXUNUSED(tx)=NULL, wxDouble* WXUNUSED(ty)=NULL) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Get is not implemented"));
    }

    virtual void Invert() wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Invert is not implemented"));
    }

    virtual bool IsEqual(const wxGraphicsMatrixData* WXUNUSED(t)) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("IsEqual is not implemented"));
        return false;
    }

    virtual bool IsIdentity() const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("IsIdentity is not implemented"));
        return false;
    }

    virtual void Translate(wxDouble WXUNUSED(dx), wxDouble WXUNUSED(dy)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Translate is not implemented"));
    }

    virtual void Scale(wxDouble WXUNUSED(xScale), wxDouble WXUNUSED(yScale)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Scale is not implemented"));
    }

    virtual void Rotate(wxDouble WXUNUSED(angle)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Rotate is not implemented"));
    }

    virtual void TransformPoint(wxDouble *WXUNUSED(x), wxDouble *WXUNUSED(y)) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("TransformPoint is not implemented"));
    }

    virtual void TransformDistance(wxDouble *WXUNUSED(dx), wxDouble *WXUNUSED(dy)) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("TransformDistance is not implemented"));
    }

    virtual void* GetNativeMatrix() const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetNativeMatrix is not implemented"));
        return NULL;
    }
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
        m_commandBuffer.push_back(PATH_COMMAND_ELLIPSE);
        m_commandBuffer.push_back(x);
        m_commandBuffer.push_back(y);
        m_commandBuffer.push_back(w / 2.0);
        m_commandBuffer.push_back(h / 2.0);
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
        printf("PushState is not implemented\n");
        wxFAIL_MSG("PushState is not implemented");
    }

    virtual void PopState() wxOVERRIDE
    {
        printf("PopState is not implemented\n");
        wxFAIL_MSG(wxT("PopState is not implemented"));
    }

    virtual void Clip(const wxRegion& WXUNUSED(region)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Clip is not implemented"));
    }

    virtual void Clip(wxDouble WXUNUSED(x), wxDouble WXUNUSED(y), wxDouble WXUNUSED(w), wxDouble WXUNUSED(h)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Clip is not implemented"));
    }

    virtual void ResetClip() wxOVERRIDE
    {
        wxFAIL_MSG(wxT("ResetClip is not implemented"));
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

    virtual void Translate(wxDouble WXUNUSED(dx), wxDouble WXUNUSED(dy)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Translate is not implemented"));
    }

    virtual void Scale(wxDouble WXUNUSED(xScale), wxDouble WXUNUSED(yScale)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Scale is not implemented"));
    }

    virtual void Rotate(wxDouble WXUNUSED(angle)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("Rotate is not implemented"));
    }

    virtual void ConcatTransform(const wxGraphicsMatrix& WXUNUSED(matrix)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("ConcatTransform is not implemented"));
    }

    virtual void SetTransform(const wxGraphicsMatrix& WXUNUSED(matrix)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("SetTransform is not implemented"));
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
        if (!m_brush.IsNull()) {
            SetBrushForGraphicsContext(GetWXBrush(), GetJavascriptId());
        }
    }

    virtual void StrokePath(const wxGraphicsPath& path) wxOVERRIDE
    {
        if (!m_pen.IsNull() && GetWXPen().IsNonTransparent()) {
            const wxWasmGraphicsPathData* pathData = static_cast<const wxWasmGraphicsPathData*>(path.GetPathData());
            const std::vector<double>& commandBuffer = pathData->GetCommandBuffer();
            EM_ASM({
                drawPath($0, $1, $2, false, true);
            }, GetJavascriptId(),
               commandBuffer.size(),
               commandBuffer.data());
        }
    }

    virtual void FillPath(const wxGraphicsPath& path, wxPolygonFillMode WXUNUSED(fillStyle) = wxODDEVEN_RULE) wxOVERRIDE
    {
        if (!m_brush.IsNull() && GetWXBrush().IsNonTransparent()) {
            const wxWasmGraphicsPathData* pathData = static_cast<const wxWasmGraphicsPathData*>(path.GetPathData());
            const std::vector<double>& commandBuffer = pathData->GetCommandBuffer();
            EM_ASM({
                drawPath($0, $1, $2, true, false);
            }, GetJavascriptId(),
               commandBuffer.size(),
               commandBuffer.data());
        }
    }

    virtual void DrawPath(const wxGraphicsPath& path, wxPolygonFillMode fillStyle = wxODDEVEN_RULE) wxOVERRIDE
    {
        bool fill = !m_brush.IsNull() && GetWXBrush().IsNonTransparent();
        bool stroke = !m_pen.IsNull() && GetWXPen().IsNonTransparent();

        if (fill || stroke) {
            const wxWasmGraphicsPathData* pathData = static_cast<const wxWasmGraphicsPathData*>(path.GetPathData());
            const std::vector<double>& commandBuffer = pathData->GetCommandBuffer();
            EM_ASM({
                drawPath($0, $1, $2, $3, 4);
            }, GetJavascriptId(),
               commandBuffer.size(),
               commandBuffer.data(),
               fill,
               stroke);
        }
    }

    virtual void GetTextExtent(const wxString &WXUNUSED(text), wxDouble *WXUNUSED(width), wxDouble *WXUNUSED(height),
          wxDouble *WXUNUSED(descent) = NULL, wxDouble *WXUNUSED(externalLeading) = NULL) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetTextExtent is not implemented"));
    }

    virtual void GetPartialTextExtents(const wxString& WXUNUSED(text), wxArrayDouble& WXUNUSED(widths)) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetPartialTextExtents is not implemented"));
    }

    virtual void DrawBitmap(const wxGraphicsBitmap &WXUNUSED(bmp), wxDouble WXUNUSED(x), wxDouble WXUNUSED(y), wxDouble WXUNUSED(w), wxDouble WXUNUSED(h)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("DrawBitmap is not implemented"));
    }

    virtual void DrawBitmap(const wxBitmap &WXUNUSED(bmp), wxDouble WXUNUSED(x), wxDouble WXUNUSED(y), wxDouble WXUNUSED(w), wxDouble WXUNUSED(h)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("DrawBitmap is not implemented"));
    }

    virtual void DrawIcon(const wxIcon &WXUNUSED(icon), wxDouble WXUNUSED(x), wxDouble WXUNUSED(y), wxDouble WXUNUSED(w), wxDouble WXUNUSED(h)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("DrawIcon is not implemented"));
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
    virtual void DoDrawText(const wxString& WXUNUSED(str), wxDouble WXUNUSED(x), wxDouble WXUNUSED(y)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("DoDrawText is not implemented"));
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
        printf("CreateContext\n");
        return new wxWasmGraphicsContext(this, dc);
    }

    virtual wxGraphicsContext* CreateContext(const wxMemoryDC& dc) wxOVERRIDE
    {
        printf("CreateContext\n");
        return new wxWasmGraphicsContext(this, dc);
    }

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

    virtual wxGraphicsFont CreateFont(double WXUNUSED(sizeInPixels),
        const wxString& WXUNUSED(facename),
        int WXUNUSED(flags) = wxFONTFLAG_DEFAULT,
        const wxColour& WXUNUSED(col) = *wxBLACK) wxOVERRIDE {
        wxFAIL_MSG(wxT("CreateFont is not implemented"));
        return wxGraphicsFont();
    }

    virtual wxGraphicsFont CreateFontAtDPI(const wxFont& WXUNUSED(font),
                                           const wxRealPoint& WXUNUSED(dpi),
                                           const wxColour& WXUNUSED(col)) wxOVERRIDE {
        wxFAIL_MSG(wxT("CreateFontAtDPI is not implemented"));
        return wxGraphicsFont();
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

    virtual void GetVersion(int *WXUNUSED(major),
                            int *WXUNUSED(minor),
                            int *WXUNUSED(micro)) const wxOVERRIDE {
        wxFAIL_MSG(wxT("GetVersion is not implemented"));
    }

    wxDECLARE_DYNAMIC_CLASS_NO_COPY(wxWasmGraphicsRenderer);
};

wxIMPLEMENT_DYNAMIC_CLASS(wxWasmGraphicsRenderer, wxGraphicsRenderer);

static wxWasmGraphicsRenderer gs_wasmGraphicsRenderer;

wxGraphicsRenderer* wxGraphicsRenderer::GetDefaultRenderer()
{
    return &gs_wasmGraphicsRenderer;
}
