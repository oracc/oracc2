#!/bin/sh
if [ -s 01bld/qpn/articles-with-periods.xml ]; then
    q="01bld/qpn-x-celest 01bld/qpn-x-divine 01bld/qpn-x-ethnic
	  01bld/qpn-x-lineag 01bld/qpn-x-months 01bld/qpn-x-object
	  01bld/qpn-x-people 01bld/qpn-x-places 01bld/qpn-x-temple
	  01bld/qpn-x-waters 01bld/qpn-x-ynames 01bld/qpn-x-znames"
    mkdir -p $q
    qpnsplitx 01bld/qpn/articles-with-periods.xml
    for q in $q ; do
	[ -s $q/articles-with-periods.xml ] || rmdir $q
    done
fi
