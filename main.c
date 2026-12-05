#include <kernel.h>
#include <stdio.h>
#include <graph.h>
#include <draw.h>
#include <dma.h>
#include <packet.h>
#include <gs_psm.h>
#include <gs_gp.h>
#include <draw_types.h>

static framebuffer_t fb;
static zbuffer_t zb;

static void init_gs(void)
{
    fb.width = 640;
    fb.height = 448;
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

static void limpar_tela(void)
{
    packet_t *packet = packet_init(50, PACKET_NORMAL);
    qword_t *q = packet->data;
    qword_t *base = q;

    q = draw_setup_environment(q, 0, &fb, &zb);
    q = draw_clear(q, 0, 0, 0, fb.width, fb.height, 100, 180, 255);
    q = draw_finish(q);

    dma_channel_send_normal(DMA_CHANNEL_GIF, base, q - base, 0, 0);
    dma_wait_fast();
    packet_free(packet);
}

int main(void)
{
    dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
    dma_channel_fast_waits(DMA_CHANNEL_GIF);

    init_gs();

    while (1)
    {
        limpar_tela();
        draw_wait_finish();
        graph_wait_vsync();
    }

    SleepThread();
    return 0;
}
