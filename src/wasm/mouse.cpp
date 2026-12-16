/////////////////////////////////////////////////////////////////////////////
// Name:        src/wasm/mouse.cpp
// Purpose      Mouse event converter
// Author:      Adam Hilss
// Copyright:   (c) 2022 Adam Hilss
// Licence:     LGPL v2
/////////////////////////////////////////////////////////////////////////////

#include "wx/wxprec.h"

#include "wx/app.h"
#include "wx/event.h"
#include "wx/popupwin.h"
#include "wx/weakref.h"
#include "wx/window.h"
#include "wx/wasm/private/keyboard.h"
#include "wx/wasm/private/mouse.h"
#include "wx/log.h"
#include <emscripten/html5.h>

//#define HAS_MOUSE_DETAIL

namespace
{

wxEventType GetMouseDownEventType(int button, int numClicks)
{
    switch (button)
    {
        case 0:
            return numClicks % 2 == 1 ? wxEVT_LEFT_DOWN : wxEVT_LEFT_DCLICK;
            break;
        case 1:
            return numClicks % 2 == 1 ? wxEVT_MIDDLE_DOWN : wxEVT_MIDDLE_DCLICK;
            break;
        case 2:
            return numClicks % 2 == 1 ? wxEVT_RIGHT_DOWN : wxEVT_RIGHT_DCLICK;
            break;
        default:
            wxFAIL_MSG(wxT("invalid mouse button"));
            return wxEVT_NULL;
            break;
    }
}

wxEventType GetMouseUpEventType(int button)
{
    switch (button)
    {
        case 0:
            return wxEVT_LEFT_UP;
            break;
        case 1:
            return wxEVT_MIDDLE_UP;
            break;
        case 2:
            return wxEVT_RIGHT_UP;
            break;
        default:
            wxFAIL_MSG(wxT("invalid mouse button"));
            return wxEVT_NULL;
            break;
    }
}

wxEventType GetMouseEventType(int emscriptenEventType,
                              const EmscriptenMouseEvent &event)
{
    wxEventType eventType;
    std::string eventName;

#ifdef HAS_MOUSE_DETAIL
    int clickCount = event.detail;
#else
    int clickCount = 1;
#endif

    switch (emscriptenEventType)
    {
        case EMSCRIPTEN_EVENT_MOUSEDOWN:
            eventName = "MOUSEDOWN";
            eventType = GetMouseDownEventType(event.button, clickCount);
            break;
        case EMSCRIPTEN_EVENT_MOUSEUP:
            eventName = "MOUSEUP";
            eventType = GetMouseUpEventType(event.button);
            break;
        case EMSCRIPTEN_EVENT_MOUSEMOVE:
            eventName = "MOUSEMOVE";
            eventType = wxEVT_MOTION;
            break;
        case EMSCRIPTEN_EVENT_MOUSEENTER:
            eventName = "MOUSEENTER";
            eventType = wxEVT_ENTER_WINDOW;
            break;
        case EMSCRIPTEN_EVENT_MOUSELEAVE:
            eventName = "MOUSELEAVE";
            eventType = wxEVT_LEAVE_WINDOW;
            break;
        case EMSCRIPTEN_EVENT_CLICK:
            eventName = "CLICK";
            eventType = wxEVT_NULL;
            break;
        case EMSCRIPTEN_EVENT_DBLCLICK:
            eventName = "DBLCLICK";
            eventType = wxEVT_NULL;
            break;
        default:
            wxFAIL_MSG(wxT("invalid mouse event type"));
            eventType = wxEVT_NULL;
            break;
    }

    //printf("event: %s\n", eventName.c_str());

    return eventType;
}

void SetKeyboardState(bool ctrlKey,
                      bool shiftKey,
                      bool altKey,
                      bool metaKey,
                      wxMouseEvent *event)
{
    if ((wxGetOsVersion() & wxOS_MAC) != 0)
    {
        event->SetControlDown(metaKey);
        event->SetMetaDown(false);
    }
    else
    {
        event->SetControlDown(ctrlKey);
        event->SetMetaDown(metaKey);
    }
    event->SetShiftDown(shiftKey);
    event->SetAltDown(altKey);
    event->SetRawControlDown(ctrlKey);
}

void SetMouseState(long targetX,
                   long targetY,
                   unsigned short buttons,
                   wxMouseState *event)
{
    event->SetX(targetX);
    event->SetY(targetY);
    event->SetLeftDown((buttons & 1) != 0);
    event->SetRightDown((buttons & 2) != 0);
    event->SetMiddleDown((buttons & 4) != 0);
    event->SetAux1Down(false);
    event->SetAux2Down(false);
}

void InitMouseEventCommon(const EmscriptenMouseEvent& emscriptenEvent, wxMouseEvent *event)
{
    SetKeyboardState(emscriptenEvent.ctrlKey,
                     emscriptenEvent.shiftKey,
                     emscriptenEvent.altKey,
                     emscriptenEvent.metaKey,
                     event);
    SetMouseState(emscriptenEvent.targetX,
                  emscriptenEvent.targetY,
                  emscriptenEvent.buttons,
                  event);
}

} // anonymous namespace

bool EmscriptenWheelEventToWXEvent(const EmscriptenWheelEvent &emscriptenEvent,
                                   wxOrientation orientation,
                                   wxMouseEvent *mouseEvent)
{
    float delta = orientation == wxHORIZONTAL ? emscriptenEvent.deltaX
                                              : -emscriptenEvent.deltaY;

    if (delta == 0)
    {
        return false;
    }

    mouseEvent->SetEventType(wxEVT_MOUSEWHEEL);
    InitMouseEventCommon(emscriptenEvent.mouse, mouseEvent);

    mouseEvent->m_wheelAxis =
        orientation == wxHORIZONTAL ? wxMOUSE_WHEEL_HORIZONTAL
        : wxMOUSE_WHEEL_VERTICAL;

    mouseEvent->m_wheelRotation = delta;
    mouseEvent->m_wheelDelta = 10;

    mouseEvent->m_linesPerAction = 1;
    mouseEvent->m_columnsPerAction = 1;

    return true;
}

bool EmscriptenMouseEventToWXEvent(int emscriptenEventType,
                                   const EmscriptenMouseEvent &emscriptenEvent,
                                   wxMouseEvent *mouseEvent)
{
    wxEventType eventType = GetMouseEventType(emscriptenEventType, emscriptenEvent);
    if (eventType == wxEVT_NULL)
    {
        return false;
    }

    mouseEvent->SetEventType(eventType);
    InitMouseEventCommon(emscriptenEvent, mouseEvent);

    if (eventType == wxEVT_MOTION)
    {
        mouseEvent->m_clickCount = 0;
    }
    else if (eventType == wxEVT_RIGHT_DCLICK ||
             eventType == wxEVT_MIDDLE_DCLICK ||
             eventType == wxEVT_LEFT_DCLICK)
    {
        mouseEvent->m_clickCount = 2;
    }
    else
    {
        mouseEvent->m_clickCount = 1;
    }

    //printf("mouse event type: %d\n", emscriptenEventType);
    //printf("mouse button: %d\n", emscriptenEvent.button);
    //printf("click count: %ld\n", emscriptenEvent.detail);
    //printf("mouse: left down: %d, right down: %d\n",
    //        mouseEvent->LeftIsDown(), mouseEvent->RightIsDown());

    return true;
}

namespace
{

enum class TouchMode { Idle, Mouse, PendingPan, Panning };

struct TouchState
{
    TouchMode mode = TouchMode::Idle;
    long id = 0;
    wxWeakRef<wxWindow> target;
    wxPoint previous;
    double startTime = 0;
};

TouchState touch;

void SendTouchMouseEvent(wxApp& app, const EmscriptenTouchEvent& input,
                         wxEventType type, const wxPoint& pos)
{
    wxMouseEvent event(type);
    SetKeyboardState(input.ctrlKey, input.shiftKey, input.altKey, input.metaKey, &event);
    event.SetPosition(pos);
    event.SetLeftDown(type != wxEVT_LEFT_UP);
    event.m_clickCount = type == wxEVT_MOTION ? 0 : 1;

    if (type == wxEVT_LEFT_DOWN)
    {
        wxMouseEvent move(event);
        move.SetEventType(wxEVT_MOTION);
        move.SetLeftDown(false);
        move.m_clickCount = 0;
        app.HandleMouseEvent(&move);
    }
    app.HandleMouseEvent(&event);
}

void SendPan(const wxPoint& pos, bool start, bool end)
{
    wxPanGestureEvent pan(touch.target->GetId());
    pan.SetEventObject(touch.target.get());
    pan.SetPosition(touch.target->ScreenToClient(pos));
    pan.SetDelta(wxPoint(0, pos.y - touch.previous.y));
    pan.SetGestureStart(start);
    pan.SetGestureEnd(end);
    touch.previous = pos;
    touch.target->HandleWindowEvent(pan);
}

void UpdateTouch(wxApp& app, int type, const EmscriptenTouchEvent& input,
                 const wxPoint& pos)
{
    const bool cancelled = type == EMSCRIPTEN_EVENT_TOUCHCANCEL;
    const bool ended = cancelled || type == EMSCRIPTEN_EVENT_TOUCHEND;
    if (touch.mode != TouchMode::Mouse)
    {
        if (!touch.target || !touch.target->IsEnabled() ||
            !touch.target->IsShownOnScreen() || !touch.target->IsVerticalPanEnabled())
            return;

        if (touch.mode == TouchMode::Panning)
        {
            SendPan(cancelled ? touch.previous : pos, false, ended);
            return;
        }

        if (cancelled)
            return;

        const wxPoint delta = pos - touch.previous;
        const int threshold = 6; // Canvas coordinates are CSS pixels.
        const bool moved = abs(delta.x) >= threshold || abs(delta.y) >= threshold;
        if (!moved && !ended)
            return;

        // Lists allow hold-to-drag. Popup menus keep scrolling after a hold.
        bool heldForDrag = input.timestamp - touch.startTime >= 400;
#if wxUSE_POPUPWIN
        if (wxDynamicCast(touch.target.get(), wxPopupWindow))
            heldForDrag = false;
#endif
        if (moved && !heldForDrag && abs(delta.y) >= abs(delta.x))
        {
            touch.mode = TouchMode::Panning;
            SendPan(pos, true, ended);
            return;
        }

        // A popup or a layout change may have replaced the original target.
        if (app.GetMouseWindow(touch.previous) != touch.target.get())
            return;

        touch.mode = TouchMode::Mouse;
        SendTouchMouseEvent(app, input, wxEVT_LEFT_DOWN, touch.previous);
    }

    SendTouchMouseEvent(app, input, ended ? wxEVT_LEFT_UP : wxEVT_MOTION, pos);

    if (type == EMSCRIPTEN_EVENT_TOUCHEND)
    {
        // Focus must be requested during the gesture that tapped the editor.
        using Keyboard = wxWindow::TouchKeyboard;
        Keyboard mode = Keyboard::None;
        wxWindow* target = touch.target.get();

        if (target && target == wxWindow::DoFindFocus() &&
            target->IsEnabled() && target->IsShownOnScreen() &&
            target->GetScreenRect().Contains(pos))
            mode = target->GetTouchKeyboard();

        if (mode == Keyboard::None)
            wxWasmHideKeyboard();
        else
            wxWasmShowKeyboard(mode == Keyboard::Numeric, pos);
    }
}

} // anonymous namespace

void wxWasmResetTouch()
{
    touch.mode = TouchMode::Idle;
    touch.target.Release();
}

bool wxWasmHandleTouch(wxApp& app, int type, const EmscriptenTouchEvent& input)
{
    if (type == EMSCRIPTEN_EVENT_TOUCHSTART)
    {
        if (touch.mode != TouchMode::Idle || input.numTouches != 1)
            return touch.mode != TouchMode::Idle;

        const EmscriptenTouchPoint& point = input.touches[0];
        touch.id = point.identifier;
        touch.previous = wxPoint(point.targetX, point.targetY);
        touch.startTime = input.timestamp;
        wxWindow* window = app.GetMouseWindow(touch.previous);
        touch.target = window;
        // A captured popup also receives touches outside it for dismissal.
        if (window && window->IsVerticalPanEnabled() && window->IsEnabled() &&
            window->GetScreenRect().Contains(touch.previous))
        {
            touch.mode = TouchMode::PendingPan;
        }
        else
        {
            touch.mode = TouchMode::Mouse;
            SendTouchMouseEvent(app, input, wxEVT_LEFT_DOWN, touch.previous);
        }
        return true;
    }

    if (touch.mode == TouchMode::Idle)
        return false;

    for (int i = 0; i < input.numTouches; ++i)
    {
        const EmscriptenTouchPoint& point = input.touches[i];
        if (point.identifier == touch.id && point.isChanged)
        {
            UpdateTouch(app, type, input, wxPoint(point.targetX, point.targetY));
            if (type != EMSCRIPTEN_EVENT_TOUCHMOVE)
                wxWasmResetTouch();
            break;
        }
    }
    return true;
}
