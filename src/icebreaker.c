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
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#ifndef __MINGW32__
	#include <pwd.h>
#endif
#include <string.h>
#include <sys/types.h>

#include "icebreaker.h"
#include "penguin.h"
#include "line.h"
#include "sound.h"
#include "globals.h"
#include "grid.h"
#include "level.h"
#include "intro.h"
#include "text.h"
#include "transition.h"
#include "hiscore.h"
#include "dialog.h"
#include "options.h"
#include "fullscreen.h"
#include "cursor.h"
#include "themes.h"
#include "titlebar.h"
#include "benchmark.h"
#include "misc.h"

// global
SDL_Window* window = NULL;
SDL_Renderer* renderer = NULL;
SDL_Texture* texture = NULL;
SDL_PixelFormatEnum textureFormat = SDL_PIXELFORMAT_UNKNOWN;
SDL_Surface* screen = NULL;
SDL_Surface* titlebar = NULL;

char username[50]; // FIX -- move this into the options struct?
char homedir[255];

SDL_Surface * penguinicon = NULL;

// functions

int setup(void);
void cleanup(void);

/************************************************************************/

int setup(void)
{
	struct passwd * userinfo;
	int newuser=false;
	SDL_RendererInfo rendererInfo = {0};
	int i;

	srandom(time(NULL)+getpid());	
	
	//stupid buffers
	setvbuf(stdout,(char *)NULL, _IOLBF, 0);
	
	userinfo = getpwuid(getuid()); // FIX -- make this part of the options struct; and maybe save in options file
	snprintf(username,50,"%s",userinfo->pw_name); // not like it's gonna be fifty characters. but y'know. note: gets chopped to fit in gethighusername().
	snprintf(homedir,255,"%s",userinfo->pw_dir); // fix - use OS define for length

	inithiscores();
	newuser=readoptions();		

	if (commandline.fullscreen==FULLSCREENOFF)
		options.fullscreen=FULLSCREENOFF;	
	else if (commandline.fullscreen==FULLSCREENON && options.fullscreen==FULLSCREENOFF)
		options.fullscreen=FULLSCREENON;

	SDL_SetHint(SDL_HINT_APP_NAME, "IceBreaker");

	if (SDL_Init(SDL_INIT_VIDEO))
	{
		fprintf(stderr, "Hey. We're gonna need some graphics.\n"
		                "SDL error: " 
		                "%s\n\n", SDL_GetError());
		exit(1);
	}
	
	atexit(cleanup);

	window = SDL_CreateWindow("IceBreaker", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		WIDTH, HEIGHT, SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
	renderer = SDL_CreateRenderer(window, -1, 0);

	if (window == NULL || renderer == NULL)
	{
		fprintf(stderr, "Help! Couldn't get a window/renderer.\n"
		                "SDL error: "
		                "%s\n\n", SDL_GetError());
		exit(1);
	}

	// FIX: nearest is more sharp, looks good with integer scaling, but linear/best
	//      is better with float scaling. make this configurable in menu?
	//      currently only possible with env var:
	//        export SDL_RENDER_SCALE_QUALITY="best"
	//      if env var is set, do not force it
	if(SDL_GetHint(SDL_HINT_RENDER_SCALE_QUALITY) == NULL)
	{
		SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
		SDL_RenderSetIntegerScale(renderer, true);
	}
	SDL_RenderSetLogicalSize(renderer, WIDTH, HEIGHT);

	// Look for the best format meeting our requirements
	// Nowadays every renderer should tell us it prefers a 32 bit format
	SDL_GetRendererInfo(renderer, &rendererInfo);
	for(i = 0; i < rendererInfo.num_texture_formats; i++)
	{
		if(SDL_BITSPERPIXEL(rendererInfo.texture_formats[i]) >= VIDEODEPTH)
		{
			textureFormat = rendererInfo.texture_formats[i];
			break;
		}
	}

	if(textureFormat == SDL_PIXELFORMAT_UNKNOWN)
	{
		fprintf(stderr, "Couldn't get a valid texture format.\n"
		                "SDL error: "
		                "%s\n\n", SDL_GetError());
		exit(1);
	}

	texture = SDL_CreateTexture(renderer, textureFormat, SDL_TEXTUREACCESS_STREAMING,
		WIDTH, FULLHEIGHT);
	// Query the final format, because it might be different (for easier conversion)
	SDL_QueryTexture(texture, &textureFormat, NULL, NULL, NULL);

	screen = SDL_CreateRGBSurfaceWithFormat(0, WIDTH, HEIGHT, 0, textureFormat);
	titlebar = SDL_CreateRGBSurfaceWithFormat(0, WIDTH, FULLTOPMARGIN, 0, textureFormat);

	penguinicon = SDL_LoadBMP(DATAPREFIX "/" PENGUINICONFILE);
	if (penguinicon==NULL) fprintf(stderr, "Icon not loaded!\n\n*** IceBreaker probably wasn't installed properly. ***\n\n");
	else SDL_SetWindowIcon(window, penguinicon);

	initsound();

	inittext();

	initgrid();

	initcursors();

	if (strlen(commandline.theme)>0)
		settheme(commandline.theme);
	else
		settheme(options.theme);

	if (options.fullscreen!=FULLSCREENOFF)
	{
		makefullscreen();
	}

	return newuser;
}

void cleanup()
{
	quitgrid();
	quitsound();
	quitcursors();

	SDL_FreeSurface(penguinicon);
	SDL_FreeSurface(titlebar);
	SDL_FreeSurface(screen);
	SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);

	SDL_Quit();
	writeoptions();
	writedelayedhiscores();
}



int main(int argc,char** argv)
{
	int done = false;
	int level=0;
	ScoreSheet levelscore;
	long totalscore=0;
	char windowtitle[39];
	LevelExitType levelresult;
	int newuser=false;
	int rc=0;

	#ifdef NEEDCHANGETOARGV0PATH
	changetoargv0path(argv[0]);
	#endif

	rc=parsecommandline(argc,argv);
	if (rc) return rc;
			
	newuser=setup();
	
	drawtitlebar("IceBreaker");

#if DEVELRELEASE
	if (gameflags.benchmarkmode)
	{
		drawtitlebar("IceBreaker -- Benchmark mode");
		rc=benchmark();
		return rc;
	}
#endif /* DEVELRELEASE */

	done=intro();	

	if (!done && newuser)
	{ // no options file; using the default
		setcursor(CURSORCLICK);
		if (popuphelp()==POPUPQUITGAME) done=true;
		setcursor(CURSORARROW);
	}
	
		
 	while(!done)
	{
		level++;
		if (level>=MAXPENGUINS) level=MAXPENGUINS-1;

		switch (options.difficulty)
		{
			case NORMAL:
				snprintf(windowtitle,39,"IceBreaker -- Level %d",level);
			break;
			case HARD:
				snprintf(windowtitle,39,"IceBreaker -- Level %d (Hard)",level);
			break;
			case EASY:
				snprintf(windowtitle,39,"IceBreaker -- Level %d (Easy)",level);
			break;
		}			
		drawtitlebar(windowtitle);
		
		if (!strcmp(commandline.theme,"random") || (strlen(commandline.theme)==0 && !strcmp(options.theme,"random")))
			settheme("random");
		
		levelresult=playlevel(level,totalscore,&levelscore);
		
  		drawtitlebar("IceBreaker");
		
		totalscore+= levelscore.basescore + levelscore.clearbonus + levelscore.lifebonus;
		
		switch (levelresult)
		{
			case QUIT:
				done=true;
			break;
			case DEAD:
				done=gameover(totalscore);
			// falls through
			case ZERO:
				// hooray! modifying the index variable in the loop!
				// good coding practice at its finest!
				level=0; 
				totalscore=0; 
			break;
			case ERROR:
				fprintf(stderr,"Level error -- this should never happen.\n");
			break;
			case PASS:			
				// level completed successfully
				done=intermission(&levelscore,level+1);
			break;
		}

	}
	
	return rc;
}
