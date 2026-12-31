#!/bin/sh

# Test launcher: the usual USB menu with a verbose log on the drive, plus
# snd-probe (tools/snd_probe.c), which beeps on every sound output in turn for
# 7 minutes.  Nothing is installed and nothing is written to the unit.

slay -f dumper 2>/dev/null

OPENENTUNE_LOG_LEVEL=verbose
OPENENTUNE_LOG_FILE=/fs/U0/oe-log.txt
export OPENENTUNE_LOG_LEVEL OPENENTUNE_LOG_FILE

(
	sleep 25
	for c in 0 1 2 3 ;do
		echo "== card $c groups"
		mix_ctl -a $c:0 groups
		echo "== card $c switches"
		mix_ctl -a $c:0 switches
	done > /fs/U0/snd-mixer.txt 2>&1
	sync
	if test -x /fs/U0/snd-probe ;then
		/fs/U0/snd-probe 420 /fs/U0/snd-probe.txt
	else
		echo "snd-probe is not on the drive" > /fs/U0/snd-probe.txt
	fi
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
