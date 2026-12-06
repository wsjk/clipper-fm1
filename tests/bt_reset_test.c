/* SPDX-License-Identifier: GPL-3.0-only */
/* GLO > BT (bt_midi.c): the link ends (BT OFF, the device gone) -> a reset all controllers (CC 121) on each channel the
 * device sent on, through the MIDI ring. An ENO M2 on EWI VOL whose last breath was 0 left the part's volume at 0: the
 * FM-1's keys played silent until a power-off. A stand-in BX (state READY / OFF) drives bt_main and bt_poll.
 * tests/bt_host/fm1_power.h stands in for the radio's supplies. Exit status: the number of failed checks. */
#define main hostsim_main
#include <stddef.h>
#include "hostsim.c"
#undef main
static uint8_t bt_mode;
static const int flash_ok = 0;                          /* (BX's header is never read: bt_api set below) */
static uint32_t st_crc32(const void *p, uint32_t n) { (void)p, (void)n; return 0; }
static int st_read(uint32_t off, void *dst, uint32_t n) { (void)off, (void)dst, (void)n; return 0; }
static void fm1_guard_pc_to(uint32_t a) { (void)a; }
static void fm1_guard_unlock_top(void) {}
static void fm1_guard_lock_top(void) {}
#include "bt_midi.c"

static uint32_t fake_state = BX_S_READY;
static uint32_t f_state(void) { return fake_state; }
static void f_main(void) {}
static void f_poll(void) {}
static int f_kept(uint8_t *k) { (void)k; return 0; }

static int fails;
static void ok(int c, const char *what)
{
    printf("bt_reset: %-90s %s\n", what, c ? "ok" : "FAIL");
    fails += !c;
}

int main(void)
{
    static bx_api_t fake;
    uint32_t i, n121 = 0;
    host_tracks_init();
    for (i = 0; i < NPART; i++)
        host_preset(&trk[i], i ? 1u : 0u, 0);
    clipper_proj_neutral();
    fake.main = f_main, fake.poll = f_poll, fake.state = f_state, fake.kept = f_kept;
    bt_api = &fake, bt_checked = 1, bt_started = 1, bt_mode = BX_ON;
    midi_breath = 1, midi_breath_cc = 2;               /* EWI VOL on CC 11, as the ENO M2 */

    bt_main();                                          /* (READY) */
    bt_midi_in(0x09u | 0x90u << 8 | 60u << 16 | 120u << 24);
    bt_midi_in(0x0Bu | 0xB0u << 8 | 11u << 16);         /* the last breath: 0 */
    bt_midi_in(0x08u | 0x80u << 8 | 60u << 16);
    ok(mi_w - mi_r == 3u, "the device's messages go into the ring");
    mi_r = mi_w;                                        /* (as read) */
    part_ctl_cc(&trk[0], 11, 0);
    ok(part_ctl[0].exoff == 127u, "the breath at 0: the part silent (the keys too)");

    bt_poll();
    ok(mi_w == mi_r, "READY: nothing more sent");
    bt_mode = BX_OFF;                                   /* GLO > BT OFF: the link ends */
    bt_main();
    bt_poll();
    for (i = mi_r; i != mi_w; i++)
        n121 += (midi_in_q[i % MQ] & 0xFFFFFF00u) == (0xB0u << 8 | 121u << 16);
    ok(n121 == 1u && mi_w - mi_r == 1u, "BT OFF: one CC 121, on the channel the device used (1)");
    part_ctl_cc(&trk[0], 121, 0);                       /* (what the ring's CC 121 does) */
    ok(part_ctl[0].exoff == 0u, "and the CC 121 gives the part its volume back (the keys sound)");
    mi_r = mi_w;
    bt_main();
    bt_poll();
    ok(mi_w == mi_r, "once only");

    bt_mode = BX_ON, fake_state = BX_S_READY;
    bt_main();
    bt_midi_in(0x0Bu | 0xB2u << 8 | 11u << 16);         /* channel 3 */
    mi_r = mi_w;
    fake_state = BX_S_SCAN;                             /* the device switched off: the link lost */
    bt_main();
    bt_poll();
    ok(mi_w - mi_r == 1u && midi_in_q[mi_r % MQ] == (0x0Bu | 0xB2u << 8 | 121u << 16),
       "the link lost (the device off, BT still ON): the CC 121 too, on its channel (3)");
    printf(fails ? "bt_reset: %d FAILED\n" : "bt_reset: all passed\n", fails);
    return fails;
}
