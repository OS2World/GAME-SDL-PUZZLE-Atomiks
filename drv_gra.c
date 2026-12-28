/*
 * Graphic driver for Atomiks, using SDL as backend
 * Copyright (C) Mateusz Viste 2014, 2015
 */


#include <stdio.h>    /* puts(), printf() */
#include <stdlib.h>   /* malloc(), free() */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <SDL3/SDL.h>

#include "drv_gra.h" /* include self for control */

#include "gz.h"
#include "sdl3_window_compat.h"
#include "sdl3_render_compat.h"

#define SCALE 2

struct gra_sprite {
  SDL_Texture *ptr;
  int w;
  int h;
};

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;


/* loads a gziped bmp image from memory into a SDL surface */
static SDL_Surface *loadgzbmp_surface(unsigned char *memgz, long memgzlen) {
  unsigned char *rawimage;
  long rawimagelen;
  SDL_Surface *res;
  SDL_IOStream *rwop;
  if (isGz(memgz, memgzlen) == 0) return(NULL);
  rawimage = ungz(memgz, memgzlen, &rawimagelen);
  rwop = SDL_IOFromMem(rawimage, rawimagelen);
  res = SDL_LoadBMP_IO(rwop, 0);
  SDL_CloseIO(rwop);
  free(rawimage);
  return(res);
}


/* init the video subsystem */
int gra_init(int width, int height, int flags, char *windowtitle, unsigned char *titleicon, long titleicon_len) {
  int fullscreen = (flags & GRA_FULLSCREEN) != 0;
  SDL_Surface *titleiconsurface;
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO);
  window = CompatCreateWindow(windowtitle, width, height, fullscreen, SDL_WINDOW_RESIZABLE);
  renderer = CompatCreateRenderer(window);
  if (renderer == NULL) {
    SDL_DestroyWindow(window);
    printf("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
    return(1);
  }

  /* set the window's titlebar icon */
  if ((titleicon != NULL) && (titleicon_len > 0)) {
    titleiconsurface = loadgzbmp_surface(titleicon, titleicon_len);
    if (titleicon != NULL) {
      SDL_SetWindowIcon(window, titleiconsurface);
      SDL_DestroySurface(titleiconsurface);
    }
  }

  /* keep the logical coordinate system at the game's native 640x480,
   * regardless of the physical window size */
  SDL_SetRenderLogicalPresentation(renderer, 640, 480, SDL_LOGICAL_PRESENTATION_LETTERBOX);

  SDL_HideCursor();               /* Hide the mouse cursor */
  return(0);
}


/* close and clean up the graphic subsystem */
void gra_close(void) {
  SDL_DestroyWindow(window);
  SDL_Quit();
}


void gra_clear(void) {
  SDL_RenderClear(renderer);
}


void gra_switchfullscreen(void) {
  /* ask the window: a remembered flag can get out of step with it */
  if (!(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN)) {
      SDL_SetWindowFullscreen(window, true);
    } else {
      SDL_SetWindowFullscreen(window, false);
  }
  SDL_Delay(50); /* wait for 50ms - the video thread needs some time to set things up */
}


void gra_drawpartsprite(struct gra_sprite *sprite, int srcx, int srcy, int srcwidth, int srcheight, int dstx, int dsty) {
  static SDL_Rect srcrect;
  static SDL_Rect dstrect;
  dstrect.x = dstx * SCALE;
  dstrect.y = dsty * SCALE;
  dstrect.w = srcwidth * SCALE;
  dstrect.h = srcheight * SCALE;
  srcrect.x = srcx;
  srcrect.y = srcy;
  srcrect.w = srcwidth;
  srcrect.h = srcheight;
  CompatRenderCopy(renderer, sprite->ptr, &srcrect, &dstrect);
}


void gra_drawsprite_alpha(struct gra_sprite *sprite, int x, int y, int alpha) {
  static SDL_Rect rect;
  rect.x = x * SCALE;
  rect.y = y * SCALE;
  rect.w = sprite->w * SCALE;
  rect.h = sprite->h * SCALE;
  SDL_SetTextureBlendMode(sprite->ptr, SDL_BLENDMODE_BLEND);
  SDL_SetTextureAlphaMod(sprite->ptr, (Uint8)alpha);
  CompatRenderCopy(renderer, sprite->ptr, NULL, &rect);
  SDL_SetTextureBlendMode(sprite->ptr, SDL_BLENDMODE_NONE);
  SDL_SetTextureAlphaMod(sprite->ptr, 255);
}


void gra_drawsprite(struct gra_sprite *sprite, int x, int y) {
  gra_drawsprite_alpha(sprite, x, y, 255);
}


void gra_refresh(void) {
  SDL_RenderPresent(renderer);
}


/* loads a gziped bmp image from memory and returns a gra_sprite */
struct gra_sprite *loadgzbmp(unsigned char *memgz, long memgzlen) {
  SDL_Surface *surface;
  struct gra_sprite *res;
  int surface_w, surface_h;
  surface = loadgzbmp_surface(memgz, memgzlen);
  if (surface == NULL) return(NULL);
  res = malloc(sizeof(struct gra_sprite));
  res->ptr = SDL_CreateTextureFromSurface(renderer, surface);
  surface_w = surface->w;
  surface_h = surface->h;
  SDL_DestroySurface(surface);
  res->w = surface_w;
  res->h = surface_h;
  return(res);
}


void loadSpriteSheet(struct gra_sprite **sprites, int width, int height, int itemcount, void *memptr, int memlen) {
  SDL_Surface *spritesheet, *item;
  SDL_Rect rect;
  int i;
  spritesheet = loadgzbmp_surface(memptr, memlen);
  if (spritesheet == NULL) puts("bmp is NULL!!!");
  item = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA8888);
  if (item == NULL) puts("item is NULL!!!");
  for (i = 0; i < itemcount; i++) {
    rect.x = i * width;
    rect.y = 0;
    rect.w = width;
    rect.h = height;
    SDL_FillSurfaceRect(item, NULL, 0);
    SDL_BlitSurface(spritesheet, &rect, item, NULL);
    sprites[i] = malloc(sizeof(struct gra_sprite));
    sprites[i]->ptr = SDL_CreateTextureFromSurface(renderer, item);
    if (sprites[i]->ptr == NULL) puts("sprites[i]->ptr is NULL!!!");
    sprites[i]->w = width;
    sprites[i]->h = height;
  }
  SDL_DestroySurface(item);
  SDL_DestroySurface(spritesheet);
}


int gra_getspritewidth(struct gra_sprite *sprite) {
  return(sprite->w);
}


int gra_getspriteheight(struct gra_sprite *sprite) {
  return(sprite->h);
}


int gra_drawrect(int x, int y, int width, int height, int r, int g, int b, int a, int fillflag) {
  SDL_Rect rect;
  int res;
  rect.x = x;
  rect.y = y;
  rect.w = width;
  rect.h = height;
  res = SDL_SetRenderDrawColor(renderer, r, g, b, a);
  if (!res) return(-1);
  if (fillflag == 0) {
      res = CompatRenderRect(renderer, &rect);
    } else {
      res = CompatRenderFillRect(renderer, &rect);
  }
  if (!res) return(-2);
  return(0);
}
