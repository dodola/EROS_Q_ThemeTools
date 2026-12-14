#!/bin/sh

INTERFACE=eth0

# stop already exist process
killall udhcpc > /dev/null

ifconfig $INTERFACE down

exit 0

