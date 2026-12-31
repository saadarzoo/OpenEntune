#!/bin/sh

# Sound test 3, for a unit with OpenEntune installed.  Is CarPlay's sound heard
# when the radio is already on its own iPod source?
# Stops the installed openentuned until this test starts it again, waits for
# the stock iPod setup of a phone, leaves the stock radio alone for 60 s, then
# starts the installed openentuned, which takes the phone over as usual.
# Nothing on the unit is written or deleted.  A restart ends the test.

D=/fs/sd0/p6/openentune/openentuned
L=/fs/U0/ipod-test.txt
W=60

echo "ipod test: start" >> $L
if test ! -x $D ;then
	echo "ipod test: OpenEntune is not installed: nothing done" >> $L
	exit 0
fi

slay -f openentuned >> $L 2>&1
i=0
while pidin arg | grep "[o]penentuned" > /dev/null ;do
	i=$((i + 1))
	if test "$i" -ge 10 ;then
		echo "ipod test: openentuned did not stop: test over" >> $L
		exit 0
	fi
	sleep 1
done
echo "ipod test: openentuned stopped, waiting for the iPhone" >> $L

i=0
while test "$i" -lt 600 ;do
	if ls /dev/snd | grep "^ipod-" > /dev/null ;then
		break
	fi
	sleep 1
	i=$((i + 1))
done
if test "$i" -ge 600 ;then
	echo "ipod test: no iPhone in 10 minutes" >> $L
else
	echo "ipod test: iPhone seen after $i s, $W s on the stock radio" >> $L
	sleep $W
fi

OPENENTUNE_LOG_LEVEL=verbose
OPENENTUNE_LOG_FILE=/fs/U0/oe-log.txt
export OPENENTUNE_LOG_LEVEL OPENENTUNE_LOG_FILE
echo "ipod test: before CarPlay" >> $L
mix_ctl -a 1:0 groups >> $L 2>&1
echo "ipod test: starting openentuned" >> $L
$D &

i=0
while test "$i" -lt 18 ;do
	sleep 10
	i=$((i + 1))
	echo "ipod test: $((i * 10)) s after the start" >> $L
	for p in io-media-generic openentuned ipod.exe ;do
		pidin -p $p fds 2>/dev/null | grep "/dev/snd/" >> $L
	done
	mix_ctl -a 1:0 groups >> $L 2>&1
done
echo "ipod test: end" >> $L
