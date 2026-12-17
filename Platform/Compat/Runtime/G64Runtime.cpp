// Generals64 non-Windows runtime shims built on SDL3.
// Implements the handful of Win32 calls the engine makes outside the
// SDL platform layer: async key polling, quitting, and the user folder.
#include <SDL3/SDL.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>
#include <errno.h>

static SDL_Scancode VkToScancode(int vk)
{
	if (vk >= 'A' && vk <= 'Z') return (SDL_Scancode)(SDL_SCANCODE_A + (vk - 'A'));
	if (vk >= '1' && vk <= '9') return (SDL_Scancode)(SDL_SCANCODE_1 + (vk - '1'));
	if (vk == '0') return SDL_SCANCODE_0;
	if (vk >= 0x70 && vk <= 0x7B) return (SDL_Scancode)(SDL_SCANCODE_F1 + (vk - 0x70));
	switch (vk)
	{
	case 0x08: return SDL_SCANCODE_BACKSPACE;
	case 0x09: return SDL_SCANCODE_TAB;
	case 0x0D: return SDL_SCANCODE_RETURN;
	case 0x13: return SDL_SCANCODE_PAUSE;
	case 0x1B: return SDL_SCANCODE_ESCAPE;
	case 0x20: return SDL_SCANCODE_SPACE;
	case 0x21: return SDL_SCANCODE_PAGEUP;
	case 0x22: return SDL_SCANCODE_PAGEDOWN;
	case 0x23: return SDL_SCANCODE_END;
	case 0x24: return SDL_SCANCODE_HOME;
	case 0x25: return SDL_SCANCODE_LEFT;
	case 0x26: return SDL_SCANCODE_UP;
	case 0x27: return SDL_SCANCODE_RIGHT;
	case 0x28: return SDL_SCANCODE_DOWN;
	case 0x2D: return SDL_SCANCODE_INSERT;
	case 0x2E: return SDL_SCANCODE_DELETE;
	case 0xA0: return SDL_SCANCODE_LSHIFT;
	case 0xA1: return SDL_SCANCODE_RSHIFT;
	case 0xA2: return SDL_SCANCODE_LCTRL;
	case 0xA3: return SDL_SCANCODE_RCTRL;
	case 0xA4: return SDL_SCANCODE_LALT;
	case 0xA5: return SDL_SCANCODE_RALT;
	default: return SDL_SCANCODE_UNKNOWN;
	}
}

short GetAsyncKeyState(int vk)
{
	const bool *keys = SDL_GetKeyboardState(nullptr);
	if (!keys) return 0;
	bool down = false;
	switch (vk)
	{
	case 0x10: down = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]; break;
	case 0x11: down = keys[SDL_SCANCODE_LCTRL] || keys[SDL_SCANCODE_RCTRL]; break;
	case 0x12: down = keys[SDL_SCANCODE_LALT] || keys[SDL_SCANCODE_RALT]; break;
	case 0x01: down = (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_LMASK) != 0; break;
	case 0x02: down = (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_RMASK) != 0; break;
	case 0x04: down = (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_MMASK) != 0; break;
	default:
	{
		SDL_Scancode sc = VkToScancode(vk);
		down = sc != SDL_SCANCODE_UNKNOWN && keys[sc];
	}
	}
	return down ? (short)0x8000 : 0;
}

void PostQuitMessage(int)
{
	SDL_Event ev;
	SDL_zero(ev);
	ev.type = SDL_EVENT_QUIT;
	SDL_PushEvent(&ev);
}

// "My Documents" equivalent. On Android this is the app-specific external
// storage directory (no permission needed, user-visible via USB/file apps).
int SHGetSpecialFolderPathA(void *, char *path, int, int create)
{
	const char *base = nullptr;
#ifdef __ANDROID__
	base = SDL_GetAndroidExternalStoragePath();
#endif
	char *pref = nullptr;
	if (!base)
	{
		pref = SDL_GetPrefPath("Generals64", "ZeroHour");
		base = pref;
	}
	if (!base) return 0;
	snprintf(path, 260, "%s", base);
	size_t len = strlen(path);
	if (len > 0 && path[len - 1] == '/') path[len - 1] = '\0';
	if (create) mkdir(path, 0755);
	SDL_free(pref);
	return 1;
}

#ifdef __ANDROID__
#include <android/log.h>
#include <pthread.h>
#include <unistd.h>

static int s_logPipe[2] = { -1, -1 };

static void *LogcatPump(void *)
{
	char buf[1024];
	size_t used = 0;
	for (;;)
	{
		ssize_t n = read(s_logPipe[0], buf + used, sizeof(buf) - 1 - used);
		if (n <= 0) break;
		used += (size_t)n;
		buf[used] = '\0';
		char *start = buf;
		while (char *nl = strchr(start, '\n'))
		{
			*nl = '\0';
			__android_log_write(ANDROID_LOG_INFO, "Generals64", start);
			start = nl + 1;
		}
		used = strlen(start);
		memmove(buf, start, used);
		if (used == sizeof(buf) - 1)
		{
			buf[used] = '\0';
			__android_log_write(ANDROID_LOG_INFO, "Generals64", buf);
			used = 0;
		}
	}
	return nullptr;
}

void G64_RedirectStdioToLogcat()
{
	if (s_logPipe[0] != -1 || pipe(s_logPipe) != 0) return;
	dup2(s_logPipe[1], STDOUT_FILENO);
	dup2(s_logPipe[1], STDERR_FILENO);
	pthread_t t;
	if (pthread_create(&t, nullptr, LogcatPump, nullptr) == 0)
		pthread_detach(t);
}
#endif

int GetSystemMetrics(int index)
{
	SDL_DisplayID display = SDL_GetPrimaryDisplay();
	const SDL_DisplayMode *mode = display ? SDL_GetDesktopDisplayMode(display) : nullptr;
	if (!mode) return index == 0 ? 1280 : 720;
	return index == 0 ? mode->w : (index == 1 ? mode->h : 0);
}
