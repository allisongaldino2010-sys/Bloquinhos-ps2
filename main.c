#include <kernel.h>
#include <stdio.h>
#include <math.h>
#include <graph.h>
#include <draw.h>
#include <dma.h>
#include <packet.h>
#include <gs_psm.h>
#include <gs_gp.h>
#include <draw_types.h>
#include <loadfile.h>
#include <sifrpc.h>
#include <iopcontrol.h>
#include <sbv_patches.h>
#include <libpad.h>

#define LARGURA 640
#define ALTURA 448
#define TAM 8

static framebuffer_t fb;
static zbuffer_t zb;
static char padbuf[256] __attribute__((aligned(64)));

static float angulo = 0.0f;
static float zoom = 40.0f;

static void init_gs(void)
{
    fb.width = LARGURA;
    fb.height = ALTURA;
    fb.mask = 0;
    fb.psm = GS_PSM_32;
    fb.address = graph_vram_allocate(fb.width, fb.height, fb.psm, GRAPH_ALIGN_PAGE);

    zb.enable = 0;
    zb.mask = 0;
    zb.method = ZTEST_METHOD_ALLPASS;
    zb.zsm = GS_ZBUF_32;
    zb.address = graph_vram_allocate(fb.width, fb.height, zb.zsm, GRAPH_ALIGN_PAGE);

    graph_initialize(fb.address, fb.width, fb.height, fb.psm, 0, 0);
}

static void init_pad(void)
{
    SifInitRpc(0);
    SifLoadModule("rom0:SIO2MAN", 0, NULL);
    SifLoadModule("rom0:PADMAN", 0, NULL);
    padInit(0);
    padPortOpen(0, 0, padbuf);
}

static qword_t *quadrado(qword_t *q, int x, int y, int w, int h, int r, int g, int b)
{
    PACK_GIFTAG(q, GIF_SET_TAG(1, 0, 0, 0, GIF_FLG_PACKED, 1), GIF_REG_AD);
    q++;
    PACK_GIFTAG(q, GS_SET_PRIM(PRIM_SPRITE, 0, 0, 0, 0, 0, 0, 0, 0), GS_REG_PRIM);
    q++;

    PACK_GIFTAG(q, GIF_SET_TAG(1, 1, 0, 0, GIF_FLG_PACKED, 2), (GIF_REG_RGBAQ) | (GIF_REG_XYZ2 << 4));
    q++;
    q->dw[0] = (u64)(r | (g << 8) | (b << 16) | ((u64)0x80 << 24));
    q->dw[1] = 0;
    q++;
    q->dw[0] = (u64)((x << 4) | ((u64)(y << 4) << 16));
    q->dw[1] = 0;
    q++;
    q->dw[0] = (u64)(((x + w) << 4) | ((u64)((y + h) << 4) << 16));
    q->dw[1] = 0;
    q++;

    return q;
}

static void desenhar(void)
{
    packet_t *packet = packet_init(2000, PACKET_NORMAL);
    qword_t *q = packet->data;
    qword_t *base = q;

    q = draw_setup_environment(q, 0, &fb, &zb);
    q = draw_clear(q, 0, 0, 0, fb.width, fb.height, 100, 180, 255);

    float c = cosf(angulo);
    float s = sinf(angulo);

    for (int gx = -TAM; gx < TAM; gx++)
    {
        for (int gz = -TAM; gz < TAM; gz++)
        {
            float rx = gx * c - gz * s;
            float rz = gx * s + gz * c;

            float prof = 1.0f / (1.0f + (rz + TAM) * 0.05f);
            int tam = (int)(zoom * prof);
            int px = (LARGURA / 2) + (int)(rx * zoom * prof);
            int py = (ALTURA / 2) + (int)((rz + TAM * 0.5f) * zoom * 0.5f * prof);

            int claro = ((gx + gz) & 1) ? 90 : 130;
            int verde = 150 + ((gx + TAM) * 5) % 80;

            if (tam > 1)
            {
                q = quadrado(q, px, py, tam, tam, claro, verde, 60);
            }
        }
    }

    q = draw_finish(q);

    dma_channel_send_normal(DMA_CHANNEL_GIF, base, q - base, 0, 0);
    dma_wait_fast();
    packet_free(packet);
}

static void ler_controle(void)
{
    struct padButtonStatus botoes;

    if (padGetState(0, 0) != PAD_STATE_STABLE)
    {
        return;
    }

    if (padRead(0, 0, &botoes) == 0)
    {
        return;
    }

    u32 pressionado = 0xffff ^ botoes.btns;

    if (pressionado & PAD_LEFT)
    {
        angulo -= 0.03f;
    }
    if (pressionado & PAD_RIGHT)
    {
        angulo += 0.03f;
    }
    if (pressionado & PAD_UP)
    {
        zoom += 0.6f;
    }
    if (pressionado & PAD_DOWN)
    {
        zoom -= 0.6f;
    }

    if (zoom < 15.0f)
    {
        zoom = 15.0f;
    }
    if (zoom > 80.0f)
    {
        zoom = 80.0f;
    }
}

int main(void)
{
    dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
    dma_channel_fast_waits(DMA_CHANNEL_GIF);

    init_gs();
    init_pad();

    while (1)
    {
        ler_controle();
        desenhar();
        draw_wait_finish();
        graph_wait_vsync();
    }

    SleepThread();
    return 0;
}
