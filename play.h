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

#ifndef PLAY_H
#define PLAY_H

#include "common.h"

PAL_C_LINKAGE_BEGIN

VOID
PAL_GameUpdate(
   BOOL       fTrigger
);

VOID
PAL_GameUseItem(
   VOID
);

VOID
PAL_GameEquipItem(
   VOID
);

TRIGGERRANGE
PAL_GetSearchTriggerRange(
   VOID
);

VOID
PAL_Search(
   VOID
);

VOID
PAL_StartFrame(
   VOID
);

#define PAL_MOVE_INTERP_MAX_PARTY   6
#define PAL_MOVE_INTERP_MAX_EVENTS  256

typedef struct tagPAL_MOVE_INTERP
{
   BOOL   fActive;
   DWORD  dwFrameStart;
   WORD   wPrevScene;
   int    iPrevVpX, iPrevVpY;
   int    iPrevPartyCount;
   int    iPrevPartyWX[PAL_MOVE_INTERP_MAX_PARTY];
   int    iPrevPartyWY[PAL_MOVE_INTERP_MAX_PARTY];
   int    iEvtFirst, iEvtCount;
   SHORT  rgPrevEvtX[PAL_MOVE_INTERP_MAX_EVENTS];
   SHORT  rgPrevEvtY[PAL_MOVE_INTERP_MAX_EVENTS];
   BYTE   rgPrevEvtVis[PAL_MOVE_INTERP_MAX_EVENTS];
} PAL_MOVE_INTERP;

VOID
PAL_MoveInterpBegin(
   PAL_MOVE_INTERP *lpState
);

BOOL
PAL_MoveInterpPresent(
   const PAL_MOVE_INTERP *lpState,
   BOOL                   fAbortOnKeys
);

VOID
PAL_WaitForKey(
   WORD      wTimeOut
);

VOID
PAL_WaitForAnyKey(
   WORD      wTimeOut
);

PAL_C_LINKAGE_END

#endif
