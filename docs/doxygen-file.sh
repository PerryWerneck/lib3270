#!/bin/sh
# Doxygen lists global functions only when the header itself has a @file
# comment. The public headers document each function and do not mark the
# file, so this marker is added as the header is read. It shares the first
# line so later warning locations still match the header.
printf '/** @file */ '
cat "$1"
