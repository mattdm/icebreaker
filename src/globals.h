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
* with this program; if not, write to the Free Software Foundation, Inc., 59
* Temple Place, Suite 330, Boston, MA 02111-1307 USA
*
*/

#ifndef GLOBALS_H
#define GLOBALS_H

// fix -- move this file to "icebreaker.h", after moving that stuff
// to config.h

extern SDL_Window* window;
extern SDL_Texture* texture;
extern SDL_PixelFormatEnum textureFormat;
extern SDL_Surface* screen;
extern SDL_Surface* titlebar;

extern char username[50];
extern char homedir[255];

#endif /* GLOBALS_H */
