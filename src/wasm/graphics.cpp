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

    virtual void * GetNativeBitmap() const wxOVERRIDE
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

class wxWasmGraphicsPathData : public wxGraphicsPathData {
public:
    wxWasmGraphicsPathData(wxGraphicsRenderer* renderer) : wxGraphicsPathData(renderer) {}
    virtual ~wxWasmGraphicsPathData() {}

    virtual wxGraphicsObjectRefData *Clone() const wxOVERRIDE
    {
        return new wxWasmGraphicsPathData(*this);
    }

    virtual void MoveToPoint(wxDouble WXUNUSED(x), wxDouble WXUNUSED(y)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("MoveToPoint is not implemented"));
    }

    virtual void AddLineToPoint(wxDouble WXUNUSED(x), wxDouble WXUNUSED(y)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("AddLineToPoint is not implemented"));
    }

    virtual void AddCurveToPoint(wxDouble WXUNUSED(cx1), wxDouble WXUNUSED(cy1), wxDouble WXUNUSED(cx2), wxDouble WXUNUSED(cy2), wxDouble WXUNUSED(x), wxDouble WXUNUSED(y)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("AddCurveToPoint is not implemented"));
    }

    virtual void AddPath(const wxGraphicsPathData* WXUNUSED(path)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("AddPath is not implemented"));
    }

    virtual void CloseSubpath() wxOVERRIDE
    {
        wxFAIL_MSG(wxT("CloseSubpath is not implemented"));
    }

    virtual void GetCurrentPoint(wxDouble* WXUNUSED(x), wxDouble* WXUNUSED(y)) const wxOVERRIDE
    {
        wxFAIL_MSG(wxT("GetCurrentPoint is not implemented"));
    }

    virtual void AddArc(wxDouble WXUNUSED(x), wxDouble WXUNUSED(y), wxDouble WXUNUSED(r), wxDouble WXUNUSED(startAngle), wxDouble WXUNUSED(endAngle), bool WXUNUSED(clockwise)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("AddArc is not implemented"));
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

private:
    wxWasmGraphicsPathData(const wxWasmGraphicsPathData& rhs)
        : wxWasmGraphicsPathData(rhs.GetRenderer())
    {
    }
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
        wxFAIL_MSG(wxT("PushState is not implemented"));
    }

    virtual void PopState() wxOVERRIDE
    {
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

    virtual void StrokePath(const wxGraphicsPath& WXUNUSED(path)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("StrokePath is not implemented"));
    }

    virtual void FillPath(const wxGraphicsPath& WXUNUSED(path), wxPolygonFillMode WXUNUSED(fillStyle) = wxODDEVEN_RULE) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("FillPath is not implemented"));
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
        wxFAIL_MSG(wxT("DrawRectangle is not implemented"));
    }

    virtual void DrawEllipse( wxDouble x, wxDouble y, wxDouble w, wxDouble h) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("DrawEllipse is not implemented"));
    }

protected:
    virtual void DoDrawText(const wxString& WXUNUSED(str), wxDouble WXUNUSED(x), wxDouble WXUNUSED(y)) wxOVERRIDE
    {
        wxFAIL_MSG(wxT("DoDrawText is not implemented"));
    }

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
