#ifndef GAME_H
#define GAME_H

#include <stdint.h>

/* Oyunun ic cozunurlugu. PS3 katmani bunu ekrana buyutur (720p'de tam 2x). */
#define GW 640
#define GH 360

typedef struct {
    int left, right, up, down;   /* basili tutulan yonler */
    int confirm;                 /* X tusu */
    int start;                   /* START tusu */
} Input;

void game_init(void);
void game_update(const Input *in);   /* 60 Hz'de her karede bir kez */
void game_render(uint32_t *fb);      /* GW*GH, 0x00RRGGBB */

#endif
