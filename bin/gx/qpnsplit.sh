#!/bin/sh
if [ -s 01bld/qpn/articles-with-periods.xml ]; then
    mkdir -p 01bld/qpn-x-celest 01bld/qpn-x-divine 01bld/qpn-x-ethnic \
	  01bld/qpn-x-lineag 01bld/qpn-x-months 01bld/qpn-x-object \
	  01bld/qpn-x-people 01bld/qpn-x-places 01bld/qpn-x-temple \
	  01bld/qpn-x-ynames 01bld/qpn-x-znames
    qpnsplitx 01bld/qpn/articles-with-periods.xml
fi
