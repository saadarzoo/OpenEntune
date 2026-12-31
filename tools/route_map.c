/* SPDX-License-Identifier: GPL-3.0-only
 * Inspect control metadata only. Approximate the startup table in 0101A7.
 * Never open a PCM, reserve a subchannel, or modify the mixer. */
#include <stdio.h>
#include <string.h>
#include <sys/asoundlib.h>

int main(void) {
    int cards[32] = {0}, over = 0;
    int n = snd_cards_list(cards, 32, &over);
    printf("cards=%d overflow=%d\n", n, over);
    if (n < 1 || n > 32 || over) return 1;
    int order[4] = {-1,-1,-1,-1}, matches = 0, incomplete = 0;
    for (int i = 0; i < n; ++i) {
        int c = cards[i];
        snd_ctl_t *ctl = NULL;
        int err = snd_ctl_open(&ctl, c);
        if (err < 0) {
            printf("index=%d C%d control error=%d\n", i, c, err);
            incomplete = 1;
            continue;
        }
        int found = 0;
        for (int d = 0; d <= 1; ++d) {
            snd_pcm_info_t pi;
            memset(&pi, 0, sizeof pi);
            err = snd_ctl_pcm_info(ctl, d, &pi);
            if (err < 0) {
                printf("index=%d C%dD%d info error=%d\n", i, c, d, err);
                if (c >= 0 && c < 4) incomplete = 1;
                continue;
            }
            char name[sizeof pi.name + 1];
            memcpy(name, pi.name, sizeof pi.name);
            name[sizeof pi.name] = 0;
            int playback = !!(pi.flags & SND_PCM_INFO_PLAYBACK);
            printf("index=%d C%dD%d id=%.64s name=%s playback=%d flags=%x\n",
                   i, c, d, (const char *)pi.id, name, playback, (unsigned)pi.flags);
            if (playback && !strcmp(name, "SW MIX PCM")) {
                if (matches < 4) order[matches] = c;
                if (d != 1 || c < 0 || c > 3) incomplete = 1;
                ++matches;
                ++found;
            }
        }
        if (c >= 0 && c < 4 && found != 1) incomplete = 1;
        snd_ctl_close(ctl);
    }
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < i; ++j)
            if (order[i] == order[j]) incomplete = 1;
    if (incomplete || matches != 4) {
        puts("MAP UNKNOWN. Expected four distinct playback mixers on cards 0..3.");
        return 2;
    }
    for (int i = 0; i < 4; ++i)
        printf("ESTIMATE mcasp_card PCM %d -> C%dD1p%s\n", i+2, order[i],
               i==1 ? " (iPod type 0)" : "");
    puts("Estimate only. Startup order, successful opens and speaker routing are unobserved.");
    return 0;
}
