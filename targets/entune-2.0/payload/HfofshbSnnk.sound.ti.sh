#!/bin/sh

# Test launcher: the usual USB menu with a verbose log on the drive, plus one
# sound survey of 10 minutes.  Nothing is installed, nothing is written to the
# unit.  Into /fs/U0/snd/ go:
#   probe.txt     snd-probe (tools/snd_probe.c): beeps on every output in turn
#   mixer.txt     mix_ctl groups and switches of all 4 cards, every 6 s
#   procs-N.txt   pidin arg, every 30 s
#   slog-N.txt    sloginfo, every 30 s
#   libacua.so    the unit's own library (for its function names; not shared)
# The seconds in probe.txt and mixer.txt count from the same start.

slay -f dumper 2>/dev/null

OPENENTUNE_LOG_LEVEL=verbose
OPENENTUNE_LOG_FILE=/fs/U0/oe-log.txt
export OPENENTUNE_LOG_LEVEL OPENENTUNE_LOG_FILE

O=/fs/U0/snd
mkdir -p $O

(
	sleep 25
	ls -l /dev/snd > $O/devices.txt 2>&1
	test -f $O/libacua.so || cp /fs/sd0/libacua.so $O/libacua.so
	sync
	if test -x /fs/U0/snd-probe ;then
		/fs/U0/snd-probe 600 $O/probe.txt &
	else
		echo "snd-probe is not on the drive" > $O/probe.txt
	fi
	t=0
	n=0
	while test "$t" -lt 600 ;do
		echo "=== at $t s" >> $O/mixer.txt
		for c in 0 1 2 3 ;do
			echo "== card $c groups" >> $O/mixer.txt
			mix_ctl -a $c:0 groups >> $O/mixer.txt 2>&1
			echo "== card $c switches" >> $O/mixer.txt
			mix_ctl -a $c:0 switches >> $O/mixer.txt 2>&1
		done
		if test $((t % 30)) = 0 ;then
			n=$((n + 1))
			pidin arg > $O/procs-$n.txt 2>&1
			sloginfo > $O/slog-$n.txt 2>&1
			sync
		fi
		sleep 6
		t=$((t + 6))
	done
	echo "survey over" >> $O/mixer.txt
	sync
) &

# Get the logs onto the drive every 10 s, for the first half hour.
(
	i=0
	while test "$i" -lt 180 ;do
		sleep 10
		sync
		i=$((i + 1))
	done
) &

if test -x /fs/U0/entune-menu ;then
	/fs/U0/entune-menu > /tmp/entune-menu.log 2>&1
	echo "entune-menu exited with status $?" >> /tmp/entune-menu.log
else
	echo "entune-menu not found or not executable at /fs/U0/entune-menu" > /tmp/entune-menu.log
fi
