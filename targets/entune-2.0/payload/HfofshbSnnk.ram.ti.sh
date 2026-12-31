#!/bin/sh

# Test launcher: OpenEntune runs from memory, so the USB drive can be pulled
# and the iPhone gets the car's only USB port, without a hub.
# Nothing is installed and nothing is written to the unit's own storage.

slay -f dumper 2>/dev/null

U=/fs/U0
D=/tmp/oe
L=/tmp/oe-log.txt

mkdir -p $D
ok=1
for f in entune-menu openentuned cp-app touch_diag openentune.conf ;do
	test -f $U/$f || continue
	cp $U/$f $D/$f || ok=0
	chmod 755 $D/$f 2>/dev/null
done
for f in entune-menu openentuned cp-app ;do
	test -x $D/$f || ok=0
done
if test "$ok" = 1 ;then
	R=$D
	echo "[ram] running from $D, the USB drive may be pulled" >> $L
else
	R=$U
	echo "[ram] copying to $D failed, running from $U: leave the drive in" >> $L
fi

# This start's own number, so that no log of an earlier start is replaced.
n=1
while test -f $U/oe-log-$n.txt ;do n=$((n + 1)); done
echo "started" > $U/oe-log-$n.txt
sync

OPENENTUNE_LOG_LEVEL=verbose
OPENENTUNE_LOG_FILE=$L
export OPENENTUNE_LOG_LEVEL OPENENTUNE_LOG_FILE

# The log goes to the drive once it is plugged in again, or if it was never
# pulled within 3 minutes.
(
	i=0
	while test -f $U/HfofshbSnnk.ti -a "$i" -lt 90 ;do sleep 2; i=$((i + 1)); done
	while : ;do
		for M in /fs/U0 /fs/U1 ;do
			if test -f $M/HfofshbSnnk.ti ;then
				sleep 3
				cp $L $M/oe-log-$n.txt
				sloginfo > $M/oe-slog-$n.txt 2>&1
				sync
			fi
		done
		sleep 10
	done
) &

if test -x $R/entune-menu ;then
	$R/entune-menu > /tmp/entune-menu.log 2>&1
	echo "entune-menu exited with status $?" >> /tmp/entune-menu.log
else
	echo "entune-menu not found or not executable at $R" > /tmp/entune-menu.log
fi
