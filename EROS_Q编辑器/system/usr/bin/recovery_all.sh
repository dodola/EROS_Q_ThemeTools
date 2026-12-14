#!/bin/sh

#clear the bluetooth
rm -rf /var/lib/bluetooth
rm -rf /var/lib/dbus
rm -rf /usr/var

#clear data vol
rm -rf /data/*
