#include "ctp2_config.h"
#include "c3.h"

#ifdef __AUI_USE_SDL__

#include "aui_ui.h"
#include "aui_uniqueid.h"
#include "aui_sdl.h"

#include <windows.h>
#include "SlicEngine.h"
#include "SlicObject.h"
#include "SelItem.h"
#include "aui_ldl.h"
#include "aui_button.h"
#include "aui_listbox.h"
#include "c3ui.h"
#include "aui_sdlsurface.h"
#include "aui_sdlmouse.h"
#include "messagemodal.h"

extern C3UI *g_c3ui;
extern SelectedItem *g_selected_item;
extern MessageModal *g_modalMessage;

SDL_Surface *aui_SDL::m_lpdd = 0;
uint32 aui_SDL::m_SDLClassId = aui_UniqueId();
sint32 aui_SDL::m_SDLRefCount = 0;

#define k_INJECT_UITRIGGER_MSG	(0x8000 + 100)
#define k_INJECT_FILE			"H:\\mom_inject.txt"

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
			while (n > 0 && (nameBuf[n-1] == '\n' || nameBuf[n-1] == '\r'
			                 || nameBuf[n-1] == ' '))
				n--;
			nameBuf[n] = 0;
			FILE * dbg = fopen("H:\\mom_hook.log", "a");

			if (strncmp(nameBuf, "capture:", 8) == 0)
			{
				aui_SDLSurface *surface = g_c3ui
					? dynamic_cast<aui_SDLSurface *>(g_c3ui->Primary()) : NULL;
				int result = surface ? SDL_SaveBMP(surface->GetSDLSurface(), nameBuf + 8) : -1;
				if (dbg) { fprintf(dbg, "INJECT capture '%s' result=%d\n", nameBuf + 8, result); fclose(dbg); dbg = NULL; }
			}
			else if (strncmp(nameBuf, "mouse:", 6) == 0)
			{
				aui_SDLMouse *sdlMouse = g_c3ui
					? dynamic_cast<aui_SDLMouse *>(g_c3ui->TheMouse()) : NULL;
				const char *sub = nameBuf + 6;
				int mx = 0, my = 0;
				const char *colon = strchr(sub, ':');
				if (sdlMouse && colon && sscanf(colon + 1, "%d,%d", &mx, &my) == 2)
				{
					auto sendMotion = [&](int x, int y, Uint32 state) {
						SDL_Event ev;
						memset(&ev, 0, sizeof(ev));
						ev.type = SDL_MOUSEMOTION;
						ev.motion.timestamp = SDL_GetTicks();
						ev.motion.x = x;
						ev.motion.y = y;
						ev.motion.state = state;
						sdlMouse->InjectSyntheticEvent(&ev);
					};
					auto sendButton = [&](Uint32 type, int x, int y, Uint8 btn, Uint8 state) {
						SDL_Event ev;
						memset(&ev, 0, sizeof(ev));
						ev.type = type;
						ev.button.timestamp = SDL_GetTicks();
						ev.button.button = btn;
						ev.button.state = state;
						ev.button.clicks = 1;
						ev.button.x = x;
						ev.button.y = y;
						sdlMouse->InjectSyntheticEvent(&ev);
					};
					if (strncmp(sub, "move:", 5) == 0)
					{
						sendMotion(mx, my, 0);
					}
					else if (strncmp(sub, "down:", 5) == 0)
					{
						sendMotion(mx, my, 0);
						sendButton(SDL_MOUSEBUTTONDOWN, mx, my, SDL_BUTTON_LEFT, SDL_PRESSED);
					}
					else if (strncmp(sub, "up:", 3) == 0)
					{
						sendButton(SDL_MOUSEBUTTONUP, mx, my, SDL_BUTTON_LEFT, SDL_RELEASED);
					}
					else if (strncmp(sub, "click:", 6) == 0)
					{
						sendMotion(mx, my, 0);
						sendButton(SDL_MOUSEBUTTONDOWN, mx, my, SDL_BUTTON_LEFT, SDL_PRESSED);
						sendButton(SDL_MOUSEBUTTONUP, mx, my, SDL_BUTTON_LEFT, SDL_RELEASED);
					}
					else if (strncmp(sub, "rclick:", 7) == 0)
					{
						sendMotion(mx, my, 0);
						sendButton(SDL_MOUSEBUTTONDOWN, mx, my, SDL_BUTTON_RIGHT, SDL_PRESSED);
						sendButton(SDL_MOUSEBUTTONUP, mx, my, SDL_BUTTON_RIGHT, SDL_RELEASED);
					}
					if (dbg) { fprintf(dbg, "INJECT mouse '%s' (%d,%d) OK\n", sub, mx, my); fclose(dbg); dbg = NULL; }
				}
				else if (dbg) { fprintf(dbg, "INJECT mouse '%s' refused (mouse=%p)\n", sub, (void*)sdlMouse); fclose(dbg); dbg = NULL; }
			}
			else if (strncmp(nameBuf, "response:", 9) == 0 && g_modalMessage)
			{
				ListPos position = g_modalMessage->ChildList()->GetHeadPosition();
				for (size_t i = g_modalMessage->ChildList()->L(); i; --i)
				{
					aui_Button *button = dynamic_cast<aui_Button *>(g_modalMessage->ChildList()->GetNext(position));
					if (button && button->GetText() && strcmp(button->GetText(), nameBuf + 9) == 0)
					{
						if (dbg) { fprintf(dbg, "INJECT response '%s' pressed\n", nameBuf + 9); fclose(dbg); dbg = NULL; }
						button->InjectPress();
						break;
					}
				}
			}
			else if (strncmp(nameBuf, "message:", 8) == 0)
			{
				if (g_slicEngine && g_selected_item && g_slicEngine->GetSegment(nameBuf + 8))
				{
					sint32 player = g_selected_item->GetVisiblePlayer();
					SlicObject *object = new SlicObject(nameBuf + 8);
					object->AddRecipient(player);
					object->AddPlayer(player);
					g_slicEngine->Execute(object);
					if (dbg) { fprintf(dbg, "INJECT message '%s' player=%d executed\n", nameBuf + 8, player); fclose(dbg); dbg = NULL; }
				}
				else if (dbg) { fprintf(dbg, "INJECT message '%s' refused\n", nameBuf + 8); fclose(dbg); dbg = NULL; }
			}
			else if (strncmp(nameBuf, "press:", 6) == 0)
			{
				const char * path = nameBuf + 6;
				aui_Button * b = (aui_Button *)aui_Ldl::GetObject(path);
				if (dbg) { fprintf(dbg, "INJECT press '%s' -> obj=%p\n", path, (void*)b); fclose(dbg); dbg = NULL; }
				if (b)
				{
					b->InjectPress();
					dbg = fopen("H:\\mom_hook.log", "a");
					if (dbg) { fprintf(dbg, "INJECT press returned OK\n"); fclose(dbg); dbg = NULL; }
				}
			}
			else if (strncmp(nameBuf, "select:", 7) == 0)
			{
				char * arg   = nameBuf + 7;
				char * comma = strrchr(arg, ',');
				sint32 idx   = comma ? atoi(comma + 1) : -1;
				if (comma) *comma = 0;
				aui_ListBox * lb = comma
					? (aui_ListBox *)aui_Ldl::GetObject(arg) : NULL;
				sint32 count = lb ? lb->NumItems() : 0;
				if (dbg) { fprintf(dbg, "INJECT select '%s' idx=%d -> obj=%p count=%d\n", arg, idx, (void*)lb, count); fclose(dbg); dbg = NULL; }
				if (lb && (idx < 0 || idx >= count))
				{
					dbg = fopen("H:\\mom_hook.log", "a");
					if (dbg) { fprintf(dbg, "INJECT select REFUSED: idx %d out of range [0,%d)\n", idx, count); fclose(dbg); dbg = NULL; }
				}
				else if (lb && idx >= 0)
				{
					lb->SelectItem(idx);
					dbg = fopen("H:\\mom_hook.log", "a");
					if (dbg) { fprintf(dbg, "INJECT select returned OK\n"); fclose(dbg); dbg = NULL; }
				}
			}
			else if (g_slicEngine)
			{
				if (dbg) { fprintf(dbg, "INJECT name='%s' -> RunUITriggers...\n", nameBuf); fclose(dbg); dbg = NULL; }
				g_slicEngine->RunUITriggers(nameBuf);
				dbg = fopen("H:\\mom_hook.log", "a");
				if (dbg) { fprintf(dbg, "INJECT RunUITriggers returned OK\n"); fclose(dbg); dbg = NULL; }
			}
			if (dbg) fclose(dbg);
		}
		if (f) fclose(f);
	}
}

// SKIP_SDL2_EVENT_ISSUES: TODO: handle SDL2 new keyboard-events especially for unicode characters:
//    SDL_TEXTEDITING,            /**< Keyboard text editing (composition) */
//    SDL_TEXTINPUT,              /**< Keyboard text input */
//    SDL_KEYMAPCHANGED           /**< Keymap changed due to a system event such as an
//                                     input language or keyboard layout change.
//                                */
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
