/*
* IceBreaker
* Copyright (c) 2002-2020 Matthew Miller <mattdm@mattdm.org> and
*   Enrico Tassi <gareuselesinge@infinito.it>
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
#include "text.h"
#include "titlebar.h"

static SDL_Point windowSize = { WIDTH, HEIGHT };

int makefullscreen()
{
	clean(); // very important!
		
	gameflags.isfullscreen = true;
	
	// Set Window Caption
	drawtitlebar(SDL_GetWindowTitle(window));

	// Save former size
	SDL_GetWindowSize(window, &windowSize.x, &windowSize.y);

	// Apply change
	SDL_Renderer* renderer = SDL_GetRenderer(window);
	SDL_RenderSetLogicalSize(renderer, WIDTH, FULLHEIGHT);
	SDL_SetWindowSize(window, WIDTH, FULLHEIGHT);
	SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN_DESKTOP);

	return 0;
}

int makewindowed()
{
	clean(); // very important!
	
	gameflags.isfullscreen = false;

	// Restore former size
	SDL_Renderer* renderer = SDL_GetRenderer(window);
	SDL_RenderSetLogicalSize(renderer, WIDTH, HEIGHT);
	SDL_SetWindowSize(window, windowSize.x, windowSize.y);
	SDL_SetWindowFullscreen(window, 0);

	return 0;
}
