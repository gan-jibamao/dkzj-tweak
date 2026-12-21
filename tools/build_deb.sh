#!/bin/sh
set -e
cd /var/minis/shared/dkzj
VER=$(grep '^Version:' pkg/DEBIAN/control | awk '{print $2}')
rm -f dist/com.minis.dkzj_${VER}_iphoneos-arm64e.deb
dpkg-deb --root-owner-group -Zgzip -b pkg dist/com.minis.dkzj_${VER}_iphoneos-arm64e.deb
ls -la dist/
