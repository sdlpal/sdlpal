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

VOID
PAL_GameUpdate(
   BOOL       fTrigger
)
/*++
  Purpose:

    The main game logic routine. Update the status of everything.

  Parameters:

    [IN]  fTrigger - whether to process trigger events or not.

  Return value:

    None.

--*/
{
   WORD            wEventObjectID, wDir;
   int             i;
   LPEVENTOBJECT   p;
   WORD            wResult;

   //
   // Check for trigger events
   //
   if (fTrigger)
   {
      //
      // Check if we are entering a new scene
      //
      if (gpGlobals->fEnteringScene)
      {
         //
         // Run the script for entering the scene
         //
         gpGlobals->fEnteringScene = FALSE;

         i = gpGlobals->wNumScene - 1;
         gpGlobals->g.rgScene[i].wScriptOnEnter = PAL_RunTriggerScript(gpGlobals->g.rgScene[i].wScriptOnEnter, 0xFFFF);

         if (gpGlobals->fEnteringScene)
         {
            //
            // Don't go further as we're switching to another scene
            //
            return;
         }

         PAL_ClearKeyState();
         PAL_MakeScene();
      }

      //
      // Loop through all event objects in the current scene
      //
      for (wEventObjectID = gpGlobals->g.rgScene[gpGlobals->wNumScene - 1].wEventObjectIndex + 1;
         wEventObjectID <= gpGlobals->g.rgScene[gpGlobals->wNumScene].wEventObjectIndex;
         wEventObjectID++)
      {
         p = &gpGlobals->g.lprgEventObject[wEventObjectID - 1];

         if (p->sVanishTime != 0)
         {
            //
            // Update the vanish time for all event objects
            //
            p->sVanishTime += ((p->sVanishTime < 0) ? 1 : -1);
            continue;
         }

         if (p->sState < 0)
         {
            if (p->x < PAL_X(gpGlobals->viewport) ||
               p->x > PAL_X(gpGlobals->viewport) + 320 ||
               p->y < PAL_Y(gpGlobals->viewport) ||
               p->y > PAL_Y(gpGlobals->viewport) + 320)
            {
               p->sState = abs(p->sState);
               p->wCurrentFrameNum = 0;
            }
         }
         else if (p->sState > 0 && p->wTriggerMode >= kTriggerTouchNear)
         {
            //
            // This event object can be triggered without manually exploring
            //
            if (abs(PAL_X(gpGlobals->viewport) + PAL_X(gpGlobals->partyoffset) - p->x) +
               abs(PAL_Y(gpGlobals->viewport) + PAL_Y(gpGlobals->partyoffset) - p->y) * 2 <
               (p->wTriggerMode - kTriggerTouchNear) * 32 + 16)
            {
               //
               // Player is in the trigger zone.
               //

               if (p->nSpriteFrames)
               {
                  //
                  // The sprite has multiple frames. Try to adjust the direction.
                  //
                  int                xOffset, yOffset;

                  p->wCurrentFrameNum = 0;

                  xOffset = PAL_X(gpGlobals->viewport) + PAL_X(gpGlobals->partyoffset) - p->x;
                  yOffset = PAL_Y(gpGlobals->viewport) + PAL_Y(gpGlobals->partyoffset) - p->y;

                  if (xOffset > 0)
                  {
                     p->wDirection = ((yOffset > 0) ? kDirEast : kDirNorth);
                  }
                  else
                  {
                     p->wDirection = ((yOffset > 0) ? kDirSouth : kDirWest);
                  }

                  //
                  // Redraw the scene
                  //
                  PAL_UpdatePartyGestures(FALSE);

                  PAL_MakeScene();
                  VIDEO_UpdateScreen(NULL);
               }

               //
               // Execute the script.
               //
               p->wTriggerScript = PAL_RunTriggerScript(p->wTriggerScript, wEventObjectID);

               PAL_ClearKeyState();

               if (gpGlobals->fEnteringScene)
               {
                  //
                  // Don't go further on scene switching
                  //
                  return;
               }
            }
         }
      }
   }

   //
   // Run autoscript for each event objects
   //
   for (wEventObjectID = gpGlobals->g.rgScene[gpGlobals->wNumScene - 1].wEventObjectIndex + 1;
      wEventObjectID <= gpGlobals->g.rgScene[gpGlobals->wNumScene].wEventObjectIndex;
      wEventObjectID++)
   {
      p = &gpGlobals->g.lprgEventObject[wEventObjectID - 1];

      if (p->sState > 0 && p->sVanishTime == 0)
      {
         WORD wScriptEntry = p->wAutoScript;
         if (wScriptEntry != 0)
         {
            p->wAutoScript = PAL_RunAutoScript(wScriptEntry, wEventObjectID);
            if (gpGlobals->fEnteringScene)
            {
               //
               // Don't go further on scene switching
               //
               return;
            }
         }
      }

      //
      // Check if the player is in the way
      //
      if (fTrigger && p->sState >= kObjStateBlocker && p->wSpriteNum != 0 &&
         abs(p->x - PAL_X(gpGlobals->viewport) - PAL_X(gpGlobals->partyoffset)) +
         abs(p->y - PAL_Y(gpGlobals->viewport) - PAL_Y(gpGlobals->partyoffset)) * 2 <= 12)
      {
         //
         // Player is in the way, try to move a step
         //
         wDir = (p->wDirection + 1) % 4;
         for (i = 0; i < 4; i++)
         {
            int              x, y;
            PAL_POS          pos;

            x = PAL_X(gpGlobals->viewport) + PAL_X(gpGlobals->partyoffset);
            y = PAL_Y(gpGlobals->viewport) + PAL_Y(gpGlobals->partyoffset);

            x += ((wDir == kDirWest || wDir == kDirSouth) ? -16 : 16);
            y += ((wDir == kDirWest || wDir == kDirNorth) ? -8 : 8);

            pos = PAL_XY(x, y);

            if (!PAL_CheckObstacleWithRange(pos, TRUE, 0, TRUE))
            {
               //
               // move here
               //
               gpGlobals->viewport = PAL_XY(
                  PAL_X(pos) - PAL_X(gpGlobals->partyoffset),
                  PAL_Y(pos) - PAL_Y(gpGlobals->partyoffset));

               break;
            }

            wDir = (wDir + 1) % 4;
         }
      }
   }

   if (--gpGlobals->wChasespeedChangeCycles == 0)
   {
      gpGlobals->wChaseRange = 1;
   }

   gpGlobals->dwFrameNum++;
}

VOID
PAL_GameUseItem(
   VOID
)
/*++
  Purpose:

    Allow player use an item in the game.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   WORD         wObject;

   while (TRUE)
   {
      wObject = PAL_ItemSelectMenu(NULL, kItemFlagUsable);

      if (wObject == 0)
      {
         return;
      }

      if (!(gpGlobals->g.rgObject[wObject].item.wFlags & kItemFlagApplyToAll))
      {
         //
         // Select the player to use the item on
         //
         WORD     wPlayer = 0;

         while (TRUE)
         {
            wPlayer = PAL_ItemUseMenu(wObject);

            if (wPlayer == MENUITEM_VALUE_CANCELLED)
            {
               break;
            }

            //
            // Run the script
            //
            gpGlobals->g.rgObject[wObject].item.wScriptOnUse =
               PAL_RunTriggerScript(gpGlobals->g.rgObject[wObject].item.wScriptOnUse, wPlayer);

            //
            // Remove the item if the item is consuming and the script succeeded
            //
            if ((gpGlobals->g.rgObject[wObject].item.wFlags & kItemFlagConsuming) &&
               g_fScriptSuccess)
            {
               PAL_AddItemToInventory(wObject, -1);
            }
         }
      }
      else
      {
         //
         // Run the script
         //
         gpGlobals->g.rgObject[wObject].item.wScriptOnUse =
            PAL_RunTriggerScript(gpGlobals->g.rgObject[wObject].item.wScriptOnUse, 0xFFFF);

         //
         // Remove the item if the item is consuming and the script succeeded
         //
         if ((gpGlobals->g.rgObject[wObject].item.wFlags & kItemFlagConsuming) &&
            g_fScriptSuccess)
         {
            PAL_AddItemToInventory(wObject, -1);
         }

         return;
      }
   }
}

VOID
PAL_GameEquipItem(
   VOID
)
/*++
  Purpose:

    Allow player equip an item in the game.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   WORD      wObject;

   while (TRUE)
   {
      wObject = PAL_ItemSelectMenu(NULL, kItemFlagEquipable);

      if (wObject == 0)
      {
         return;
      }

      PAL_EquipItemMenu(wObject);
   }
}

TRIGGERRANGE
PAL_GetSearchTriggerRange(
   VOID
)
/*++
  Purpose:

    Calculate 13 checkpoint coordinates for manual event search.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   int                x, y, xOffset, yOffset, i;
   LPEVENTOBJECT      p;
   TRIGGERRANGE       rgRange;

   //
   // Get the party location
   //
   x = PAL_X(gpGlobals->viewport) + PAL_X(gpGlobals->partyoffset);
   y = PAL_Y(gpGlobals->viewport) + PAL_Y(gpGlobals->partyoffset);

   if (gpGlobals->wPartyDirection == kDirNorth || gpGlobals->wPartyDirection == kDirEast)
   {
      xOffset = 16;
   }
   else
   {
      xOffset = -16;
   }

   if (gpGlobals->wPartyDirection == kDirEast || gpGlobals->wPartyDirection == kDirSouth)
   {
      yOffset = 8;
   }
   else
   {
      yOffset = -8;
   }

   rgRange.rgPos[0] = PAL_XY(x, y);

   for (i = 0; i < 4; i++)
   {
      rgRange.rgPos[i * 3 + 1] = PAL_XY(x + xOffset, y + yOffset);
      rgRange.rgPos[i * 3 + 2] = PAL_XY(x, y + yOffset * 2);
      rgRange.rgPos[i * 3 + 3] = PAL_XY(x + 2 * xOffset, y);
      x += xOffset;
      y += yOffset;
   }

   return rgRange;
}

VOID
PAL_Search(
   VOID
)
/*++
  Purpose:

    Process searching trigger events.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   int                x, y, xOffset, yOffset, dx, dy, dh, ex, ey, eh, i, k, l;
   LPEVENTOBJECT      p;
   TRIGGERRANGE       rgRange;

   rgRange = PAL_GetSearchTriggerRange();

   for (i = 0; i < 13; i++)
   {
      //
      // Convert to map location
      //
      dh = ((PAL_X(rgRange.rgPos[i]) % 32) ? 1 : 0);
      dx = PAL_X(rgRange.rgPos[i]) / 32;
      dy = PAL_Y(rgRange.rgPos[i]) / 16;

      //
      // Loop through all event objects
      //
      for (k = gpGlobals->g.rgScene[gpGlobals->wNumScene - 1].wEventObjectIndex;
         k < gpGlobals->g.rgScene[gpGlobals->wNumScene].wEventObjectIndex; k++)
      {
         p = &(gpGlobals->g.lprgEventObject[k]);
         ex = p->x / 32;
         ey = p->y / 16;
         eh = ((p->x % 32) ? 1 : 0);

         if (p->sState <= 0 || p->wTriggerMode >= kTriggerTouchNear ||
            p->wTriggerMode * 6 - 4 <= i || dx != ex || dy != ey || dh != eh)
         {
            continue;
         }

         //
         // Adjust direction/gesture for party members and the event object
         //
         if (p->nSpriteFrames * 4 > p->wCurrentFrameNum)
         {
            p->wCurrentFrameNum = 0; // use standing gesture
            p->wDirection = (gpGlobals->wPartyDirection + 2) % 4; // face the party

            for (l = 0; l <= gpGlobals->wMaxPartyMemberIndex; l++)
            {
               //
               // All party members should face the event object
               //
               gpGlobals->rgParty[l].wFrame = gpGlobals->wPartyDirection * 3;
            }

            //
            // Redraw everything
            //
            PAL_MakeScene();
            VIDEO_UpdateScreen(NULL);
         }

         //
         // Execute the script
         //
         p->wTriggerScript = PAL_RunTriggerScript(p->wTriggerScript, k + 1);

         //
         // Clear inputs and delay for a short time
         //
         UTIL_Delay(50);
         PAL_ClearKeyState();

         return; // don't go further
      }
   }
}

#define PAL_MOVE_INTERP_STEPS       4
#define PAL_MOVE_INTERP_FPS         30
#define PAL_MOVE_INTERP_ACTION_KEYS \
   (kKeyMenu | kKeyUseItem | kKeyThrowItem | kKeyForce | kKeyStatus | kKeySearch | kKeyFlee)

static DWORD s_dwAvgMoveDrawMs = 0;
static BOOL  s_fMoveInterpThrottled = FALSE;

static inline void
PAL_UpdateMoveDrawCost(
   DWORD dwDrawMs
)
{
   if (s_dwAvgMoveDrawMs == 0)
   {
      s_dwAvgMoveDrawMs = dwDrawMs > 36 ? 36 : dwDrawMs;
   }
   else
   {
      s_dwAvgMoveDrawMs = (s_dwAvgMoveDrawMs * 3 + dwDrawMs + 2) / 4;
   }
   if (!s_fMoveInterpThrottled && s_dwAvgMoveDrawMs > 54)
   {
      s_fMoveInterpThrottled = TRUE;
   }
   else if (s_fMoveInterpThrottled && s_dwAvgMoveDrawMs <= 42)
   {
      s_fMoveInterpThrottled = FALSE;
   }
}

static inline int
PAL_InterpLinear(
   int prev,
   int curr,
   int step
)
{
   int d = curr - prev;
   return prev + (d * step + (d >= 0 ? PAL_MOVE_INTERP_STEPS / 2 : -(PAL_MOVE_INTERP_STEPS / 2))) / PAL_MOVE_INTERP_STEPS;
}

VOID
PAL_MoveInterpBegin(
   PAL_MOVE_INTERP *lpState
)
{
   int iMaxParty = MAX_PLAYABLE_PLAYER_ROLES < PAL_MOVE_INTERP_MAX_PARTY ?
      MAX_PLAYABLE_PLAYER_ROLES : PAL_MOVE_INTERP_MAX_PARTY;

   lpState->fActive = gConfig.fSmoothMovement;
   if (!lpState->fActive)
   {
      return;
   }

   lpState->dwFrameStart = SDL_GetTicks();
   lpState->wPrevScene = gpGlobals->wNumScene;
   lpState->iPrevVpX = PAL_X(gpGlobals->viewport);
   lpState->iPrevVpY = PAL_Y(gpGlobals->viewport);
   lpState->iPrevPartyCount = (int)gpGlobals->wMaxPartyMemberIndex + 1 + gpGlobals->nFollower;
   if (lpState->iPrevPartyCount > iMaxParty)
   {
      lpState->iPrevPartyCount = iMaxParty;
   }
   for (int i = 0; i < lpState->iPrevPartyCount; i++)
   {
      lpState->iPrevPartyWX[i] = lpState->iPrevVpX + gpGlobals->rgParty[i].x;
      lpState->iPrevPartyWY[i] = lpState->iPrevVpY + gpGlobals->rgParty[i].y;
   }

   lpState->iEvtFirst = 0;
   lpState->iEvtCount = 0;
   if (lpState->wPrevScene >= 1 && lpState->wPrevScene < MAX_SCENES)
   {
      int iEvtLast = gpGlobals->g.rgScene[lpState->wPrevScene].wEventObjectIndex;
      lpState->iEvtFirst = gpGlobals->g.rgScene[lpState->wPrevScene - 1].wEventObjectIndex;
      if (iEvtLast > gpGlobals->g.nEventObject) iEvtLast = gpGlobals->g.nEventObject;
      if (lpState->iEvtFirst >= 0 && iEvtLast > lpState->iEvtFirst)
      {
         lpState->iEvtCount = iEvtLast - lpState->iEvtFirst;
         if (lpState->iEvtCount > PAL_MOVE_INTERP_MAX_EVENTS)
         {
            lpState->iEvtCount = PAL_MOVE_INTERP_MAX_EVENTS;
         }
         for (int k = 0; k < lpState->iEvtCount; k++)
         {
            LPEVENTOBJECT e = &gpGlobals->g.lprgEventObject[lpState->iEvtFirst + k];
            lpState->rgPrevEvtX[k] = e->x;
            lpState->rgPrevEvtY[k] = e->y;
            lpState->rgPrevEvtVis[k] = (e->sState > 0 && e->sVanishTime == 0) ? 1 : 0;
         }
      }
   }
}

BOOL
PAL_MoveInterpPresent(
   const PAL_MOVE_INTERP *lpState,
   BOOL                   fAbortOnKeys
)
{
   if (!lpState->fActive || !gConfig.fSmoothMovement)
   {
      PAL_MakeScene();
      VIDEO_UpdateScreen(NULL);
      return TRUE;
   }

   //
   // Draw-time movement interpolation (4 uniform sub-frames at 30 FPS with
   // exact (+-4, +-2) px steps). Logical coordinates are only substituted
   // during drawing and restored immediately afterward so events, menus,
   // saves and scripts stay 100% untouched at the original 10 Hz logic rate.
   //
   int iCurrVpX = PAL_X(gpGlobals->viewport), iCurrVpY = PAL_Y(gpGlobals->viewport);
   int iVpDX = iCurrVpX - lpState->iPrevVpX, iVpDY = iCurrVpY - lpState->iPrevVpY;
   int iMaxParty = MAX_PLAYABLE_PLAYER_ROLES < PAL_MOVE_INTERP_MAX_PARTY ?
      MAX_PLAYABLE_PLAYER_ROLES : PAL_MOVE_INTERP_MAX_PARTY;
   BOOL fDidInterp = FALSE, fAborted = FALSE;
#if SDL_VERSION_ATLEAST(2,0,0)
   Uint64 uFreq = SDL_GetPerformanceFrequency();
   Uint64 uStepTicks = uFreq / PAL_MOVE_INTERP_FPS;
   Uint64 uInterpStart = 0;
#else
   DWORD dwInterpStart = 0;
#endif

   if (gpGlobals->wNumScene == lpState->wPrevScene && !gpGlobals->fNeedToFadeIn &&
       !VIDEO_IsShaking() &&
       (!fAbortOnKeys || !(g_InputState.dwKeyPress & PAL_MOVE_INTERP_ACTION_KEYS)) &&
       (iVpDX != 0 || iVpDY != 0) && abs(iVpDX) <= 48 && abs(iVpDY) <= 24 &&
       SDL_GetTicks() - lpState->dwFrameStart < 35 &&
       !s_fMoveInterpThrottled)
   {
      PAL_POS currViewport = gpGlobals->viewport;
      int iCurrPartyCount = (int)gpGlobals->wMaxPartyMemberIndex + 1 + gpGlobals->nFollower;
      int iPartyInterpCount;
      SHORT rgCurrPartyX[PAL_MOVE_INTERP_MAX_PARTY], rgCurrPartyY[PAL_MOVE_INTERP_MAX_PARTY];
      SHORT rgCurrEvtX[PAL_MOVE_INTERP_MAX_EVENTS], rgCurrEvtY[PAL_MOVE_INTERP_MAX_EVENTS];
      BYTE rgInterpEvt[PAL_MOVE_INTERP_MAX_EVENTS];

      if (iCurrPartyCount > iMaxParty) iCurrPartyCount = iMaxParty;
      iPartyInterpCount = lpState->iPrevPartyCount < iCurrPartyCount ? lpState->iPrevPartyCount : iCurrPartyCount;
      for (int i = 0; i < iPartyInterpCount; i++)
      {
         rgCurrPartyX[i] = gpGlobals->rgParty[i].x;
         rgCurrPartyY[i] = gpGlobals->rgParty[i].y;
      }
      for (int k = 0; k < lpState->iEvtCount; k++)
      {
         LPEVENTOBJECT e = &gpGlobals->g.lprgEventObject[lpState->iEvtFirst + k];
         int edx = e->x - lpState->rgPrevEvtX[k], edy = e->y - lpState->rgPrevEvtY[k];
         rgCurrEvtX[k] = e->x;
         rgCurrEvtY[k] = e->y;
         rgInterpEvt[k] = (lpState->rgPrevEvtVis[k] && e->sState > 0 && e->sVanishTime == 0 &&
            (edx != 0 || edy != 0) && abs(edx) <= 48 && abs(edy) <= 24) ? 1 : 0;
      }

      fDidInterp = TRUE;
#if SDL_VERSION_ATLEAST(2,0,0)
      uInterpStart = SDL_GetPerformanceCounter();
#else
      dwInterpStart = SDL_GetTicks();
#endif

      for (int step = 1; step < PAL_MOVE_INTERP_STEPS; step++)
      {
         int ix = PAL_InterpLinear(lpState->iPrevVpX, iCurrVpX, step);
         int iy = PAL_InterpLinear(lpState->iPrevVpY, iCurrVpY, step);
         gpGlobals->viewport = PAL_XY(ix, iy);
         for (int i = 0; i < iPartyInterpCount; i++)
         {
            int cwx = iCurrVpX + rgCurrPartyX[i], cwy = iCurrVpY + rgCurrPartyY[i];
            if (abs(cwx - lpState->iPrevPartyWX[i]) <= 48 && abs(cwy - lpState->iPrevPartyWY[i]) <= 32)
            {
               gpGlobals->rgParty[i].x = (SHORT)(PAL_InterpLinear(lpState->iPrevPartyWX[i], cwx, step) - ix);
               gpGlobals->rgParty[i].y = (SHORT)(PAL_InterpLinear(lpState->iPrevPartyWY[i], cwy, step) - iy);
            }
         }
         for (int k = 0; k < lpState->iEvtCount; k++)
         {
            if (rgInterpEvt[k])
            {
               LPEVENTOBJECT e = &gpGlobals->g.lprgEventObject[lpState->iEvtFirst + k];
               e->x = (SHORT)PAL_InterpLinear(lpState->rgPrevEvtX[k], rgCurrEvtX[k], step);
               e->y = (SHORT)PAL_InterpLinear(lpState->rgPrevEvtY[k], rgCurrEvtY[k], step);
            }
         }

         DWORD dwDrawStart = SDL_GetTicks();
         PAL_SetSceneInterpolating(TRUE);
         PAL_MakeScene();
         VIDEO_UpdateScreen(NULL);
         PAL_SetSceneInterpolating(FALSE);
         PAL_UpdateMoveDrawCost(SDL_GetTicks() - dwDrawStart);

         gpGlobals->viewport = currViewport;
         for (int i = 0; i < iPartyInterpCount; i++)
         {
            gpGlobals->rgParty[i].x = rgCurrPartyX[i];
            gpGlobals->rgParty[i].y = rgCurrPartyY[i];
         }
         for (int k = 0; k < lpState->iEvtCount; k++)
         {
            if (rgInterpEvt[k])
            {
               LPEVENTOBJECT e = &gpGlobals->g.lprgEventObject[lpState->iEvtFirst + k];
               e->x = rgCurrEvtX[k];
               e->y = rgCurrEvtY[k];
            }
         }

         PAL_ProcessEvent();
#if SDL_VERSION_ATLEAST(2,0,0)
         {
            Uint64 uNextSub = uInterpStart + (Uint64)step * uStepTicks;
            while (SDL_GetPerformanceCounter() < uNextSub)
            {
               if (gpGlobals->wNumScene != lpState->wPrevScene || gpGlobals->fEnteringScene ||
                   gpGlobals->fNeedToFadeIn || gpGlobals->viewport != currViewport ||
                   (fAbortOnKeys && (g_InputState.dwKeyPress & PAL_MOVE_INTERP_ACTION_KEYS)))
               {
                  fAborted = TRUE;
                  break;
               }
               PAL_ProcessEvent();
               SDL_Delay(1);
            }
         }
#else
         {
            DWORD dwNextSub = dwInterpStart + (DWORD)(step * 1000 / PAL_MOVE_INTERP_FPS);
            while (!SDL_TICKS_PASSED(SDL_GetTicks(), dwNextSub))
            {
               if (gpGlobals->wNumScene != lpState->wPrevScene || gpGlobals->fEnteringScene ||
                   gpGlobals->fNeedToFadeIn || gpGlobals->viewport != currViewport ||
                   (fAbortOnKeys && (g_InputState.dwKeyPress & PAL_MOVE_INTERP_ACTION_KEYS)))
               {
                  fAborted = TRUE;
                  break;
               }
               PAL_ProcessEvent();
               SDL_Delay(1);
            }
         }
#endif
         if (gpGlobals->fEnteringScene || gpGlobals->wNumScene != lpState->wPrevScene)
         {
            return FALSE;
         }
         if (fAborted || gpGlobals->fNeedToFadeIn || gpGlobals->viewport != currViewport ||
             (fAbortOnKeys && (g_InputState.dwKeyPress & PAL_MOVE_INTERP_ACTION_KEYS)))
         {
            fAborted = TRUE;
            break;
         }
      }
   }

   BOOL fWasFadeIn = gpGlobals->fNeedToFadeIn;
   DWORD dwDrawStart = SDL_GetTicks();
   PAL_MakeScene();
   VIDEO_UpdateScreen(NULL);
   if (!fWasFadeIn)
   {
      PAL_UpdateMoveDrawCost(SDL_GetTicks() - dwDrawStart);
   }

   if (fDidInterp && !fAborted && !fWasFadeIn)
   {
      PAL_ProcessEvent();
#if SDL_VERSION_ATLEAST(2,0,0)
      Uint64 uFinal = uInterpStart + (Uint64)PAL_MOVE_INTERP_STEPS * uStepTicks;
      while (SDL_GetPerformanceCounter() < uFinal)
      {
         if (gpGlobals->wNumScene != lpState->wPrevScene || gpGlobals->fEnteringScene ||
             (fAbortOnKeys && (g_InputState.dwKeyPress & PAL_MOVE_INTERP_ACTION_KEYS)))
         {
            break;
         }
         PAL_ProcessEvent();
         SDL_Delay(1);
      }
#else
      DWORD dwFinal = dwInterpStart + (DWORD)(PAL_MOVE_INTERP_STEPS * 1000 / PAL_MOVE_INTERP_FPS);
      while (!SDL_TICKS_PASSED(SDL_GetTicks(), dwFinal))
      {
         if (gpGlobals->wNumScene != lpState->wPrevScene || gpGlobals->fEnteringScene ||
             (fAbortOnKeys && (g_InputState.dwKeyPress & PAL_MOVE_INTERP_ACTION_KEYS)))
         {
            break;
         }
         PAL_ProcessEvent();
         SDL_Delay(1);
      }
#endif
   }
   return TRUE;
}

VOID
PAL_StartFrame(
   VOID
)
/*++
  Purpose:

    Starts a video frame. Called once per video frame.

  Parameters:

    None.

  Return value:

    None.

--*/
{
   PAL_MOVE_INTERP interp;
   PAL_MoveInterpBegin(&interp);

   //
   // Run the game logic of one frame
   //
   PAL_GameUpdate(TRUE);
   if (gpGlobals->fEnteringScene)
   {
      return;
   }

   //
   // Update the positions and gestures of party members
   //
   PAL_UpdateParty();

   //
   // Update the scene
   //
   if (!PAL_MoveInterpPresent(&interp, TRUE))
   {
      return;
   }

   if (g_InputState.dwKeyPress & kKeyMenu)
   {
      //
      // Show the in-game menu
      //
      PAL_InGameMenu();
   }
   else if (g_InputState.dwKeyPress & kKeyUseItem)
   {
      //
      // Show the use item menu
      //
      PAL_GameUseItem();
   }
   else if (g_InputState.dwKeyPress & kKeyThrowItem)
   {
      //
      // Show the equipment menu
      //
      PAL_GameEquipItem();
   }
   else if (g_InputState.dwKeyPress & kKeyForce)
   {
      //
      // Show the magic menu
      //
      PAL_InGameMagicMenu();
   }
   else if (g_InputState.dwKeyPress & kKeyStatus)
   {
      //
      // Show the player status
      //
      PAL_PlayerStatus();
   }
   else if (g_InputState.dwKeyPress & kKeySearch)
   {
      //
      // Process search events
      //
      PAL_Search();
   }
   else if (g_InputState.dwKeyPress & kKeyFlee)
   {
      //
      // Quit Game
      //
      PAL_QuitGame();
   }
}

static inline VOID
PAL_WaitForKeyInternal(
   WORD      wTimeOut,
   BOOL      fAllowAnyKey
)
/*++
  Purpose:

    Wait for any key.

  Parameters:

    [IN]  wTimeOut - the maximum time of the waiting. 0 = wait forever.

    [IN]  fAllowAnyKey - Whether any key are allowed. If no, only KeySearch and KeyMenu allowed.

  Return value:

    None.

--*/
{
   DWORD     dwTimeOut = SDL_GetTicks() + wTimeOut;

   PAL_ClearKeyState();

   while (wTimeOut == 0 || !SDL_TICKS_PASSED(SDL_GetTicks(), dwTimeOut))
   {
      UTIL_Delay(5);

      if (g_InputState.dwKeyPress && fAllowAnyKey
         || g_InputState.dwKeyPress & (kKeySearch | kKeyMenu))
      {
         break;
      }
   }
}

VOID
PAL_WaitForKey(
   WORD      wTimeOut
)
/*++
  Purpose:

    Wait for KeySearch and KeyMenu.

  Parameters:

    [IN]  wTimeOut - the maximum time of the waiting. 0 = wait forever.

  Return value:

    None.

--*/
{
   PAL_WaitForKeyInternal(wTimeOut, FALSE);
}

VOID
PAL_WaitForAnyKey(
   WORD      wTimeOut
)
/*++
  Purpose:

    Wait for any key.

  Parameters:

    [IN]  wTimeOut - the maximum time of the waiting. 0 = wait forever.

  Return value:

    None.

--*/
{
   PAL_WaitForKeyInternal(wTimeOut, TRUE);
}
