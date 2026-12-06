#!/bin/sh
set -eu
umask 027
mosquitto_passwd -b -c /auth/passwords publisher "$MQTT_PASSWORD"
mosquitto_passwd -b /auth/passwords "$DEVICE_ID" "$DEVICE_PASSWORD"
printf 'user publisher\ntopic write p5/%s/schedule\n\nuser %s\ntopic read p5/%s/schedule\n' "$DEVICE_ID" "$DEVICE_ID" "$DEVICE_ID" > /auth/acl
chown -R 1883:1883 /auth
chmod 755 /auth
chmod 640 /auth/passwords /auth/acl
