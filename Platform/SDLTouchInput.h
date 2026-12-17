// SDLTouchInput - translate touch-screen gestures into the mouse events the
// RTS engine already understands (Android / touch devices).
//
//   1 finger tap            -> left click (double tap -> double click)
//   1 finger drag           -> left drag (selection box)
//   1 finger long press     -> right click (cancel / deselect)
//   2 finger drag           -> right-button drag (camera pan / RMB scroll)
//   2 finger tap            -> right click
//   2 finger pinch          -> mouse wheel (camera zoom)
#pragma once

#include <SDL3/SDL.h>

class SDLMouse;

namespace Platform
{
    // Returns true when the event was a touch event and was consumed.
    bool HandleTouchEvent(const SDL_Event& event, SDLMouse* mouse);

    // Release any button held by an unfinished gesture and forget all
    // fingers (app sent to background mid-gesture: FINGER_UP never arrives).
    void ResetTouchState(SDLMouse* mouse);
}
