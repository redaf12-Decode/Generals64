#pragma once
// Generals64 non-Windows: Windows-style path handling for game data.
// Game data and engine code reference files with backslashes and
// arbitrary letter case ("Data\\INI\\Object\\..."); Android/Linux
// file systems are case-sensitive. G64_ResolvePath converts separators and,
// when the literal path does not exist, matches each path component
// case-insensitively against the directory contents. If no match exists,
// the separator-normalized input is returned (so writes create new files
// at the expected location). Results are cached.
#ifndef _WIN32
#include <string>
std::string G64_ResolvePath(const char *path);
#endif
