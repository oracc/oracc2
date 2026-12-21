#!/bin/sh
(cd 02pub/cbd ; for a in */etm.dbi ; do echo `dirname $a`; done)
