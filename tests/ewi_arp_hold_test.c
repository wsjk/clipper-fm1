/* SPDX-License-Identifier: GPL-3.0-only */
/* EWI on and the arp latched (ARP on, ARP 2 > HOLD ON), as an ENO M2 plays it (breath on CC 11, one note at a time,
 * each let go before the next): the notes fingered in one breath make the latched chord, the next breath's first note
 * starts a new one, and the latched arp sounds at full level with the breath at 0 (voice.c ewi_arp_hold). HOLD OFF,
 * or EWI OFF: as before (the breath at 0 is silence, a note with none down replaces the latched chord).
 * Exit status: the number of failed checks. */
#define main hostsim_main
#include <stddef.h>
#include "hostsim.c"
#undef main

static int fails;
static void ok(int c, const char *what)
{
    printf("ewi_arp: %-92s %s\n", what, c ? "ok" : "FAIL");
    fails += !c;
}

static void breath(uint32_t v) { part_ctl_cc(&trk[0], 11, v); }
static void finger(uint32_t n) { input_on(&trk[0], n, 100); }
static void lift(uint32_t n) { input_off(&trk[0], n); }

static int held_is(const uint8_t *n, uint32_t k)
{
    uint32_t i;
    if (trk[0].nheld != k)
        return 0;
    for (i = 0; i < k; i++)
        if (trk[0].held[i] != n[i])
            return 0;
    return 1;
}

static int64_t loud(void)                               /* the part's output over a few blocks, a note held */
{
    static int32_t o[CTL * 2];
    uint32_t b, i;
    int64_t s = 0;
    for (b = 0; b < 2000u; b++)                         /* (the last note's release, the delay and reverb tails) */
        mix_block(o, CTL);
    trk_note_on(&trk[0], 60, 100);
    for (b = 0; b < 16u; b++) {
        mix_block(o, CTL);
        for (i = 0; i < CTL * 2u; i++)
            s += o[i] < 0 ? -o[i] : o[i];
    }
    trk_note_off(&trk[0], 60);
    return s;
}

int main(void)
{
    static const uint8_t CEG[3] = {60, 64, 67}, D[1] = {62}, F[1] = {65};
    track_t *t = &trk[0];
    int64_t full, latched, silent;
    uint32_t i;
    host_tracks_init();
    for (i = 0; i < NPART; i++)
        host_preset(&trk[i], i ? 1u : 0u, 0);
    clipper_proj_neutral();
    trk[1].p[P_LYMODE] = LY_OFF;
    midi_breath = 1, midi_breath_cc = 2;                /* EWI VOL, the breath on CC 11 */
    t->p[P_AMODE] = 1, t->p[P_AHOLD] = 1;

    breath(90), finger(60), lift(60), finger(64), lift(64), finger(67), lift(67), breath(0);
    ok(held_is(CEG, 3), "one breath, C E G fingered one after another: all three latched");
    breath(80), finger(62);
    ok(held_is(D, 1), "the next breath's first note: a new chord (D)");
    lift(62), finger(65);
    ok(held_is((const uint8_t[]){62, 65}, 2), "and the notes fingered in it join it (D F)");
    lift(65), breath(0);

    breath(127), full = loud();
    breath(0), latched = loud();
    ok(full > 0 && latched > full * 9 / 10, "the breath at 0: the latched arp at full level");

    t->p[P_AHOLD] = 0, t->nheld = 0;
    breath(0), silent = loud();
    ok(silent < full / 100, "HOLD OFF: the breath at 0 is silence (as before)");

    t->p[P_AHOLD] = 1, midi_breath = 0, t->nheld = 0, t->arp_phys = 0;
    finger(60), lift(60), finger(65);
    ok(held_is(F, 1), "EWI OFF: a note with none down replaces the latched chord (as before)");
    lift(65);
    printf(fails ? "ewi_arp: %d FAILED\n" : "ewi_arp: all passed\n", fails);
    return fails;
}
