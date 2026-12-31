/* snd-probe: which sound output of the unit reaches the speakers?
 * SPDX-License-Identifier: GPL-3.0-only
 *
 * Plays quiet beeps on every playback device, one after the other, again and
 * again: output 1 beeps once, output 2 twice, ... (card 0 dev 0 is output 1,
 * card 0 dev 1 output 2, card 1 dev 0 output 3, and so on).  Whoever listens
 * counts the beeps, with different audio sources selected on the unit.
 * Everything is logged.  Each output is tried in a child process with a time
 * limit, since a device without a clock never takes the samples.
 *
 *   snd-probe [seconds [logfile]]
 */
#include <errno.h>
#include <math.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/asoundlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define RATE 48000
#define CARDS 4
#define DEVS 2
#define LEVEL 4000 /* of 32767: about 12 % */

static FILE *g_log;
static time_t g_start;

static void say(const char *fmt, ...) {
    va_list ap;
    if (!g_log) return;
    fprintf(g_log, "%4ld ", (long)(time(0) - g_start));
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fputc('\n', g_log);
    fflush(g_log);
}

/* ms of an 880 Hz tone (level > 0) or of silence, stereo */
static int put(snd_pcm_t *pcm, int ms, int level) {
    static short b[RATE / 50 * 2]; /* 20 ms */
    const int frames = RATE / 50;
    int done, i;
    for (done = 0; done < ms; done += 20) {
        for (i = 0; i < frames; ++i) {
            const int at = done * (RATE / 1000) + i;
            const int total = ms * (RATE / 1000);
            double g = level;
            if (at < 480) g = g * at / 480;                 /* 10 ms fade in */
            if (total - at < 480) g = g * (total - at) / 480; /* and out */
            b[2 * i] = b[2 * i + 1] =
                (short)(level ? g * sin(2 * 3.14159265358979 * 880 * at / RATE) : 0);
        }
        if (snd_pcm_plugin_write(pcm, b, sizeof(b)) < 0) return -1;
    }
    return 0;
}

/* the child: beeps on one output; its exit code says how far it came */
static int beep(int card, int dev, int beeps) {
    snd_pcm_t *pcm = 0;
    snd_pcm_channel_info_t info;
    snd_pcm_channel_params_t params;
    snd_pcm_channel_setup_t setup;
    int r, i;
    r = snd_pcm_open(&pcm, card, dev, SND_PCM_OPEN_PLAYBACK);
    if (r < 0) {
        say("  card %d dev %d: open: %s", card, dev, snd_strerror(r));
        return 1;
    }
    snd_pcm_plugin_set_disable(pcm, PLUGIN_DISABLE_MMAP);
    memset(&info, 0, sizeof(info));
    info.channel = SND_PCM_CHANNEL_PLAYBACK;
    snd_pcm_plugin_info(pcm, &info);
    memset(&params, 0, sizeof(params));
    params.channel = SND_PCM_CHANNEL_PLAYBACK;
    params.mode = SND_PCM_MODE_BLOCK;
    params.start_mode = SND_PCM_START_FULL;
    params.stop_mode = SND_PCM_STOP_STOP;
    params.format.interleave = 1;
    params.format.format = SND_PCM_SFMT_S16_LE;
    params.format.rate = RATE;
    params.format.voices = 2;
    params.buf.block.frag_size = RATE / 50 * 4;
    if (info.min_fragment_size > 0 && params.buf.block.frag_size < info.min_fragment_size)
        params.buf.block.frag_size = info.min_fragment_size;
    if (info.max_fragment_size > 0 && params.buf.block.frag_size > info.max_fragment_size)
        params.buf.block.frag_size = info.max_fragment_size;
    params.buf.block.frags_min = 2;
    params.buf.block.frags_max = 4;
    snprintf(params.sw_mixer_subchn_name, sizeof(params.sw_mixer_subchn_name), "probe");
    r = snd_pcm_plugin_params(pcm, &params);
    if (r < 0) {
        say("  card %d dev %d: params: %s, why_failed %u", card, dev, snd_strerror(r),
            (unsigned)params.why_failed);
        return 2;
    }
    memset(&setup, 0, sizeof(setup));
    setup.channel = SND_PCM_CHANNEL_PLAYBACK;
    r = snd_pcm_plugin_setup(pcm, &setup);
    if (r >= 0) r = snd_pcm_plugin_prepare(pcm, SND_PCM_CHANNEL_PLAYBACK);
    if (r < 0) {
        say("  card %d dev %d: setup: %s", card, dev, snd_strerror(r));
        return 3;
    }
    say("  card %d dev %d: open, hardware %d Hz %d ch, fragment %d", card, dev,
        (int)setup.format.rate, (int)setup.format.voices, (int)setup.buf.block.frag_size);
    for (i = 0; i < beeps; ++i)
        if (put(pcm, 180, LEVEL) || put(pcm, 220, 0)) {
            say("  card %d dev %d: write: %s", card, dev, strerror(errno));
            return 4;
        }
    put(pcm, 300, 0);
    snd_pcm_plugin_flush(pcm, SND_PCM_CHANNEL_PLAYBACK);
    snd_pcm_close(pcm);
    return 0;
}

static void names(void) {
    int c, d;
    say("%d sound card(s)", snd_cards());
    for (c = 0; c < CARDS; ++c) {
        char n[96] = "?";
        snd_ctl_t *ctl = 0;
        if (snd_card_get_longname(c, n, sizeof(n)) < 0) continue;
        say("card %d: %s", c, n);
        if (snd_ctl_open(&ctl, c) < 0) continue;
        for (d = 0; d < DEVS; ++d) {
            snd_pcm_info_t pi;
            memset(&pi, 0, sizeof(pi));
            if (snd_ctl_pcm_info(ctl, d, &pi) >= 0)
                say("  dev %d: %.32s, output %d = %d beep(s)", d, pi.name, c * DEVS + d + 1,
                    c * DEVS + d + 1);
        }
        snd_ctl_close(ctl);
    }
}

int main(int argc, char **argv) {
    const long seconds = argc > 1 ? atol(argv[1]) : 420;
    int round = 0;
    g_start = time(0);
    g_log = argc > 2 ? fopen(argv[2], "a") : stdout;
    if (!g_log) g_log = stdout;
    say("snd-probe: beeps for %ld s", seconds);
    names();
    while (time(0) - g_start < seconds) {
        int k;
        say("round %d", ++round);
        for (k = 0; k < CARDS * DEVS; ++k) {
            int status = 0, waited = 0;
            const pid_t pid = fork();
            if (pid == 0) {
                alarm(12); /* a device that never takes the samples */
                _exit(beep(k / DEVS, k % DEVS, k + 1));
            }
            if (pid < 0) continue;
            while (waitpid(pid, &status, WNOHANG) == 0 && waited++ < 150) usleep(100000);
            if (waited >= 150) {
                kill(pid, SIGKILL);
                waitpid(pid, &status, 0);
            }
            if (WIFSIGNALED(status))
                say("  output %d (card %d dev %d): stuck, stopped (takes no samples)", k + 1,
                    k / DEVS, k % DEVS);
            else
                say("  output %d (card %d dev %d): %s", k + 1, k / DEVS, k % DEVS,
                    WEXITSTATUS(status) ? "not played" : "played");
            usleep(1200000);
        }
        if (g_log != stdout) fsync(fileno(g_log));
        sleep(3);
    }
    say("snd-probe: over after %d round(s)", round);
    return 0;
}
