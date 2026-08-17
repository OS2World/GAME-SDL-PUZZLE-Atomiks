/*
 * This file is part of the Atomiks project
 * Copyright (C) Mateusz Viste 2013, 2014, 2015
 *
 * Opens and provides a file descriptor to the application's configuration
 * file. Follows the XDG Base Directory Specification:
 *   $XDG_CONFIG_HOME/<appname>/config.dat
 * Falls back to $HOME/.config/<appname>/config.dat when XDG_CONFIG_HOME
 * is not set, and to ./<appname>/config.dat as a last resort.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <stdio.h>     /* FILE, snprintf, fopen */
#include <stdlib.h>    /* getenv, NULL         */
#include <string.h>    /* strlen               */
#include <sys/stat.h>  /* mkdir, stat          */

/* Create each directory component of path (like mkdir -p). */
static void mkdir_p(const char *path) {
  char tmp[4096];
  size_t i, len;
  len = strlen(path);
  if (len == 0 || len >= sizeof(tmp)) return;
  memcpy(tmp, path, len + 1);
  if (tmp[len - 1] == '/') tmp[--len] = '\0';
  for (i = 1; i <= len; i++) {
    if (tmp[i] == '/' || tmp[i] == '\0') {
      char save = tmp[i];
      tmp[i] = '\0';
      mkdir(tmp, 0755); /* ignore error: may already exist */
      tmp[i] = save;
    }
  }
}

/* mode is the fopen file mode (e.g. "rb"). appname is the short name of
 * the application (e.g. "Atomiks"). Returns an open FILE * or NULL. */
FILE *cfg_fopen(char *mode, char *appname) {
  const char *xdg_home, *home;
  char dirpath[4084];   /* 4096 - len("/config.dat") - 1 */
  char filepath[4096];

  if ((mode == NULL) || (appname == NULL)) return(NULL);

  xdg_home = getenv("XDG_CONFIG_HOME");
  if (xdg_home != NULL && xdg_home[0] != '\0') {
    snprintf(dirpath, sizeof(dirpath), "%s/%s", xdg_home, appname);
  } else {
    home = getenv("HOME");
    if (home != NULL && home[0] != '\0') {
      snprintf(dirpath, sizeof(dirpath), "%s/.config/%s", home, appname);
    } else {
      snprintf(dirpath, sizeof(dirpath), "./%s", appname);
    }
  }

  mkdir_p(dirpath);
  snprintf(filepath, sizeof(filepath), "%s/config.dat", dirpath);
  return(fopen(filepath, mode));
}
