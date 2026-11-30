/* -*- mode: c; tab-width: 4; c-basic-offset: 4; c-file-style: "linux" -*- */
//
// Copyright (c) 2009-2011, Wei Mingzhi <whistler_wmz@users.sf.net>.
// Copyright (c) 2011-2026, SDLPAL development team.
// All rights reserved.
//
// This file is part of SDLPAL.
//
// SDLPAL is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License, version 3
// as published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
//

#include "main.h"
#include <math.h>

volatile PALINPUTSTATE   g_InputState;
#if PAL_HAS_JOYSTICKS
static SDL_Joystick     *g_pJoy = NULL;
#if SDL_VERSION_ATLEAST(3,0,0)
static SDL_Gamepad      *g_pGamepad = NULL;
#endif
#endif

#if !SDL_VERSION_ATLEAST(2,0,0)
# define SDLK_KP_1     SDLK_KP1
# define SDLK_KP_2     SDLK_KP2
# define SDLK_KP_3     SDLK_KP3
# define SDLK_KP_4     SDLK_KP4
# define SDLK_KP_5     SDLK_KP5
# define SDLK_KP_6     SDLK_KP6
# define SDLK_KP_7     SDLK_KP7
# define SDLK_KP_8     SDLK_KP8
# define SDLK_KP_9     SDLK_KP9
# define SDLK_KP_0     SDLK_KP0

# define SDL_JoystickNameForIndex    SDL_JoystickName
# define SDL_GetKeyboardState        SDL_GetKeyState
# define SDL_GetScancodeFromKey(x)   (x)
#endif

BOOL                     g_fUseJoystick = TRUE;

static void _default_init_filter() {}
static int _default_input_event_filter(const SDL_Event *event, volatile PALINPUTSTATE *state) { return 0; }
static void _default_input_shutdown_filter() {}

static void (*input_init_filter)() = _default_init_filter;
static int (*input_event_filter)(const SDL_Event *, volatile PALINPUTSTATE *) = _default_input_event_filter;
static void (*input_shutdown_filter)() = _default_input_shutdown_filter;

static const int g_KeyMap[][2] = {
   { SDLK_UP,        kKeyUp },
   { SDLK_KP_8,      kKeyUp },
   { SDLK_DOWN,      kKeyDown },
   { SDLK_KP_2,      kKeyDown },
   { SDLK_LEFT,      kKeyLeft },
   { SDLK_KP_4,      kKeyLeft },
   { SDLK_RIGHT,     kKeyRight },
   { SDLK_KP_6,      kKeyRight },
   { SDLK_ESCAPE,    kKeyMenu },
   { SDLK_INSERT,    kKeyMenu },
   { SDLK_LALT,      kKeyMenu },
   { SDLK_RALT,      kKeyMenu },
   { SDLK_KP_0,      kKeyMenu },
   { SDLK_RETURN,    kKeySearch },
   { SDLK_SPACE,     kKeySearch },
   { SDLK_KP_ENTER,  kKeySearch },
   { SDLK_LCTRL,     kKeySearch },
   { SDLK_PAGEUP,    kKeyPgUp },
   { SDLK_KP_9,      kKeyPgUp },
   { SDLK_PAGEDOWN,  kKeyPgDn },
   { SDLK_KP_3,      kKeyPgDn },
   { SDLK_HOME,      kKeyHome },
   { SDLK_KP_7,      kKeyHome },
   { SDLK_END,       kKeyEnd },
   { SDLK_KP_1,      kKeyEnd },
   { SDLK_r,         kKeyRepeat },
   { SDLK_a,         kKeyAuto },
   { SDLK_d,         kKeyDefend },
   { SDLK_e,         kKeyUseItem },
   { SDLK_w,         kKeyThrowItem },
   { SDLK_q,         kKeyFlee },
   { SDLK_f,         kKeyForce },
   { SDLK_s,         kKeyStatus }
};

#if PAL_HAS_JOYSTICKS
static VOID
PAL_DetectJoystick(
    VOID
)
/*++
  Purpose:

    Detect the joystick.

  Parameters:

    None.

  Return value:

    None.

--*/
{
#if SDL_VERSION_ATLEAST(3,0,0)
    int numjoysticks;
    SDL_JoystickID* joysticks = SDL_GetJoysticks(&numjoysticks);
    //
    // Close previously opened devices before re-detecting (hotplug).
    //
    if (g_pGamepad != NULL) { SDL_CloseGamepad(g_pGamepad); g_pGamepad = NULL; }
    if (g_pJoy != NULL) { SDL_CloseJoystick(g_pJoy); g_pJoy = NULL; }
    if (numjoysticks > 0 && g_fUseJoystick)
    {
        int i;
        for (i = 0; i < numjoysticks; i++)
        {
            SDL_JoystickID instance_id = joysticks[i];
            if (!PAL_IS_VALID_JOYSTICK(SDL_GetJoystickNameForID(instance_id)))
            {
                continue;
            }
            //
            // Prefer the GameController (Gamepad) API: SDL ships a built-in
            // mapping database so A/B/X/Y/dpad/shoulders map consistently
            // across devices, instead of the raw & unreliable joystick
            // button numbering.
            //
            if (SDL_IsGamepad(instance_id))
            {
                SDL_Gamepad *pad = SDL_OpenGamepad(instance_id);
                if (pad != NULL)
                {
                    SDL_Joystick *j = SDL_GetGamepadJoystick(pad);
                    //
                    // Skip devices without any axis (e.g. a TV's built-in keypad
                    // exposed as a gamepad): they would shadow the real gamepad.
                    //
                    if (SDL_GetNumJoystickAxes(j) > 0)
                    {
                        g_pGamepad = pad;
                        UTIL_LogOutput(LOGLEVEL_DEBUG, "PAL_DetectJoystick: opened gamepad '%s' (%d axes, %d hats, %d buttons)\n",
                            SDL_GetGamepadName(g_pGamepad),
                            SDL_GetNumJoystickAxes(j), SDL_GetNumJoystickHats(j),
                            SDL_GetNumJoystickButtons(j));
                        break;
                    }
                    SDL_CloseGamepad(pad);
                }
            }
            //
            // Fallback: device is not recognized as a gamepad.
            //
            {
                SDL_Joystick *js = SDL_OpenJoystick(instance_id);
                if (js != NULL)
                {
                    if (SDL_GetNumJoystickAxes(js) > 0)
                    {
                        g_pJoy = js;
                        break;
                    }
                    SDL_CloseJoystick(js);
                }
            }
        }
        if (g_pGamepad == NULL && g_pJoy != NULL)
        {
            UTIL_LogOutput(LOGLEVEL_DEBUG, "PAL_DetectJoystick: %d joysticks found; choose %s\n", numjoysticks, SDL_GetJoystickName(g_pJoy));
            UTIL_LogOutput(LOGLEVEL_DEBUG, "This joystick has %d axes, %d hats, %d balls, and %d buttons\n",
                SDL_GetNumJoystickAxes(g_pJoy), SDL_GetNumJoystickHats(g_pJoy),
                SDL_GetNumJoystickBalls(g_pJoy), SDL_GetNumJoystickButtons(g_pJoy));
        }
        else if (g_pGamepad == NULL && g_pJoy == NULL)
        {
            UTIL_LogOutput(LOGLEVEL_DEBUG, "PAL_DetectJoystick: %d joysticks found but none opened\n", numjoysticks);
        }
    }
#else
    if (SDL_NumJoysticks() > 0 && g_fUseJoystick)
    {
        int i;
        for (i = 0; i < SDL_NumJoysticks(); i++)
        {
            if (PAL_IS_VALID_JOYSTICK(SDL_JoystickNameForIndex(i)))
            {
                g_pJoy = SDL_JoystickOpen(i);
                break;
            }
        }

        if (g_pJoy != NULL)
        {
            //
            //! CANNOT BE DISABLED OR HOTPLUG STOPS WORK
            //
            SDL_JoystickEventState(SDL_ENABLE);
        }
    }
#endif
    else
    {
        g_pJoy = NULL;
    }
}
#endif

static INT
PAL_GetCurrDirection(
   VOID
)
/*++
  Purpose:

    Get the current walking direction.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   INT i, iCurrDir = kDirSouth;

   for (i = 1; i < sizeof(g_InputState.dwKeyOrder) / sizeof(g_InputState.dwKeyOrder[0]); i++)
      if (g_InputState.dwKeyOrder[iCurrDir] < g_InputState.dwKeyOrder[i]) iCurrDir = i;

   if (!g_InputState.dwKeyOrder[iCurrDir]) iCurrDir = kDirUnknown;

   return iCurrDir;
}

static VOID
PAL_KeyDown(
   INT         key,
   BOOL        fRepeat
)
/*++
  Purpose:

    Called when user pressed a key.

  Parameters:

    [IN]  key - keycode of the pressed key.

  Return value:

    None.

--*/
{
   INT iCurrDir = kDirUnknown;

   if (!fRepeat)
   {
      if (key & kKeyDown)
      {
         iCurrDir = kDirSouth;
      }
      else if (key & kKeyLeft)
      {
         iCurrDir = kDirWest;
      }
      else if (key & kKeyUp)
      {
         iCurrDir = kDirNorth;
      }
      else if (key & kKeyRight)
      {
         iCurrDir = kDirEast;
      }

      if (iCurrDir != kDirUnknown)
      {
         g_InputState.dwKeyMaxCount++;
         g_InputState.dwKeyOrder[iCurrDir] = g_InputState.dwKeyMaxCount;
         g_InputState.dir = PAL_GetCurrDirection();
      }
   }

   g_InputState.dwKeyPress |= key;
}

static VOID
PAL_KeyUp(
   INT         key
)
/*++
  Purpose:

    Called when user released a key.

  Parameters:

    [IN]  key - keycode of the released key.

  Return value:

    None.

--*/
{
   INT iCurrDir = kDirUnknown;

   if (key & kKeyDown)
   {
      iCurrDir = kDirSouth;
   }
   else if (key & kKeyLeft)
   {
      iCurrDir = kDirWest;
   }
   else if (key & kKeyUp)
   {
      iCurrDir = kDirNorth;
   }
   else if (key & kKeyRight)
   {
      iCurrDir = kDirEast;
   }

   if (iCurrDir != kDirUnknown)
   {
      g_InputState.dwKeyOrder[iCurrDir] = 0;
      iCurrDir = PAL_GetCurrDirection();
      g_InputState.dwKeyMaxCount = (iCurrDir == kDirUnknown) ? 0 : g_InputState.dwKeyOrder[iCurrDir];
      g_InputState.dir = iCurrDir;
   }
}

static VOID
PAL_UpdateKeyboardState(
   VOID
)
/*++
  Purpose:

    Poll & update keyboard state.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   static DWORD   rgdwKeyLastTime[sizeof(g_KeyMap) / sizeof(g_KeyMap[0])] = {0};
   LPCBYTE        keyState = (LPCBYTE)SDL_GetKeyboardState(NULL);
   int            i;
   DWORD          dwCurrentTime = SDL_GetTicks();
#if SDL_VERSION_ATLEAST(3,0,0)
   SDL_Keymod     mod;
#endif

   for (i = 0; i < sizeof(g_KeyMap) / sizeof(g_KeyMap[0]); i++)
   {
#if SDL_VERSION_ATLEAST(3,0,0)
      if (keyState[SDL_GetScancodeFromKey(g_KeyMap[i][0], &mod)])
#else
      if (keyState[SDL_GetScancodeFromKey(g_KeyMap[i][0])])
#endif
      {
         if (dwCurrentTime > rgdwKeyLastTime[i])
         {
            PAL_KeyDown(g_KeyMap[i][1], (rgdwKeyLastTime[i] != 0));
            if (gConfig.fEnableKeyRepeat)
            {
               rgdwKeyLastTime[i] = dwCurrentTime + (rgdwKeyLastTime[i] == 0 ? 200 : 75);
            }
            else
            {
               rgdwKeyLastTime[i] = 0xFFFFFFFF;
            }
         }
      }
      else
      {
         if (rgdwKeyLastTime[i] != 0)
         {
            PAL_KeyUp(g_KeyMap[i][1]);
            rgdwKeyLastTime[i] = 0;
         }
      }
   }
}

static VOID
PAL_KeyboardEventFilter(
#if SDL_VERSION_ATLEAST(3,0,0)
   const SDL_Event       *lpEvent3
#else
   const SDL_Event       *lpEvent
#endif
)
/*++
  Purpose:

    Handle keyboard events.

  Parameters:

    [IN]  lpEvent - pointer to the event.

  Return value:

    None.

--*/
{
#if SDL_VERSION_ATLEAST(3,0,0)
   typedef struct {
       SDL_Keycode sym;
       Uint16 mod;
   }FAKE_KEYSYM;
   typedef struct {
       FAKE_KEYSYM keysym;
   }FAKE_KEY;
   typedef struct {
       Uint32 type;
       FAKE_KEY key;
   }Fake_Event;
   Fake_Event event = { lpEvent3->type, {lpEvent3->key.key, lpEvent3->key.mod} };
   Fake_Event *lpEvent = &event;
#endif
   if (lpEvent->type == SDL_KEYDOWN)
   {
      //
      // Pressed a key
      //
      if (lpEvent->key.keysym.mod & KMOD_ALT)
      {
         if (lpEvent->key.keysym.sym == SDLK_RETURN)
         {
            //
            // Pressed Alt+Enter (toggle fullscreen)...
            //
            VIDEO_ToggleFullscreen();
            return;
         }
         else if (lpEvent->key.keysym.sym == SDLK_F4)
         {
            //
            // Pressed Alt+F4 (Exit program)...
            //
            PAL_Shutdown(0);
         }
      }
      else if (lpEvent->key.keysym.sym == SDLK_p)
      {
         VIDEO_SaveScreenshot();
      }
#if PAL_HAS_GLSL
      else if (lpEvent->key.keysym.sym == SDLK_z)
      {
         Filter_StepParamSlot(1);
      }
      else if (lpEvent->key.keysym.sym == SDLK_x)
      {
         Filter_StepParamSlot(-1);
      }
      else if (lpEvent->key.keysym.sym == SDLK_COMMA)
      {
         Filter_StepCurrentParam(1);
      }
      else if (lpEvent->key.keysym.sym == SDLK_PERIOD)
      {
         Filter_StepCurrentParam(-1);
      }
#endif
   }
}

static VOID
PAL_MouseEventFilter(
   const SDL_Event *lpEvent
)
/*++
  Purpose:

    Handle mouse events.

  Parameters:

    [IN]  lpEvent - pointer to the event.

  Return value:

    None.

--*/
{
#if PAL_HAS_MOUSE
   static short hitTest = 0; // Double click detect;   
   const SDL_VideoInfo *vi;

   double       screenWidth, gridWidth;
   double       screenHeight, gridHeight;
   double       mx, my;
   double       thumbx;
   double       thumby;
   INT          gridIndex;
   BOOL         isLeftMouseDBClick = FALSE;
   BOOL         isLeftMouseClick = FALSE;
   BOOL         isRightMouseClick = FALSE;
   static INT   lastReleaseButtonTime, lastPressButtonTime, betweenTime;
   static INT   lastPressx = 0;
   static INT   lastPressy = 0;
   static INT   lastReleasex = 0;
   static INT   lastReleasey = 0;

   if (lpEvent->type!= SDL_MOUSEBUTTONDOWN && lpEvent->type != SDL_MOUSEBUTTONUP)
      return;

   vi = SDL_GetVideoInfo();
   screenWidth = vi->current_w;
   screenHeight = vi->current_h;
   gridWidth = screenWidth / 3;
   gridHeight = screenHeight / 3;
   mx = lpEvent->button.x;
   my = lpEvent->button.y;
   thumbx = ceil(mx / gridWidth);
   thumby = floor(my / gridHeight);
   gridIndex = thumbx + thumby * 3 - 1;
   
   switch (lpEvent->type)
   {
   case SDL_MOUSEBUTTONDOWN:
      lastPressButtonTime = SDL_GetTicks();
      lastPressx = lpEvent->button.x;
      lastPressy = lpEvent->button.y;
      switch (gridIndex)
      {
      case 2:
         g_InputState.prevdir = g_InputState.dir;
         g_InputState.dir = kDirNorth;
         break;
      case 6:
         g_InputState.prevdir = g_InputState.dir;
         g_InputState.dir = kDirSouth;
         break;
      case 0:
         g_InputState.prevdir = g_InputState.dir;
         g_InputState.dir = kDirWest;
         break;
      case 8:
         g_InputState.prevdir = g_InputState.dir;
         g_InputState.dir = kDirEast;
         break;
      case 1:
        //g_InputState.prevdir = g_InputState.dir;
        //g_InputState.dir = kDirNorth;
         g_InputState.dwKeyPress |= kKeyUp;
         break;
      case 7:
        //g_InputState.prevdir = g_InputState.dir;
        //g_InputState.dir = kDirSouth; 
         g_InputState.dwKeyPress |= kKeyDown;
         break;
      case 3:
        //g_InputState.prevdir = g_InputState.dir;
        //g_InputState.dir = kDirWest;
        g_InputState.dwKeyPress |= kKeyLeft;
         break;
      case 5:
         //g_InputState.prevdir = g_InputState.dir;
         //g_InputState.dir = kDirEast;
         g_InputState.dwKeyPress |= kKeyRight;
         break;
      }
      break;
   case SDL_MOUSEBUTTONUP:
      lastReleaseButtonTime = SDL_GetTicks();
      lastReleasex = lpEvent->button.x;
      lastReleasey = lpEvent->button.y;
      hitTest ++;
      if (abs(lastPressx - lastReleasex) < 25 &&
                     abs(lastPressy - lastReleasey) < 25)
      {
        betweenTime = lastReleaseButtonTime - lastPressButtonTime;
        if (betweenTime >500)
        {
           isRightMouseClick = TRUE;
        }
        else if (betweenTime >=0)
        {
           if((betweenTime < 100) && (hitTest >= 2))
           {
              isLeftMouseClick = TRUE;
                hitTest = 0;  
           }
           else
           {  
              isLeftMouseClick = TRUE;
              if(betweenTime > 100)
              {
                 hitTest = 0;
              }
              
           }
        }
      }
      switch (gridIndex)
      {
      case 2:
        if( isLeftMouseDBClick )
       {
          AUDIO_IncreaseVolume();
          break;
       }
      case 6:
      case 0:
        if( isLeftMouseDBClick )
       {
          AUDIO_DecreaseVolume();
          break;
       }
      case 7:
         if (isRightMouseClick) //repeat attack
         {
            g_InputState.dwKeyPress |= kKeyRepeat;
            break;
         }
      case 8:
         g_InputState.dir = kDirUnknown;
         g_InputState.prevdir = kDirUnknown;
         break;
      case 1:
        if( isRightMouseClick )
       {
          g_InputState.dwKeyPress |= kKeyForce;
       }
        break;
      case 3:
        if( isRightMouseClick )
       {
          g_InputState.dwKeyPress |= kKeyAuto;
       }
        break;
      case 5:
        if( isRightMouseClick )
       {
          g_InputState.dwKeyPress |= kKeyDefend;
       }
       break;
      case 4:
      if (isRightMouseClick) // menu
      {
         g_InputState.dwKeyPress |= kKeyMenu;
      }
      else if (isLeftMouseClick) // search
      {
         g_InputState.dwKeyPress |= kKeySearch;
      }
      
        break;
      }
      break;
   }
#endif
}

static VOID
PAL_JoystickEventFilter(
   const SDL_Event       *lpEvent
)
/*++
  Purpose:

    Handle joystick events.

  Parameters:

    [IN]  lpEvent - pointer to the event.

  Return value:

    None.

--*/
{
#if PAL_HAS_JOYSTICKS
   switch (lpEvent->type)
   {
#if SDL_VERSION_ATLEAST(2,0,0)
   case SDL_JOYDEVICEADDED:
   case SDL_JOYDEVICEREMOVED:
       PAL_DetectJoystick();
       break;
#endif
   case SDL_JOYAXISMOTION:
      //
      // Moved an axis on joystick
      //
      g_InputState.joystickNeedUpdate = TRUE;
      switch (lpEvent->jaxis.axis)
      {
      case 0:
         //
         // X axis
         //
         if (lpEvent->jaxis.value > 3200)
         {
            g_InputState.axisX = 1;
         }
         else if (lpEvent->jaxis.value < -3200)
         {
            g_InputState.axisX = -1;
         }
         else
         {
            g_InputState.axisX = 0;
         }
         break;

      case 1:
         //
         // Y axis
         //
         if (lpEvent->jaxis.value > 3200)
         {
            g_InputState.axisY = 1;
         }
         else if (lpEvent->jaxis.value < -3200)
         {
            g_InputState.axisY = -1;
         }
         else
         {
            g_InputState.axisY = 0;
         }
         break;
      }
      break;

   case SDL_JOYHATMOTION:
   {
       static int lastKeyMask = 0;
       int newKeyMask = 0;

       switch (lpEvent->jhat.value)
       {
       case SDL_HAT_LEFT:       newKeyMask = kKeyLeft; break;
       case SDL_HAT_LEFTUP:     newKeyMask = kKeyLeft | kKeyUp; break;
       case SDL_HAT_UP:         newKeyMask = kKeyUp; break;
       case SDL_HAT_RIGHTUP:    newKeyMask = kKeyRight | kKeyUp; break;
       case SDL_HAT_RIGHT:      newKeyMask = kKeyRight; break;
       case SDL_HAT_RIGHTDOWN:  newKeyMask = kKeyRight | kKeyDown; break;
       case SDL_HAT_DOWN:       newKeyMask = kKeyDown; break;
       case SDL_HAT_LEFTDOWN:   newKeyMask = kKeyLeft | kKeyDown; break;
       case SDL_HAT_CENTERED:   newKeyMask = 0; break;
       }

       int releaseMask = lastKeyMask & ~newKeyMask;
       int pressMask = newKeyMask & ~lastKeyMask;

       static const int keys[] = { kKeyUp, kKeyDown, kKeyLeft, kKeyRight };
       for (int i = 0; i < 4; i++) {
           if (releaseMask & keys[i]) PAL_KeyUp(keys[i]);
           if (pressMask & keys[i])   PAL_KeyDown(keys[i], FALSE);
       }

       lastKeyMask = newKeyMask;

       g_InputState.prevdir = g_InputState.dir;
       break;
   }

#if SDL_VERSION_ATLEAST(3,0,0)
   case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
      //
      // Standardized gamepad button mapping (works for any controller SDL
      // recognizes: Xbox / PlayStation / Switch Pro / etc.).
      //
      switch (lpEvent->gbutton.button)
      {
      case SDL_GAMEPAD_BUTTON_SOUTH:          // A: confirm
         PAL_KeyDown(kKeySearch, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_EAST:           // B: cancel / menu
         PAL_KeyDown(kKeyMenu, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_WEST:           // X: status
         PAL_KeyDown(kKeyStatus, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_NORTH:          // Y: repeat
         PAL_KeyDown(kKeyRepeat, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_BACK:
         PAL_KeyDown(kKeyMenu, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_START:
         PAL_KeyDown(kKeySearch, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_RIGHT_STICK:      // R3: strongest attack (F)
         PAL_KeyDown(kKeyForce, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_LEFT_STICK:       // L3: auto battle (A)
         PAL_KeyDown(kKeyAuto, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
         PAL_KeyDown(kKeyPgUp, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
         PAL_KeyDown(kKeyPgDn, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_DPAD_UP:
         PAL_KeyDown(kKeyUp, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
         PAL_KeyDown(kKeyDown, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
         PAL_KeyDown(kKeyLeft, FALSE);
         break;
      case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
         PAL_KeyDown(kKeyRight, FALSE);
         break;
      default:
         break;
      }
      break;

   case SDL_EVENT_GAMEPAD_BUTTON_UP:
      switch (lpEvent->gbutton.button)
      {
      case SDL_GAMEPAD_BUTTON_SOUTH:    PAL_KeyUp(kKeySearch); break;
      case SDL_GAMEPAD_BUTTON_EAST:     PAL_KeyUp(kKeyMenu);   break;
      case SDL_GAMEPAD_BUTTON_WEST:     PAL_KeyUp(kKeyStatus); break;
      case SDL_GAMEPAD_BUTTON_NORTH:    PAL_KeyUp(kKeyRepeat); break;
      case SDL_GAMEPAD_BUTTON_BACK:     PAL_KeyUp(kKeyMenu);   break;
      case SDL_GAMEPAD_BUTTON_START:    PAL_KeyUp(kKeySearch); break;
      case SDL_GAMEPAD_BUTTON_RIGHT_STICK: PAL_KeyUp(kKeyForce); break;
      case SDL_GAMEPAD_BUTTON_LEFT_STICK:  PAL_KeyUp(kKeyAuto);  break;
      case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:  PAL_KeyUp(kKeyPgUp); break;
      case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: PAL_KeyUp(kKeyPgDn); break;
      case SDL_GAMEPAD_BUTTON_DPAD_UP:    PAL_KeyUp(kKeyUp);    break;
      case SDL_GAMEPAD_BUTTON_DPAD_DOWN:  PAL_KeyUp(kKeyDown);  break;
      case SDL_GAMEPAD_BUTTON_DPAD_LEFT:  PAL_KeyUp(kKeyLeft);  break;
      case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: PAL_KeyUp(kKeyRight); break;
      default: break;
      }
      break;

   case SDL_EVENT_GAMEPAD_AXIS_MOTION:
      //
      // Left stick: axis 0 = X, axis 1 = Y. Feeds the same axis state used
      // by PAL_UpdateJoyStickState() so movement stays consistent with the
      // dpad / hat handling.
      //
      g_InputState.joystickNeedUpdate = TRUE;
      switch (lpEvent->gaxis.axis)
      {
      case 0:
         if (lpEvent->gaxis.value > 3200)       { g_InputState.axisX = 1; }
         else if (lpEvent->gaxis.value < -3200) { g_InputState.axisX = -1; }
         else                                    { g_InputState.axisX = 0; }
         break;
      case 1:
         if (lpEvent->gaxis.value > 3200)       { g_InputState.axisY = 1; }
         else if (lpEvent->gaxis.value < -3200) { g_InputState.axisY = -1; }
         else                                    { g_InputState.axisY = 0; }
         break;
      case SDL_GAMEPAD_AXIS_LEFT_TRIGGER:        // LT: defend (D)
         {
            static BOOL bLTPressed = FALSE;
            BOOL now = (lpEvent->gaxis.value > 16384);
            if (now && !bLTPressed)       { PAL_KeyDown(kKeyDefend, FALSE); }
            else if (!now && bLTPressed)  { PAL_KeyUp(kKeyDefend); }
            bLTPressed = now;
         }
         break;
      case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER:       // RT: use item (E)
         {
            static BOOL bRTPressed = FALSE;
            BOOL now = (lpEvent->gaxis.value > 16384);
            if (now && !bRTPressed)       { PAL_KeyDown(kKeyUseItem, FALSE); }
            else if (!now && bRTPressed)  { PAL_KeyUp(kKeyUseItem); }
            bRTPressed = now;
         }
         break;
      }
      break;
#endif

   case SDL_JOYBUTTONDOWN:
      //
      // Pressed a joystick button (fallback for devices NOT recognized as
      // a gamepad). Uses the de-facto standard raw button layout. If a
      // gamepad is already active, skip to avoid double-triggering.
      //
#if SDL_VERSION_ATLEAST(3,0,0)
      if (g_pGamepad != NULL)
      {
         break;
      }
#endif
      switch (lpEvent->jbutton.button)
      {
      case 0:
         PAL_KeyDown(kKeySearch, FALSE);   // A: confirm
         break;
      case 1:
         PAL_KeyDown(kKeyMenu, FALSE);     // B: cancel
         break;
      case 2:
         PAL_KeyDown(kKeyStatus, FALSE);   // X
         break;
      case 3:
         PAL_KeyDown(kKeyRepeat, FALSE);   // Y
         break;
      case 4:
         PAL_KeyDown(kKeyPgUp, FALSE);     // LB
         break;
      case 5:
         PAL_KeyDown(kKeyPgDn, FALSE);     // RB
         break;
      case 6:
         PAL_KeyDown(kKeyMenu, FALSE);     // Select
         break;
      case 7:
         PAL_KeyDown(kKeySearch, FALSE);   // Start
         break;
      default:
         break;
      }
      break;

   case SDL_JOYBUTTONUP:
      //
      // Released a joystick button: keep the key state paired with DOWN so
      // that keys are not left stuck, and so directional keys keep driving
      // movement while they are held.
      //
#if SDL_VERSION_ATLEAST(3,0,0)
      if (g_pGamepad != NULL)
      {
         break;
      }
#endif
      switch (lpEvent->jbutton.button)
      {
      case 0:
         PAL_KeyUp(kKeySearch);
         break;
      case 1:
         PAL_KeyUp(kKeyMenu);
         break;
      case 2:
         PAL_KeyUp(kKeyStatus);
         break;
      case 3:
         PAL_KeyUp(kKeyRepeat);
         break;
      case 4:
         PAL_KeyUp(kKeyPgUp);
         break;
      case 5:
         PAL_KeyUp(kKeyPgDn);
         break;
      case 6:
         PAL_KeyUp(kKeyMenu);
         break;
      case 7:
         PAL_KeyUp(kKeySearch);
         break;
      default:
         break;
      }
      break;
   }
#endif
}

#if PAL_HAS_JOYSTICKS

static VOID
PAL_UpdateJoyStickState(
VOID
)
/*++
 Purpose:
 
 Poll & update joystick state.
 
 Parameters:
 
 None.
 
 Return value:
 
 None.
 
 --*/
{
   static PALDIRECTION lastAxisDir = kDirUnknown;
   int newDir = kDirUnknown;

   static const int dirToKey[] = {
      [kDirEast] = kKeyRight,
      [kDirWest] = kKeyLeft,
      [kDirSouth] = kKeyDown,
      [kDirNorth] = kKeyUp
   };

   if( g_InputState.axisX == 1 && g_InputState.axisY >= 0 )
   {
      newDir = kDirEast;
   }
   else if( g_InputState.axisX == -1 && g_InputState.axisY <= 0 )
   {
      newDir = kDirWest;
   }
   else if( g_InputState.axisY == 1 && g_InputState.axisX <= 0 )
   {
      newDir = kDirSouth;
   }
   else if( g_InputState.axisY == -1 && g_InputState.axisX >= 0 )
   {
      newDir = kDirNorth;
   }

   if (newDir != lastAxisDir) {
      if (lastAxisDir != kDirUnknown) {
         g_InputState.dwKeyPress &= ~dirToKey[lastAxisDir];
      }
      if (newDir != kDirUnknown) {
         g_InputState.dwKeyPress |= dirToKey[newDir];
      }
      g_InputState.prevdir = g_InputState.dir;
      g_InputState.dir = newDir;
      lastAxisDir = newDir;
   }
   // Uncomment to enable joystick hold-to-scroll in menus.
   //else if (newDir != kDirUnknown) {
   //   g_InputState.dwKeyPress |= dirToKey[newDir];
   //}
}

#endif

#if PAL_HAS_TOUCH

#define  TOUCH_NONE    0
#define  TOUCH_UP      1
#define  TOUCH_DOWN    2
#define  TOUCH_LEFT    3
#define  TOUCH_RIGHT   4
#define  TOUCH_BUTTON1 5
#define  TOUCH_BUTTON2 6
#define  TOUCH_BUTTON3 7
#define  TOUCH_BUTTON4 8

static float gfTouchXMin = 0.0f;
static float gfTouchXMax = 1.0f;
static float gfTouchYMin = 0.0f;
static float gfTouchYMax = 1.0f;

static SDL_TouchID gFinger1 = -1, gFinger2 = -1;
static DWORD g_dwFinger1Time = 0, g_dwFinger2Time = 0;
static int g_iPrevTouch1 = TOUCH_NONE;
static int g_iPrevTouch2 = TOUCH_NONE;

VOID
PAL_SetTouchBounds(
   DWORD dwScreenWidth,
   DWORD dwScreenHeight,
   SDL_Rect renderRect
)
{
   gfTouchXMin = (float)renderRect.x / dwScreenWidth;
   gfTouchXMax = (float)(renderRect.x + renderRect.w) / dwScreenWidth;
   gfTouchYMin = (float)renderRect.y / dwScreenHeight;
   gfTouchYMax = (float)(renderRect.y + renderRect.h) / dwScreenHeight;
}

static int
PAL_GetTouchArea(
   float X,
   float Y
)
{
   if (X < gfTouchXMin || X > gfTouchXMax || Y < 0.5f || Y > gfTouchYMax)
   {
      //
      // Upper area or cropped area
      //
      return TOUCH_NONE;
   }
   else
   {
      X = (X - gfTouchXMin) / (gfTouchXMax - gfTouchXMin);
	  Y = (Y - gfTouchYMin) / (gfTouchYMax - gfTouchYMin);
   }

   if (X < 1.0f / 3)
   {
      if (Y - 0.5f < (1.0f / 6 - fabsf(X - 1.0f / 3 / 2)) * (0.5f / (1.0f / 3)))
      {
         return TOUCH_UP;
      }
      else if (Y - 0.75f > fabsf(X - 1.0f / 3 / 2) * (0.5f / (1.0f / 3)))
      {
         return TOUCH_DOWN;
      }
      else if (X < 1.0f / 3 / 2 && fabsf(Y - 0.75f) < 0.25f - X * (0.5f / (1.0f / 3)))
      {
         return TOUCH_LEFT;
      }
      else
      {
         return TOUCH_RIGHT;
      }
   }
   else if (X > 1.0f - 1.0f / 3)
   {
      if (X < 1.0f - (1.0f / 3 / 2))
      {
         if (Y < 0.75f)
         {
            return TOUCH_BUTTON1;
         }
         else
         {
            return TOUCH_BUTTON3;
         }
      }
      else
      {
         if (Y < 0.75f)
         {
            return TOUCH_BUTTON2;
         }
         else
         {
            return TOUCH_BUTTON4;
         }
      }
   }
   else 
   {
      return TOUCH_NONE;
   }
}

static VOID
PAL_SetTouchAction(
   int area
)
{
   switch (area)
   {
   case TOUCH_UP:
      g_InputState.dir = kDirNorth;
      g_InputState.dwKeyPress |= kKeyUp;
      break;

   case TOUCH_DOWN:
      g_InputState.dir = kDirSouth;
      g_InputState.dwKeyPress |= kKeyDown;
      break;

   case TOUCH_LEFT:
      g_InputState.dir = kDirWest;
      g_InputState.dwKeyPress |= kKeyLeft;
      break;

   case TOUCH_RIGHT:
      g_InputState.dir = kDirEast;
      g_InputState.dwKeyPress |= kKeyRight;
      break;

   case TOUCH_BUTTON1:
      g_InputState.dwKeyPress |= kKeyForce;
      break;

   case TOUCH_BUTTON2:
      g_InputState.dwKeyPress |= kKeyMenu;
      break;

   case TOUCH_BUTTON3:
      if (gpGlobals->fInBattle)
      {
         g_InputState.dwKeyPress |= kKeyRepeat;
      }
      else
      {
         g_InputState.dwKeyPress |= kKeyUseItem;
      }
      break;

   case TOUCH_BUTTON4:
      g_InputState.dwKeyPress |= kKeySearch;
      break;
   }
}

static VOID
PAL_UnsetTouchAction(
  int area
)
{
   switch (area)
   {
   case TOUCH_UP:
   case TOUCH_DOWN:
   case TOUCH_LEFT:
   case TOUCH_RIGHT:
      g_InputState.dir = kDirUnknown;
      break;
   }
}

static VOID
PAL_TouchRepeatCheck(
   VOID
)
{
   if (!gConfig.fEnableKeyRepeat)
   {
      return;
   }
   if (gFinger1 != -1 && SDL_GetTicks() > g_dwFinger1Time)
   {
      PAL_UnsetTouchAction(g_iPrevTouch1);
      PAL_SetTouchAction(g_iPrevTouch1);
      g_dwFinger1Time = SDL_GetTicks() + 120;
   }

   if (gFinger2 != -1 && SDL_GetTicks() > g_dwFinger2Time)
   {
      PAL_UnsetTouchAction(g_iPrevTouch2);
      PAL_SetTouchAction(g_iPrevTouch2);
      g_dwFinger2Time = SDL_GetTicks() + 120;
   }
}

#endif

static VOID
PAL_TouchEventFilter(
#if SDL_VERSION_ATLEAST(3,0,0)
   const SDL_Event       *lpEvent3
#else
   const SDL_Event       *lpEvent
#endif
)
/*++
  Purpose:

    Handle touch events.

  Parameters:

    [IN]  lpEvent - pointer to the event.

  Return value:

    None.

--*/
{
#if PAL_HAS_TOUCH
#if SDL_VERSION_ATLEAST(3,0,0)
   typedef struct {
       float x,y;
       Uint64 fingerId;
   }FAKE_TFINGER;
   typedef struct {
       Uint32 type;
       FAKE_TFINGER tfinger;
   }Fake_Event;
   Fake_Event event = { lpEvent3->type, {lpEvent3->tfinger.x, lpEvent3->tfinger.y, lpEvent3->tfinger.fingerID} };
   Fake_Event *lpEvent = &event;
#endif
   switch (lpEvent->type)
   {
   case SDL_FINGERDOWN:
     if (gFinger1 == -1)
     {
        int area = PAL_GetTouchArea(lpEvent->tfinger.x, lpEvent->tfinger.y);
        gFinger1 = lpEvent->tfinger.fingerId;
        g_iPrevTouch1 = area;
        PAL_SetTouchAction(area);
        g_dwFinger1Time = SDL_GetTicks() + 500;
     }
     else if (gFinger2 == -1)
     {
        int area = PAL_GetTouchArea(lpEvent->tfinger.x, lpEvent->tfinger.y);
        gFinger2 = lpEvent->tfinger.fingerId;
        g_iPrevTouch2 = area;
        PAL_SetTouchAction(area);
        g_dwFinger2Time = SDL_GetTicks() + 500;
     }
     break;

   case SDL_FINGERUP:
     if (lpEvent->tfinger.fingerId == gFinger1)
     {
        PAL_UnsetTouchAction(g_iPrevTouch1);
        gFinger1 = -1;
        g_iPrevTouch1 = TOUCH_NONE;
     }
     else if (lpEvent->tfinger.fingerId == gFinger2)
     {
        PAL_UnsetTouchAction(g_iPrevTouch2);
        gFinger2 = -1;
        g_iPrevTouch2 = TOUCH_NONE;
     }
     break;

   case SDL_FINGERMOTION:
      if (lpEvent->tfinger.fingerId == gFinger1)
      {
         int area = PAL_GetTouchArea(lpEvent->tfinger.x, lpEvent->tfinger.y);
         if (g_iPrevTouch1 != area && area != TOUCH_NONE)
         {
            PAL_UnsetTouchAction(g_iPrevTouch1);
            g_iPrevTouch1 = area;
            PAL_SetTouchAction(area);
            g_dwFinger1Time = SDL_GetTicks() + 500;
         }
      }
      else if (lpEvent->tfinger.fingerId == gFinger2)
      {
         int area = PAL_GetTouchArea(lpEvent->tfinger.x, lpEvent->tfinger.y);
         if (g_iPrevTouch2 != area && area != TOUCH_NONE)
         {
            PAL_UnsetTouchAction(g_iPrevTouch2);
            g_iPrevTouch2 = area;
            PAL_SetTouchAction(area);
            g_dwFinger2Time = SDL_GetTicks() + 500;
         }
      }
      break;
   }
#endif
}

#if SDL_VERSION_ATLEAST(2,0,0)
static VOID
PAL_SetAppInBackground(
   BOOL                   fBackground
)
{
   g_bRenderPaused = fBackground;
   g_bAppInBackground = fBackground;

   if (!fBackground)
   {
      VIDEO_UpdateScreen(NULL);
   }
}
#endif

#if SDL_VERSION_ATLEAST(3,0,0)
static bool SDLCALL
PAL_AppEventWatch(
   void                  *lpUserData,
   SDL_Event             *lpEvent
)
/*++
  Purpose:

    SDL 3 never queues the events about going to the background and coming back. They
    only reach event watchers, during the call that notices them. On iOS and Android
    that is SDL_PumpEvents() on the thread running the game, as with any queued event.

  Parameters:

    [IN]  lpUserData - not used.

    [IN]  lpEvent - pointer to the event.

  Return value:

    Always true; the return value of an event watcher is ignored.

--*/
{
   if (lpEvent->type == SDL_EVENT_WILL_ENTER_BACKGROUND)
   {
      PAL_SetAppInBackground(TRUE);
   }
   else if (lpEvent->type == SDL_EVENT_DID_ENTER_FOREGROUND)
   {
      PAL_SetAppInBackground(FALSE);
   }
   return true;
}
#endif

static int SDLCALL
PAL_EventFilter(
   const SDL_Event       *lpEvent
)

/*++
  Purpose:

    SDL event filter function. A filter to process all events.

  Parameters:

    [IN]  lpEvent - pointer to the event.

  Return value:

    1 = the event will be added to the internal queue.
    0 = the event will be dropped from the queue.

--*/
{
   switch (lpEvent->type)
   {
#if SDL_VERSION_ATLEAST(2,0,0)
# if SDL_VERSION_ATLEAST(3,0,0)
   case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
       VIDEO_Resize(lpEvent->window.data1, lpEvent->window.data2);
       break;
#else
   case SDL_WINDOWEVENT:
      if (lpEvent->window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
      {
         //
         // resized the window
         //
         VIDEO_Resize(lpEvent->window.data1, lpEvent->window.data2);
      }
      break;

   case SDL_APP_WILLENTERBACKGROUND:
      PAL_SetAppInBackground(TRUE);
      break;

   case SDL_APP_DIDENTERFOREGROUND:
      PAL_SetAppInBackground(FALSE);
      break;
#endif
#else
   case SDL_VIDEORESIZE:
      //
      // resized the window
      //
      VIDEO_Resize(lpEvent->resize.w, lpEvent->resize.h);
      break;
#endif

   case SDL_QUIT:
      //
      // clicked on the close button of the window. Quit immediately.
      //
      PAL_Shutdown(0);
   }

   PAL_KeyboardEventFilter(lpEvent);
   PAL_MouseEventFilter(lpEvent);
   PAL_JoystickEventFilter(lpEvent);
   PAL_TouchEventFilter(lpEvent);

   //
   // All events are handled here; don't put anything to the internal queue
   //
   return 0;
}

VOID
PAL_ClearKeyState(
   VOID
)
/*++
  Purpose:

    Clear the record of pressed keys.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   g_InputState.dwKeyPress = 0;
}

VOID
PAL_InitInput(
   VOID
)
/*++
  Purpose:

    Initialize the input subsystem.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   memset((void *)&g_InputState, 0, sizeof(g_InputState));
   g_InputState.dir = kDirUnknown;
   g_InputState.prevdir = kDirUnknown;

   //
   // Check for joystick
   // MUST FOR PLATFORMS THAT DOES NOT SUPPORT JOYSTICKS HOTPLUG
   //
#if PAL_HAS_JOYSTICKS
   PAL_DetectJoystick();
#endif

   input_init_filter();

#if SDL_VERSION_ATLEAST(3,0,0)
   SDL_AddEventWatch(PAL_AppEventWatch, NULL);
#endif
}

VOID
PAL_ShutdownInput(
   VOID
)
/*++
  Purpose:

    Shutdown the input subsystem.

  Parameters:

    None.

  Return value:

    None.

--*/
{
#if SDL_VERSION_ATLEAST(3,0,0)
   SDL_RemoveEventWatch(PAL_AppEventWatch, NULL);
#endif

#if PAL_HAS_JOYSTICKS
   if (g_pJoy != NULL)
   {
      SDL_JoystickClose(g_pJoy);
      g_pJoy = NULL;
   }
#endif
   input_shutdown_filter();
}

static int
PAL_PollEvent(
   SDL_Event *event
)
/*++
  Purpose:

    Poll and process one event.

  Parameters:

    [OUT] event - Events polled from SDL.

  Return value:

    Return value of PAL_PollEvent.

--*/
{
   SDL_Event evt;

   int ret = SDL_PollEvent(&evt);
   if (ret != 0 && !input_event_filter(&evt, &g_InputState))
   {
      PAL_EventFilter(&evt);
   }

   if (event != NULL)
   {
      *event = evt;
   }

   return ret;
}

VOID
PAL_ProcessEvent(
   VOID
)
/*++
  Purpose:

    Process all events.

  Parameters:

    None.

  Return value:

    None.

--*/
{
#if PAL_HAS_JOYSTICKS
   g_InputState.joystickNeedUpdate = FALSE;
#endif
   while (PAL_PollEvent(NULL));

   //
   // The game waits here while it is in the background, without drawing anything. That also
   // keeps work for the GPU from piling up, as none of it can be submitted from there.
   //
   while (g_bAppInBackground)
   {
      SDL_Delay(50);
      while (PAL_PollEvent(NULL));
   }

   PAL_UpdateKeyboardState();
#if PAL_HAS_JOYSTICKS
   if(g_InputState.joystickNeedUpdate)
      PAL_UpdateJoyStickState();
#endif
#if PAL_HAS_TOUCH
   PAL_TouchRepeatCheck();
#endif
}

VOID
PAL_RegisterInputFilter(
   void (*init_filter)(),
   int (*event_filter)(const SDL_Event *, volatile PALINPUTSTATE *),
   void (*shutdown_filter)()
)
/*++
  Purpose:

    Register caller-defined input event filter.

  Parameters:

    [IN] init_filter - Filter that will be called inside PAL_InitInput
	[IN] event_filter - Filter that will be called inside PAL_PollEvent, 
	                    return non-zero value from this filter disables
						further internal event processing.
	[IN] shutdown_filter - Filter that will be called inside PAL_ShutdownInput

	Passing NULL to either parameter means the caller does not provide such filter.

  Return value:

    None.

--*/
{
	if (init_filter)
		input_init_filter = init_filter;
	if (event_filter)
		input_event_filter = event_filter;
	if (shutdown_filter)
		input_shutdown_filter = shutdown_filter;
}
