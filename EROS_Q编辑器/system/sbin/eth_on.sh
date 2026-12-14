#!/bin/sh

INTERFACE=eth0

# stop already exist process
#killall udhcpc > /dev/null

ifconfig $INTERFACE up
#usleep 1300000
#udhcpc -b -i $INTERFACE -q //manage int system uevent

exit 0

