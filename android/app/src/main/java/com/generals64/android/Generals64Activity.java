package com.generals64.android;

import org.libsdl.app.SDLActivity;

/**
 * Generals64 entry point. SDLActivity loads libSDL3.so and libmain.so
 * (the game, built from the repository CMakeLists.txt) and calls SDL_main.
 *
 * Game data (your own copy of Zero Hour) goes in
 *   /sdcard/Android/data/com.generals64.android/files/
 */
public class Generals64Activity extends SDLActivity {
    @Override
    protected String[] getLibraries() {
        return new String[] { "c++_shared", "SDL3", "main" };
    }
}
