// Generals64 Android: UTF-8 implementations of Win32 code-page conversion.
#include <wchar.h>
#include <stddef.h>

// Returns number of wide chars written (or required when dstLen == 0),
// including the terminator when srcLen == -1, matching Win32 semantics.
int MultiByteToWideChar(unsigned int, unsigned int, const char *src, int srcLen, wchar_t *dst, int dstLen)
{
	if (!src) return 0;
	const unsigned char *s = (const unsigned char *)src;
	size_t n = srcLen < 0 ? __builtin_strlen(src) + 1 : (size_t)srcLen;
	int out = 0;
	for (size_t i = 0; i < n;)
	{
		unsigned int c = s[i++];
		if (c >= 0xC0 && c < 0xE0 && i < n) c = ((c & 0x1F) << 6) | (s[i++] & 0x3F);
		else if (c >= 0xE0 && c < 0xF0 && i + 1 < n) { c = ((c & 0x0F) << 12) | ((s[i] & 0x3F) << 6) | (s[i + 1] & 0x3F); i += 2; }
		else if (c >= 0xF0 && i + 2 < n) { c = ((c & 0x07) << 18) | ((s[i] & 0x3F) << 12) | ((s[i + 1] & 0x3F) << 6) | (s[i + 2] & 0x3F); i += 3; }
		else if (c >= 0x80) c = 0xFFFD;
		if (dstLen > 0) { if (out >= dstLen) return 0; dst[out] = (wchar_t)c; }
		++out;
	}
	return out;
}

int WideCharToMultiByte(unsigned int, unsigned int, const wchar_t *src, int srcLen, char *dst, int dstLen, const char *, int *usedDefault)
{
	if (usedDefault) *usedDefault = 0;
	if (!src) return 0;
	size_t n = srcLen < 0 ? wcslen(src) + 1 : (size_t)srcLen;
	int out = 0;
	for (size_t i = 0; i < n; ++i)
	{
		unsigned int c = (unsigned int)src[i];
		unsigned char buf[4]; int len;
		if (c < 0x80) { buf[0] = (unsigned char)c; len = 1; }
		else if (c < 0x800) { buf[0] = 0xC0 | (c >> 6); buf[1] = 0x80 | (c & 0x3F); len = 2; }
		else if (c < 0x10000) { buf[0] = 0xE0 | (c >> 12); buf[1] = 0x80 | ((c >> 6) & 0x3F); buf[2] = 0x80 | (c & 0x3F); len = 3; }
		else { buf[0] = 0xF0 | (c >> 18); buf[1] = 0x80 | ((c >> 12) & 0x3F); buf[2] = 0x80 | ((c >> 6) & 0x3F); buf[3] = 0x80 | (c & 0x3F); len = 4; }
		if (dstLen > 0) { if (out + len > dstLen) return 0; for (int k = 0; k < len; ++k) dst[out + k] = (char)buf[k]; }
		out += len;
	}
	return out;
}
