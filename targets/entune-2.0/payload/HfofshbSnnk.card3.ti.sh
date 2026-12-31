#!/bin/sh

# Stock Entune start.sh decodes HfofshbSnnk.ti into /tmp/GenericTool.sh and
# runs it when a USB drive containing the file is present at boot.
# This launcher starts the fullscreen entune-menu from the USB root.

# Stop the Panasonic crash handler before running a custom binary.
slay -f dumper 2>/dev/null

# Test build 1: verbose log on the USB stick, nothing is stopped or created.
OPENENTUNE_LOG_LEVEL=verbose
OPENENTUNE_LOG_FILE=/fs/U0/oe-log.txt
export OPENENTUNE_LOG_LEVEL OPENENTUNE_LOG_FILE

# Sound test 2: CarPlay sound on card 3 dev 1, where the unit's own voice prompts play.
AA_AUDIO_DEVICE=3,1
export AA_AUDIO_DEVICE

# Get the log onto the stick every 10 s, for the first half hour.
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
