/*
* IceBreaker
* Copyright (c) 2000-2020 Matthew Miller <mattdm@mattdm.org>
* 
* <http://www.mattdm.org/icebreaker/>
*
* This program is free software; you can redistribute it and/or modify it
* under the terms of the GNU General Public License as published by the Free
* Software Foundation; either version 2 of the License, or (at your option)
* any later version.
*
* This program is distributed in the hope that it will be useful, but
* WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
* or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
* for more details.
*
* You should have received a copy of the GNU General Public License along
* with this program; if not, write to the Free Software Foundation, Inc.,
* 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
*
*/


#include <SDL.h>
#include <stdlib.h>
#include "icebreaker.h"
#include "globals.h"
#include "laundry.h"
#include "options.h"
#include "fullscreen.h"

// FIX: this needs total rewrite, dirty rects are not feasible when we copy
//      the whole surface (from cpu mem) to a texture (in gpu mem).
//      SDL docs say we can still lock specific rects of a texture, but this
//      would need to be timed against a "full" upload. not worth likely.
//      suggestion:
//      remove soil() everywhere and move clean()/updateall()
//      as render() to icebreaker.c

static int laundrycount;

void initlaundry()
{
	laundrycount=0;
}

void soil(SDL_Rect r)
{ // makes stuff dirty, of course.
	laundrycount++;
	if (laundrycount>=MAXDIRTY) // it's good to have this check here, but
	{                          // since this is the most-used function in
	                           // the whole program, it might be worth removing
	                           // for production builds...

		// fix -- we ought to at least fail gracefully.
		// (clean whole screen, laundrylist)
		// might be worth dynamically calculating the point at which
		// updating everything is more efficient than updating many
		// rects.
		fprintf(stderr, "Too much dirty laundry!\n");
		exit(1);
	}
}

void clean()
{
	updateall();
}

void updateall()
{
	SDL_Rect where = { 0, 0, WIDTH, HEIGHT };

	SDL_Renderer* renderer = SDL_GetRenderer(window);
	SDL_RenderClear(renderer);

	if (gameflags.isfullscreen)
	{
		// first copy titlebar surface
		where.h = FULLTOPMARGIN;
		SDL_UpdateTexture(texture, &where, titlebar->pixels, titlebar->pitch);

		// then copy screen surface with offset
		where.h = HEIGHT;
		where.y = FULLTOPMARGIN;
		SDL_UpdateTexture(texture, &where, screen->pixels, screen->pitch);
		SDL_RenderCopy(renderer, texture, NULL, NULL);
	}
	else
	{
		// copy screen surface
		SDL_UpdateTexture(texture, &where, screen->pixels, screen->pitch);
		SDL_RenderCopy(renderer, texture, &where, NULL);
	}

	SDL_RenderPresent(renderer);

	laundrycount=0;
}
