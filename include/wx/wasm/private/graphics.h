/////////////////////////////////////////////////////////////////////////////
// Name:        wx/wasm/private/graphics.h
// Purpose:     HTML graphics context methods
// Author:      Adam Hilss
// Copyright:   (c) 2019 Adam Hilss
// Licence:     LGPL v2
/////////////////////////////////////////////////////////////////////////////

#ifndef _WX_WASM_PRIVATE_GRAPHICS_H_
#define _WX_WASM_PRIVATE_GRAPHICS_H_

#include "wx/brush.h"
#include "wx/pen.h"

void SetBrushForGraphicsContext(const wxBrush& brush, int contextId);

void SetPenForGraphicsContext(const wxPen& pen, int contextId);

#endif // _WX_WASM_PRIVATE_GRAPHICS_H_
