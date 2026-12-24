#include <port_freeimage/FreeImage.h>
// FreeImage uses this name for its save flag, libpng for a zlib level.
#undef PNG_Z_DEFAULT_COMPRESSION
#include <port_png/png.h>
#include <cstdio>

int main()
{
    FreeImage_Initialise(TRUE);
    FIBITMAP *image = FreeImage_Allocate(2, 2, 24);
    FIMEMORY *stream = FreeImage_OpenMemory();
    RGBQUAD pixel{};
    pixel.rgbRed = 213;
    pixel.rgbGreen = 71;
    pixel.rgbBlue = 19;
    BYTE *bytes = nullptr;
    DWORD length = 0;
    bool ok = image && stream && FreeImage_SetPixelColor(image, 1, 0, &pixel)
        && FreeImage_SaveToMemory(FIF_PNG, image, stream)
        && FreeImage_AcquireMemory(stream, &bytes, &length)
        && length >= 8 && png_sig_cmp(bytes, 0, 8) == 0
        && FreeImage_SeekMemory(stream, 0, SEEK_SET);
    FIBITMAP *decoded = ok ? FreeImage_LoadFromMemory(FIF_PNG, stream) : nullptr;
    RGBQUAD actual{};
    ok = decoded && FreeImage_GetWidth(decoded) == 2 && FreeImage_GetHeight(decoded) == 2
        && FreeImage_GetPixelColor(decoded, 1, 0, &actual)
        && actual.rgbRed == pixel.rgbRed && actual.rgbGreen == pixel.rgbGreen
        && actual.rgbBlue == pixel.rgbBlue;
    if (decoded) FreeImage_Unload(decoded);
    if (stream) FreeImage_CloseMemory(stream);
    if (image) FreeImage_Unload(image);
    FreeImage_DeInitialise();
    return ok ? 0 : 1;
}
