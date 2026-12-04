#!/bin/sh
# /****************************************************************************
# Aaru Data Preservation Suite
# -----------------------------------------------------------------------------
#
#     Author(s)      : Natalia Portillo
#
# --[ License ] ---------------------------------------------------------------
#      This program is free software: you can redistribute it and/or modify
#      it under the terms of the GNU General Public License as
#      published by the Free Software Foundation, either version 3 of the
#      License, or (at your option) any later version.
#
#      This program is distributed in the hope that it will be useful,
#      but WITHOUT ANY WARRANTY; without even the implied warranty of
#      MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
#      GNU General Public License for more details.
#
#      You should have received a copy of the GNU General Public License
#      along with this program.  If not, see <http://www.gnu.org/licenses/>.
#
# -----------------------------------------------------------------------------
# Copyright (C) 2011-2026 Natalia Portillo
# *****************************************************************************/

# Builds fssetter for 26-bit Acorn RISC OS 3.1 and later.
# Creates the Docker image with the cross compiler the first time (or when --rebuild is given), then runs make
# inside it. Other arguments are passed to make, e.g. "./build.sh clean".

set -e

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../../.." && pwd)
IMAGE=${IMAGE:-aaru-fstester-riscos26}

if [ "$1" = "--rebuild" ]; then
  REBUILD=1
  shift
fi

if [ -n "$REBUILD" ] || ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
  echo "Building Docker image $IMAGE, this takes a few minutes..."
  docker build -t "$IMAGE" "$HERE"
fi

docker run --rm -u "$(id -u):$(id -g)" -v "$ROOT:/work" -w /work/projects/make/riscos "$IMAGE" make "$@"
