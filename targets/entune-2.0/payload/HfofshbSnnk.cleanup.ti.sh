#!/bin/sh

# One-time launcher for a unit whose stock update left /fs/sd0/VUPDATA_RESUME.BIN
# behind while its two boot slots differ, so that the menu's own clean-up (which
# wants identical slots) is never offered.  Copies the file to the USB drive,
# and deletes it from the unit only if the copy has the same size and the stock
# updater's installer is not running.  Then starts the usual USB menu.
# Changes nothing else on the unit.  Log: cleanup-log.txt on the drive.

slay -f dumper 2>/dev/null

F=/fs/sd0/VUPDATA_RESUME.BIN
B=/fs/U0/VUPDATA_RESUME.BIN.bak
L=/fs/U0/cleanup-log.txt

echo "cleanup: start" >> $L
df -k / >> $L 2>&1
ls -l /fs/sd0/VUPDATA_RESUME.BIN >> $L 2>&1

if test -f /fs/sd0/VUPDATA_RESUME.BIN ;then
	if pidin arg | grep "[V]upInstall" > /dev/null ;then
		echo "cleanup: the stock updater's installer is running: nothing deleted" >> $L
	else
		cp $F $B >> $L 2>&1
		s1=`ls -l $F | awk '{print $5}'`
		s2=`ls -l $B | awk '{print $5}'`
		echo "cleanup: on the unit $s1 bytes, copy on the drive $s2 bytes" >> $L
		if test -n "$s1" -a "$s1" = "$s2" ;then
			rm /fs/sd0/VUPDATA_RESUME.BIN >> $L 2>&1
			if test -f /fs/sd0/VUPDATA_RESUME.BIN ;then
				echo "cleanup: FAILED, the file could not be deleted" >> $L
			else
				echo "cleanup: DONE, the file is deleted" >> $L
			fi
		else
			echo "cleanup: the copy is not complete: nothing deleted" >> $L
		fi
	fi
else
	echo "cleanup: the file is not there (deleted before?)" >> $L
fi
df -k / >> $L 2>&1
echo "cleanup: end" >> $L

OPENENTUNE_LOG_LEVEL=verbose
OPENENTUNE_LOG_FILE=/fs/U0/oe-log.txt
export OPENENTUNE_LOG_LEVEL OPENENTUNE_LOG_FILE

if test -x /fs/U0/entune-menu ;then
	/fs/U0/entune-menu > /tmp/entune-menu.log 2>&1
	echo "entune-menu exited with status $?" >> /tmp/entune-menu.log
else
	echo "entune-menu not found or not executable at /fs/U0/entune-menu" > /tmp/entune-menu.log
fi
