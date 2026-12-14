#!/bin/sh

killall    adbserver.sh &>/dev/null
killall    adbd    &>/dev/null
killall -9 adbd    &>/dev/null
