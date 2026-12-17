// SDLTouchInput - touch gestures -> synthetic SDL mouse events.
// See SDLTouchInput.h for the gesture map.
#ifdef USE_SDL

#include "SDLTouchInput.h"
#include "SDLMouse.h"

#include <cmath>

namespace
{
    constexpr float kDragThresholdPx   = 18.0f;  // movement before a tap becomes a drag
    constexpr Uint64 kLongPressMs      = 450;    // hold time for right click
    constexpr Uint64 kDoubleTapMs      = 350;
    constexpr float kDoubleTapPx       = 40.0f;
    constexpr float kPinchStepPx       = 40.0f;  // finger-distance change per wheel notch

    struct Finger { SDL_FingerID id = 0; float x = 0, y = 0; bool active = false; };

    struct TouchState
    {
        Finger f[2];
        int count = 0;

        // single-finger gesture
        float startX = 0, startY = 0;
        Uint64 startMs = 0;
        bool leftDown = false;      // left button currently held (drag)
        bool cancelled = false;     // gesture turned into a 2-finger gesture

        // two-finger gesture
        bool rightDown = false;
        float pinchRef = 0;

        // double tap
        Uint64 lastTapMs = 0;
        float lastTapX = -1000, lastTapY = -1000;
    } s;

    void ToPixels(const SDL_TouchFingerEvent& t, float& x, float& y)
    {
        int w = 0, h = 0;
        if (SDL_Window* win = SDL_GetWindowFromID(t.windowID))
            SDL_GetWindowSize(win, &w, &h);
        x = t.x * (float)w;
        y = t.y * (float)h;
    }

    void Motion(SDLMouse* m, float x, float y)
    {
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.x = x; e.motion.y = y;
        m->HandleSDLEvent(e);
    }

    void Button(SDLMouse* m, Uint8 button, bool down, float x, float y, Uint8 clicks = 1)
    {
        SDL_Event e{};
        e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.button = button;
        e.button.down = down;
        e.button.clicks = clicks;
        e.button.x = x; e.button.y = y;
        m->HandleSDLEvent(e);
    }

    void Wheel(SDLMouse* m, float notches, float x, float y)
    {
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_WHEEL;
        e.wheel.y = notches;
        e.wheel.mouse_x = x; e.wheel.mouse_y = y;
        m->HandleSDLEvent(e);
    }

    int Slot(SDL_FingerID id)
    {
        for (int i = 0; i < 2; ++i)
            if (s.f[i].active && s.f[i].id == id) return i;
        return -1;
    }

    float Dist() { return std::hypot(s.f[0].x - s.f[1].x, s.f[0].y - s.f[1].y); }
    float CX()   { return (s.f[0].x + s.f[1].x) * 0.5f; }
    float CY()   { return (s.f[0].y + s.f[1].y) * 0.5f; }
}

namespace Platform
{

void ResetTouchState(SDLMouse* m)
{
    if (m)
    {
        if (s.leftDown)  Button(m, SDL_BUTTON_LEFT, false, s.startX, s.startY);
        if (s.rightDown) Button(m, SDL_BUTTON_RIGHT, false, CX(), CY());
    }
    s = TouchState{};
}

bool HandleTouchEvent(const SDL_Event& event, SDLMouse* m)
{
    if (event.type != SDL_EVENT_FINGER_DOWN && event.type != SDL_EVENT_FINGER_UP &&
        event.type != SDL_EVENT_FINGER_MOTION && event.type != SDL_EVENT_FINGER_CANCELED)
        return false;
    if (!m)
        return true;

    const SDL_TouchFingerEvent& t = event.tfinger;
    float x, y;
    ToPixels(t, x, y);
    const Uint64 now = SDL_GetTicks();

    switch (event.type)
    {
    case SDL_EVENT_FINGER_DOWN:
    {
        if (s.count >= 2)
            return true; // ignore third+ fingers
        int i = s.f[0].active ? 1 : 0;
        s.f[i] = { t.fingerID, x, y, true };
        ++s.count;

        if (s.count == 1)
        {
            s.startX = x; s.startY = y; s.startMs = now;
            s.leftDown = false; s.cancelled = false;
            Motion(m, x, y);
        }
        else // second finger: switch to camera gesture
        {
            if (s.leftDown) { Button(m, SDL_BUTTON_LEFT, false, s.startX, s.startY); s.leftDown = false; }
            s.cancelled = true;
            s.pinchRef = Dist();
            Motion(m, CX(), CY());
            Button(m, SDL_BUTTON_RIGHT, true, CX(), CY());
            s.rightDown = true;
        }
        break;
    }

    case SDL_EVENT_FINGER_MOTION:
    {
        int i = Slot(t.fingerID);
        if (i < 0) break;
        s.f[i].x = x; s.f[i].y = y;

        if (s.count == 2 && s.rightDown)
        {
            Motion(m, CX(), CY());
            const float d = Dist();
            const float delta = d - s.pinchRef;
            if (std::fabs(delta) >= kPinchStepPx)
            {
                const float notches = std::trunc(delta / kPinchStepPx);
                Wheel(m, notches, CX(), CY());
                s.pinchRef += notches * kPinchStepPx;
            }
        }
        else if (s.count == 1 && !s.cancelled)
        {
            if (!s.leftDown && std::hypot(x - s.startX, y - s.startY) > kDragThresholdPx)
            {
                Motion(m, s.startX, s.startY);
                Button(m, SDL_BUTTON_LEFT, true, s.startX, s.startY);
                s.leftDown = true;
            }
            Motion(m, x, y);
        }
        break;
    }

    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED:
    {
        int i = Slot(t.fingerID);
        if (i < 0) break;
        s.f[i].x = x; s.f[i].y = y;

        if (s.count == 2)
        {
            if (s.rightDown)
            {
                // Short two-finger tap without movement -> engine sees a right click.
                Button(m, SDL_BUTTON_RIGHT, false, CX(), CY());
                s.rightDown = false;
            }
            s.f[i].active = false;
            --s.count;
            break; // remaining finger does nothing until lifted
        }

        s.f[i].active = false;
        s.count = 0;
        if (s.cancelled || event.type == SDL_EVENT_FINGER_CANCELED)
        {
            if (s.leftDown) Button(m, SDL_BUTTON_LEFT, false, x, y);
            s.leftDown = false;
            break;
        }

        if (s.leftDown)
        {
            Motion(m, x, y);
            Button(m, SDL_BUTTON_LEFT, false, x, y);
            s.leftDown = false;
        }
        else if (now - s.startMs >= kLongPressMs)
        {
            Button(m, SDL_BUTTON_RIGHT, true, s.startX, s.startY);
            Button(m, SDL_BUTTON_RIGHT, false, s.startX, s.startY);
        }
        else
        {
            const bool dbl = (now - s.lastTapMs) <= kDoubleTapMs &&
                             std::hypot(s.startX - s.lastTapX, s.startY - s.lastTapY) <= kDoubleTapPx;
            Button(m, SDL_BUTTON_LEFT, true, s.startX, s.startY, dbl ? 2 : 1);
            Button(m, SDL_BUTTON_LEFT, false, s.startX, s.startY);
            s.lastTapMs = dbl ? 0 : now;
            s.lastTapX = s.startX; s.lastTapY = s.startY;
        }
        break;
    }
    }
    return true;
}

} // namespace Platform

#endif // USE_SDL
