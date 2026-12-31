#!/bin/sh

# Sound test 4, for a unit with OpenEntune installed.  In one run:
#   - the unit's sound devices (route-map; opens none of them)
#   - 60 s of the iPhone on the stock radio's own iPod source
#   - then CarPlay from the test programs on the drive (test4/openentuned and
#     test4/cp-app): media at 44.1 kHz on a channel of its own, card 1 dev 1
# The installed openentuned is stopped once its 3-minute boot housekeeping is
# over.  Nothing on the unit is written or deleted.  A restart ends the test.

P=/fs/sd0/p6/openentune/openentuned
T=/fs/U0/test4
L=/fs/U0/test4-log.txt

observe() {
	for p in io-media-generic Sound.exe ipod.exe openentuned ;do
		pidin -p $p fds 2>/dev/null | grep "/dev/snd/" | awk -v p=$p '{for (k = 1; k <= NF; k++) if ($k ~ /snd/) print "  " p, $k}' >> $L
	done
	for c in 1 3 ;do
		echo "  mixer card $c:" >> $L
		mix_ctl -a $c:0 groups -d 2>&1 | awk 'NR <= 40 {print "    " substr($0, 1, 160)}' >> $L
	done
}

echo "test4: start" >> $L
for f in $P $T/openentuned $T/cp-app ;do
	if test ! -x $f ;then
		echo "test4: $f is not there: nothing done" >> $L
		exit 0
	fi
done
if test -x $T/route-map ;then
	$T/route-map >> $L 2>&1
fi

sleep 210
slay -f openentuned >> $L 2>&1
i=0
while pidin arg | grep "[o]penentuned" > /dev/null ;do
	i=$((i + 1))
	if test "$i" -ge 10 ;then
		echo "test4: openentuned did not stop: test over" >> $L
		exit 0
	fi
	sleep 1
done
echo "test4: openentuned stopped, waiting for the iPhone" >> $L

i=0
while test "$i" -lt 600 ;do
	if ls /dev/snd | grep "^ipod-" > /dev/null ;then
		break
	fi
	sleep 1
	i=$((i + 1))
done
if test "$i" -ge 600 ;then
	echo "test4: no iPhone in 10 minutes" >> $L
else
	echo "test4: iPhone seen after $i s, now on the stock radio" >> $L
	i=0
	while test "$i" -lt 6 ;do
		sleep 10
		i=$((i + 1))
		echo "test4: stock radio, $((i * 10)) s" >> $L
		observe
	done
fi

OPENENTUNE_LOG_LEVEL=verbose
OPENENTUNE_LOG_FILE=/fs/U0/oe-log.txt
OPENENTUNE_CP_APP=$T/cp-app
AA_AUDIO_DEVICE=1,1
OE_TACOMA_MEDIA=1
export OPENENTUNE_LOG_LEVEL OPENENTUNE_LOG_FILE OPENENTUNE_CP_APP
export AA_AUDIO_DEVICE OE_TACOMA_MEDIA
echo "test4: starting the test programs" >> $L
$T/openentuned &
sleep 5
if pidin arg | grep "[t]est4/openentuned" > /dev/null ;then
	echo "test4: test openentuned is running" >> $L
else
	echo "test4: test openentuned did not stay up: starting the installed one" >> $L
	unset OPENENTUNE_CP_APP
	$P &
fi

i=0
while test "$i" -lt 18 ;do
	sleep 10
	i=$((i + 1))
	echo "test4: CarPlay, $((i * 10)) s" >> $L
	observe
done
echo "test4: end" >> $L
