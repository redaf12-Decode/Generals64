#include "ShaderCompiler.h"
#include <cstdio>
#ifdef __ANDROID__
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>
#endif

namespace Render
{

std::vector<uint8_t> LoadShaderBytecode(const char* filePath)
{
#ifdef __ANDROID__
    // SPIR-V blobs ship inside the APK (assets/Shaders/spirv). SDL's IOStream
    // resolves relative paths against the APK asset manager on Android.
    size_t len = 0;
    if (void* blob = SDL_LoadFile(filePath, &len))
    {
        std::vector<uint8_t> data((uint8_t*)blob, (uint8_t*)blob + len);
        SDL_free(blob);
        return data;
    }
#endif
    FILE* f = fopen(filePath, "rb");
    if (!f)
        return {};

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (size <= 0)
    {
        fclose(f);
        return {};
    }

    std::vector<uint8_t> data(size);
    size_t read = fread(data.data(), 1, size, f);
    fclose(f);

    if ((long)read != size)
        return {};

    return data;
}

bool ShaderBytecodeExists(const char* filePath)
{
#ifdef __ANDROID__
    if (SDL_IOStream* io = SDL_IOFromFile(filePath, "rb"))
    {
        SDL_CloseIO(io);
        return true;
    }
#endif
    FILE* f = fopen(filePath, "rb");
    if (f)
    {
        fclose(f);
        return true;
    }
    return false;
}

} // namespace Render
