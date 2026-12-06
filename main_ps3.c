/*
 * HABABAM SINIFI ARCADE - PS3 katmani (PSL1GHT)
 * Oyun 640x360 yazilim tamponuna cizilir, buraya gelince ekrana
 * buyutulerek RSX framebuffer'ina kopyalanir. 720p'de tam 2x.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <malloc.h>

#include <ppu-types.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>
#include <io/pad.h>
#include <rsx/gcm_sys.h>
#include <rsx/rsx.h>

#include "game.h"

#define CB_SIZE        0x100000          /* 1 MB command buffer */
#define HOST_SIZE      (32 * 1024 * 1024)
#define GCM_LABEL_INDEX 255

static gcmContextData *context = NULL;
static videoState vstate;
static videoConfiguration vconfig;
static videoResolution vres;

static u32 display_width, display_height;
static u32 color_pitch, color_offset[2];
static u32 *color_buffer[2];
static u32 curr_fb = 0, first_fb = 1;
static volatile int running = 1;

static uint32_t game_fb[GW * GH];
static int *xmap = NULL;

/* ------------------------------------------------------------ RSX */
static void wait_rsx_idle(void)
{
    static u32 label_val = 1;
    rsxSetWriteBackendLabel(context, GCM_LABEL_INDEX, label_val);
    rsxFlushBuffer(context);
    while (*(vu32 *)gcmGetLabelAddress(GCM_LABEL_INDEX) != label_val)
        usleep(30);
    label_val++;
}

static void wait_flip(void)
{
    while (gcmGetFlipStatus() != 0)
        usleep(200);
    gcmResetFlipStatus();
}

static void flip(s32 buffer)
{
    if (!first_fb) wait_flip();
    else gcmResetFlipStatus();

    if (gcmSetFlip(context, buffer) == 0) {
        rsxFlushBuffer(context);
        gcmSetWaitFlip(context);
        first_fb = 0;
    }
}

static void init_screen(void)
{
    void *host_addr = memalign(1024 * 1024, HOST_SIZE);
    rsxInit(&context, CB_SIZE, HOST_SIZE, host_addr);

    videoGetState(0, 0, &vstate);

    /* 720p varsa onu tercih et (oyun 640x360 oldugu icin tam 2x olur) */
    u32 resolution = vstate.displayMode.resolution;
    if (videoGetResolutionAvailability(VIDEO_PRIMARY, VIDEO_RESOLUTION_720,
                                       VIDEO_ASPECT_AUTO, 0) == 1)
        resolution = VIDEO_RESOLUTION_720;

    videoGetResolution(resolution, &vres);

    memset(&vconfig, 0, sizeof(videoConfiguration));
    vconfig.resolution = resolution;
    vconfig.format = VIDEO_BUFFER_FORMAT_XRGB;
    vconfig.pitch = vres.width * sizeof(u32);
    vconfig.aspect = VIDEO_ASPECT_AUTO;

    wait_rsx_idle();
    videoConfigure(0, &vconfig, NULL, 0);
    videoGetState(0, 0, &vstate);

    gcmSetFlipMode(GCM_FLIP_VSYNC);

    display_width = vres.width;
    display_height = vres.height;
    color_pitch = display_width * sizeof(u32);

    for (int i = 0; i < 2; i++) {
        color_buffer[i] = (u32 *)rsxMemalign(64, display_height * color_pitch);
        rsxAddressToOffset(color_buffer[i], &color_offset[i]);
        gcmSetDisplayBuffer(i, color_offset[i], color_pitch,
                            display_width, display_height);
    }

    gcmResetFlipStatus();
    flip(1);
}

/* oyun tamponunu ekran tamponuna buyutup kopyala (en yakin komsu) */
static void blit(u32 *dst)
{
    for (u32 y = 0; y < display_height; y++) {
        const uint32_t *src = game_fb + ((y * GH) / display_height) * GW;
        u32 *row = dst + y * display_width;
        for (u32 x = 0; x < display_width; x++)
            row[x] = src[xmap[x]];
    }
}

/* ------------------------------------------------------------ sistem */
static void sysutil_cb(u64 status, u64 param, void *usrdata)
{
    (void)param; (void)usrdata;
    if (status == SYSUTIL_EXIT_GAME)   /* XMB'den "oyundan cik" */
        running = 0;
}

static void read_pad(Input *in)
{
    padInfo info;
    padData data;
    memset(in, 0, sizeof *in);

    ioPadGetInfo(&info);
    for (int i = 0; i < MAX_PADS; i++) {
        if (!info.status[i]) continue;
        ioPadGetData(i, &data);

        in->left    |= data.BTN_LEFT  || data.ANA_L_H < 64;
        in->right   |= data.BTN_RIGHT || data.ANA_L_H > 192;
        in->up      |= data.BTN_UP    || data.ANA_L_V < 64;
        in->down    |= data.BTN_DOWN  || data.ANA_L_V > 192;
        in->confirm |= data.BTN_CROSS;
        in->start   |= data.BTN_START;
    }
}

int main(int argc, char *argv[])
{
    (void)argc; (void)argv;

    init_screen();
    ioPadInit(7);
    sysUtilRegisterCallback(0, sysutil_cb, NULL);

    xmap = (int *)malloc(display_width * sizeof(int));
    for (u32 x = 0; x < display_width; x++)
        xmap[x] = (x * GW) / display_width;

    game_init();

    Input in;
    while (running) {
        sysUtilCheckCallback();
        read_pad(&in);

        game_update(&in);
        game_render(game_fb);

        wait_flip();
        blit(color_buffer[curr_fb]);
        flip(curr_fb);
        curr_fb ^= 1;
    }

    gcmSetWaitFlip(context);
    wait_rsx_idle();
    sysUtilUnregisterCallback(0);
    ioPadEnd();
    free(xmap);
    return 0;
}
