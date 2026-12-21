#include "ctp2_config.h"
#include "c3.h"

#ifdef __AUI_USE_SDL__

#include "aui_ui.h"
#include "aui_uniqueid.h"
#include "aui_sdl.h"
#include "keypress.h"
#include "SlicEngine.h"
#include "c3ui.h"
#include "aui_sdlsurface.h"

extern C3UI *g_c3ui;

SDL_Surface *aui_SDL::m_lpdd = 0;
uint32 aui_SDL::m_SDLClassId = aui_UniqueId();
sint32 aui_SDL::m_SDLRefCount = 0;

// SKIP_SDL2_EVENT_ISSUES: TODO: handle SDL2 new keyboard-events especially for unicode characters:
//    SDL_TEXTEDITING,            /**< Keyboard text editing (composition) */
//    SDL_TEXTINPUT,              /**< Keyboard text input */
//    SDL_KEYMAPCHANGED           /**< Keymap changed due to a system event such as an
//                                     input language or keyboard layout change.
//                                */
#define k_INJECT_UITRIGGER_MSG (0x8000 + 100)
#define k_INJECT_FILE "H:\\mom_inject.txt"

void MoM_WindowsMessageHook(void * userdata, void * hWnd,
                            unsigned int message, Uint64 wParam, Sint64 lParam)
{
	if (message == k_INJECT_UITRIGGER_MSG)
	{
		FILE * f = fopen(k_INJECT_FILE, "rb");
		if (f)
		{
			char nameBuf[512];
			size_t n = fread(nameBuf, 1, sizeof(nameBuf) - 1, f);
			fclose(f);
			while (n > 0 && (nameBuf[n-1] == '\n' || nameBuf[n-1] == '\r' || nameBuf[n-1] == ' '))
				n--;
			nameBuf[n] = 0;
			if (strncmp(nameBuf, "capture:", 8) == 0)
			{
				aui_SDLSurface *surface = g_c3ui
					? dynamic_cast<aui_SDLSurface *>(g_c3ui->Primary()) : NULL;
				if (surface)
					SDL_SaveBMP(surface->GetSDLSurface(), nameBuf + 8);
			}
			else if (strncmp(nameBuf, "key:", 4) == 0 && nameBuf[4] != '\0')
			{
				ui_HandleKeypress((WPARAM)(unsigned char)nameBuf[4], 0);
			}
			else if (g_slicEngine)
			{
				g_slicEngine->RunUITriggers(nameBuf);
			}
		}
	}
}

int FilterEvents(void* userData, SDL_Event *event)
{
	switch(event->type)
	{
		// Quit event
		case SDL_QUIT:
		// Keyboard events
		case SDL_KEYDOWN:
		case SDL_KEYUP:
		case SDL_TEXTINPUT:
		// Mouse events
		case SDL_MOUSEMOTION:
		case SDL_MOUSEBUTTONDOWN:
		case SDL_MOUSEBUTTONUP:
		case SDL_MOUSEWHEEL:
		// Window event
		case SDL_WINDOWEVENT:
			return 1;
		default:
			return 0;
	}
}

AUI_ERRCODE aui_SDL::InitCommon(BOOL useExclusiveMode)
{
	m_exclusiveMode = useExclusiveMode;

//	SDL Init is done in CivApp::InitializeApp
/*	int rc = SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTTHREAD |
	                  SDL_INIT_AUDIO | SDL_INIT_TIMER);

	if (0 != rc) {
		fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return AUI_ERRCODE_CREATEFAILED;
	}
*/

	SDL_SetEventFilter(FilterEvents, NULL);
	SDL_SetWindowsMessageHook(MoM_WindowsMessageHook, NULL);

	return AUI_ERRCODE_OK;
}

aui_SDL::~aui_SDL()
{
	if (! --m_SDLRefCount) {
		SDL_Quit();
		m_lpdd = 0;
	}
}

#endif
