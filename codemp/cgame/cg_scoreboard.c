/*
===========================================================================
Copyright (C) 1999 - 2005, Id Software, Inc.
Copyright (C) 2000 - 2013, Raven Software, Inc.
Copyright (C) 2001 - 2013, Activision, Inc.
Copyright (C) 2013 - 2015, OpenJK contributors

This file is part of the OpenJK source code.

OpenJK is free software; you can redistribute it and/or modify it
under the terms of the GNU General Public License version 2 as
published by the Free Software Foundation.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, see <http://www.gnu.org/licenses/>.
===========================================================================
*/

// cg_scoreboard -- draw the scoreboard on top of the game screen
#include "cg_local.h"
#include "game/bg_saga.h"

// RESOLVE 1.3.3: o placar e desenhado em cg_resolve_load.c

int CG_GetTeamNonScoreCount(team_t team)
{
	int i = 0,count=0;
	clientInfo_t	*ci;

	for ( i = 0 ; i < cgs.maxclients ; i++ )
	{
		ci = &cgs.clientinfo[ i ];

		if ( (!ci->infoValid) || (team != ci->team && team != ci->siegeDesiredTeam) )
		{
			continue;
		}

		count++;
	}

 	return count;
}

int	CG_GetClassCount(team_t team,int siegeClass )
{
	int i = 0;
	int count = 0;
	clientInfo_t	*ci;
	siegeClass_t *scl;

	for ( i = 0 ; i < cgs.maxclients ; i++ )
	{
		ci = &cgs.clientinfo[ i ];

		if ((!ci->infoValid) || ( team != ci->team ))
		{
			continue;
		}

		scl = &bgSiegeClasses[ci->siegeIndex];

		// Correct class?
		if ( siegeClass != scl->classShader )
		{
			continue;
		}

		count++;
	}

 	return count;

}
