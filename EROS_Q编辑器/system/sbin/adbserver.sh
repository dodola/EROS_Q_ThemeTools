#!/bin/sh

killall    adbd    &>/dev/null
killall -9 adbd    &>/dev/null

while [ 1 ]
do
    /sbin/adbd
    sleep 1
done

