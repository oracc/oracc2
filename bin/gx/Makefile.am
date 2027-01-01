include ../../oracc-am-rules.txt

bin_PROGRAMS=siglangx sigx sigglox glosigx gx qpnsplitx gxforms

bin_SCRIPTS=sigglo.sh gxcmp.sh gx-html.sh qpnsplit.sh

scriptdata_DATA=\
	gx-letter-lists.xsl	gx-toc-banner.xsl	gxh-split-html.xsl \
	gxh-articles-HTML.xsl	gxh-summaries-HTML-lib.xsl \
	gx-summaries.xsl	gxh-overview-HTML.xsl	gxh-summaries-HTML.xsl \
	gxh-cbd-OBF-HTML.xsl	gxh-toc-cbd.xsl 	gxh-chunk-html.xsl \
	gxh-forms-HTML.xsl	gxh-norms-HTML.xsl	gxh-morphs-HTML.xsl \
	gx-sig-map.xsl

gx_SOURCES=common.c gx.c o_glo.c o_jox.c o_jsn.c validate.c iterator.c o_ratts.c \
	gx_summaries.c prefbase.c
gx_LDADD = $(xLDADD)
gx_DEPENDENCIES = $(gx_LDADD) o_glo_fncs.c o_jox_fncs.c o_jsn_fncs.c validate_fncs.c

siglangx_SOURCES=siglangx.c qpnnames.c
siglangx_LDADD = $(xLDADD)
siglangx_DEPENDENCIES = $(siglangx_LDADD)

sigx_SOURCES=sigx.c
sigx_LDADD = $(xLDADD)
sigx_DEPENDENCIES = $(sigx_LDADD)

sigglox_SOURCES=sigglox.c
sigglox_LDADD = $(xLDADD)
sigglox_DEPENDENCIES = $(sigglox_LDADD)

glosigx_SOURCES=common.c glosigx.c cof_sigs.c psu_sigs.c lemm_sig.c \
	qpnnames.c prefbase.c
glosigx_LDADD = $(xLDADD)
glosigx_DEPENDENCIES = $(glosigx_LDADD)

qpnsplitx_SOURCES=qpnsplitx.c
qpnsplitx_LDADD = $(xLDADD)
qpnsplitx_DEPENDENCIES = $(qpnsplitx_LDADD)

gxforms_SOURCES=gxforms.c
gxforms_LDADD = $(xLDADD)
gxforms_DEPENDENCIES = $(gxforms_LDADD)
