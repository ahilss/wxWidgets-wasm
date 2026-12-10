/////////////////////////////////////////////////////////////////////////////
// Name:        wx/wasm/toplevel.cpp
// Purpose:     wxTopLevelWindowWasm implementation
// Author:      Adam Hilss
// Copyright:   (c) 2022 Adam Hilss
// Licence:     LGPL v2
/////////////////////////////////////////////////////////////////////////////

#include "wx/wxprec.h"

#include "wx/app.h"
#include "wx/dcclient.h"
#include "wx/frame.h"
#include "wx/settings.h"
#include "wx/toplevel.h"

#include "wx/wasm/private/display.h"

#include <emscripten.h>
#include <emscripten/html5.h>

static const wxCoord TITLE_BAR_HEIGHT = 33;
static const wxColour TITLE_BAR_BACKGROUND_COLOUR(200, 200, 200);
static const wxColour TITLE_BAR_FOREGROUND_COLOUR(40, 40, 40);
static const wxColour TITLE_BAR_BACKGROUND_COLOUR_LIGHT(242, 238, 246);
static const wxColour TITLE_BAR_FOREGROUND_COLOUR_LIGHT(40, 40, 40);
static const wxColour TITLE_BAR_BACKGROUND_COLOUR_DARK(40, 40, 40);
static const wxColour TITLE_BAR_FOREGROUND_COLOUR_DARK(200, 200, 200);
static const wxColour TITLE_BAR_BORDER_COLOUR_LIGHT(191, 185, 201);
static const wxColour TITLE_BAR_BORDER_COLOUR_DARK(0, 0, 0);

static const wxCoord MINIMIZE_BUTTON_SIZE = 16;
static const wxCoord MINIMIZE_BUTTON_PADDING = 3;

wxNonOwnedWindow *wxGetMainFrameWindow()
{
    wxNonOwnedWindow *window = NULL;

    for (wxWindowList::iterator windowIter = wxTopLevelWindows.begin();
         windowIter != wxTopLevelWindows.end();
         ++windowIter)
    {
        wxNonOwnedWindow *topLevelWindow =
            static_cast<wxNonOwnedWindow *>(*windowIter);

        if (topLevelWindow->IsMainFrame())
        {
            window = topLevelWindow;
            break;
        }
    }

    if (window == NULL && wxTheApp != NULL && wxTheApp->GetTopWindow() != NULL)
    {
        window = wxTheApp->GetTopWindow()->GetTopLevelWindow();
    }

    return window;
}

// ----------------------------------------------------------------------------
// wxTopLevelWindowWasm
// ----------------------------------------------------------------------------

wxBEGIN_EVENT_TABLE(wxTopLevelWindowWasm, wxTopLevelWindowBase)
    EVT_NC_PAINT(wxTopLevelWindowWasm::OnNcPaint)
    EVT_LEFT_DOWN(wxTopLevelWindowWasm::OnMouseDown)
    EVT_LEFT_UP(wxTopLevelWindowWasm::OnMouseUp)
    EVT_MOTION(wxTopLevelWindowWasm::OnMotion)
wxEND_EVENT_TABLE()

bool wxTopLevelWindowWasm::Create(wxWindow *parent,
                                  wxWindowID id,
                                  const wxString& title,
                                  const wxPoint& pos,
                                  const wxSize& size,
                                  long style,
                                  const wxString& name)
{
    //wxLogDebug(wxT("creating toplevel window"));

    if (!wxTopLevelWindowBase::Create(parent, id, pos, size, style, name))
    {
        wxFAIL_MSG(wxT("wxTopLevelWindowWasm creation failed"));
        return false;
    }

    SetTitle(title);

    return true;
}

void wxTopLevelWindowWasm::Init()
{
    m_isActive = false;
    m_minimizeButtonRect = wxRect(0, 0, MINIMIZE_BUTTON_SIZE, MINIMIZE_BUTTON_SIZE);
    m_isDragging = false;
}

bool wxTopLevelWindowWasm::HasTitleBar() const
{
    // Main frame already has a native title bar.
    return !IsMainFrame() && (GetWindowStyle() & wxCAPTION) != 0;
}

wxPoint wxTopLevelWindowWasm::GetClientAreaOrigin() const
{
    wxPoint origin = wxTopLevelWindowBase::GetClientAreaOrigin();

    if (HasTitleBar())
    {
        origin.y += TITLE_BAR_HEIGHT;
    }

    return origin;
}

void wxTopLevelWindowWasm::DoGetClientSize(int *width, int *height) const
{
    wxTopLevelWindowBase::DoGetClientSize(width, height);

    if (height && HasTitleBar())
    {
        *height = wxMax(*height - TITLE_BAR_HEIGHT, 0);
    }
}

void wxTopLevelWindowWasm::DoSetClientSize(int width, int height)
{
    if (HasTitleBar())
    {
        height += TITLE_BAR_HEIGHT;
    }

    wxTopLevelWindowBase::DoSetClientSize(width, height);
}

void wxTopLevelWindowWasm::DoScreenToClient(int *x, int *y) const
{
    wxWindow::DoScreenToClient(x, y);
}

void wxTopLevelWindowWasm::DoClientToScreen(int *x, int *y) const
{
    wxWindow::DoClientToScreen(x, y);
}

void wxTopLevelWindowWasm::SetIcons(const wxIconBundle& icons)
{
    wxTopLevelWindowBase::SetIcons(icons);

    wxSize size = wxContentScaleFactor() >= 1.5 ? wxSize(32, 32) : wxSize(16, 16);

    wxIcon icon = icons.GetIcon(size, wxIconBundle::FALLBACK_NEAREST_LARGER);

    if (icon.IsOk())
    {
        icon.SyncToJs();

        EM_ASM({
            setIcon($0);
        }, icon.GetJavascriptId());
    }
}

void wxTopLevelWindowWasm::ShowWithoutActivating()
{
    Show(true);
}

bool wxTopLevelWindowWasm::ShowFullScreen(bool show, long WXUNUSED(style))
{
    if (show != IsFullScreen())
    {
        EM_ASM({
            showFullscreen($0);
        }, show);
    }

    return true;
}

bool wxTopLevelWindowWasm::IsFullScreen() const
{
    EmscriptenFullscreenChangeEvent fullscreenStatus;
    emscripten_get_fullscreen_status(&fullscreenStatus);
    return fullscreenStatus.isFullscreen;
}

void wxTopLevelWindowWasm::SetTitle(const wxString &title)
{
    m_title = title;

    if (IsMainFrame())
    {
        EM_ASM({
            document.title = UTF8ToString($0);
        }, static_cast<const char *>(title.utf8_str()));
    }
    else if (HasTitleBar())
    {
        Refresh();
    }
}

wxColour wxTopLevelWindowWasm::GetTitleBarBackgroundColour() const
{
    const wxColour& background = wxTheApp->GetPalette().titleBarBackground;
    if (background.IsOk())
        return background;

    if (wxTheApp->GetAppearance() == wxApp::Appearance::System)
        return TITLE_BAR_BACKGROUND_COLOUR;

    return wxTheApp->GetAppearance() == wxApp::Appearance::Dark
        ? TITLE_BAR_BACKGROUND_COLOUR_DARK : TITLE_BAR_BACKGROUND_COLOUR_LIGHT;
}

wxColour wxTopLevelWindowWasm::GetTitleBarForegroundColour() const
{
    if (wxTheApp->GetAppearance() == wxApp::Appearance::System)
        return TITLE_BAR_FOREGROUND_COLOUR;

    return wxTheApp->GetAppearance() == wxApp::Appearance::Dark
        ? TITLE_BAR_FOREGROUND_COLOUR_DARK : TITLE_BAR_FOREGROUND_COLOUR_LIGHT;
}

wxColour wxTopLevelWindowWasm::GetTitleBarBorderColour() const
{
    return wxTheApp->GetAppearance() == wxApp::Appearance::Dark
        ? TITLE_BAR_BORDER_COLOUR_DARK : TITLE_BAR_BORDER_COLOUR_LIGHT;
}

void wxTopLevelWindowWasm::DrawTitleText(wxDC& dc, const wxRect& rect)
{
    wxCoord textWidth;
    wxCoord textHeight;
    dc.GetTextExtent(GetTitle(), &textWidth, &textHeight);

    int textX = wxMax((rect.width - textWidth) / 2, 0);
    int textY = wxMax((rect.height - textHeight) / 2, 0);

    wxFont font = wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT).Bold();

    dc.SetTextBackground(GetTitleBarBackgroundColour());
    dc.SetTextForeground(GetTitleBarForegroundColour());
    dc.SetFont(font);

    dc.DrawText(GetTitle(), textX, textY);
}

void wxTopLevelWindowWasm::DrawMinimizeButton(wxDC& dc, const wxRect& rect)
{
    wxCoord buttonWidth = m_minimizeButtonRect.width - 2 * MINIMIZE_BUTTON_PADDING;
    wxCoord buttonHeight = m_minimizeButtonRect.height - 2 * MINIMIZE_BUTTON_PADDING;
    wxCoord buttonMargin = (rect.height - buttonHeight) / 2;

    wxCoord buttonX = wxMax(rect.x + rect.width - buttonWidth - buttonMargin, 0);
    wxCoord buttonY = rect.y + buttonMargin;

    m_minimizeButtonRect.x = buttonX - MINIMIZE_BUTTON_PADDING;
    m_minimizeButtonRect.y = buttonY - MINIMIZE_BUTTON_PADDING;

    dc.SetPen(wxPen(GetTitleBarForegroundColour(), 2));

    dc.DrawLine(buttonX, buttonY, buttonX + buttonWidth, buttonY + buttonHeight);
    dc.DrawLine(buttonX, buttonY + buttonHeight, buttonX + buttonWidth, buttonY);
}

void wxTopLevelWindowWasm::StartDrag(const wxPoint& pos)
{
    m_isDragging = true;
    m_dragOffset = pos;
    CaptureMouse();
}

void wxTopLevelWindowWasm::EndDrag()
{
    m_isDragging = false;
    ReleaseMouse();
}

void wxTopLevelWindowWasm::DragMove(const wxPoint& pos)
{
    Move(pos - m_dragOffset);
}

void wxTopLevelWindowWasm::OnNcPaint(wxNcPaintEvent& WXUNUSED(event))
{
    if (HasTitleBar())
    {
        wxWindowDC dc(this);
        wxRect ncRect(0, 0, GetSize().x, TITLE_BAR_HEIGHT);

        dc.SetBrush(GetTitleBarBackgroundColour());
        dc.SetPen(*wxTRANSPARENT_PEN);

        dc.DrawRectangle(ncRect);

        wxRect contentRect = ncRect;
        const bool hasAppearance =
            wxTheApp->GetAppearance() != wxApp::Appearance::System;

        if (hasAppearance)
            contentRect.height -= 1;

        DrawTitleText(dc, contentRect);
        DrawMinimizeButton(dc, contentRect);

        if (hasAppearance)
        {
            dc.SetBrush(GetTitleBarBorderColour());
            dc.SetPen(*wxTRANSPARENT_PEN);
            dc.DrawRectangle(0, ncRect.GetBottom(), ncRect.width, 1);
        }
    }
}

void wxTopLevelWindowWasm::OnMouseDown(wxMouseEvent& event)
{
    if (HasTitleBar())
    {
        wxPoint pos = event.GetPosition() + GetClientAreaOrigin();

        if (pos.y < TITLE_BAR_HEIGHT && !m_minimizeButtonRect.Contains(pos))
        {
            StartDrag(pos);
        }
    }
}

void wxTopLevelWindowWasm::OnMouseUp(wxMouseEvent& event)
{
    if (m_isDragging)
    {
        EndDrag();
    }

    if (HasTitleBar())
    {
        wxPoint pos = event.GetPosition() + GetClientAreaOrigin();

        if (m_minimizeButtonRect.Contains(pos))
        {
            Close();
        }
    }
}

void wxTopLevelWindowWasm::OnMotion(wxMouseEvent& event)
{
    if (m_isDragging)
    {
        if (event.Dragging())
        {
            DragMove(ClientToScreen(event.GetPosition()));
        }
        else
        {
            EndDrag();
        }
    }
}
