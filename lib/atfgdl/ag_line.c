#include <oraccsys.h>
#include <lng.h>
#include <atf.h>
#include <atf_bld.h>
#include <atf_line.h>
#include <atf_symbolattr.h>
#include <otf-defs.h>
#include <gdllib.h>
#include "ag.h"

int already_lemmed = 0;
unsigned char *curr_line_tok;
Hash *ag_hpool = NULL;

void
ag_gdl_handoff(Mloc *mp, Node *lnode)
{
  if (text_lang)
    line_lang = text_lang;
  else
    line_lang = global_lang;
  gdl_set_lang(lnode->mloc, line_lang->fulltag, line_lang);
  gdl_set_ids(clid, 1);

  wd_list = list_create(LIST_SINGLE);
  gdllineno = aglineno;
  gdl_new_word(abt);
}

void
ag_line_o_mts(Mloc l, const char *tok)
{
  already_lemmed = bil_offset = exemplar_offset = gdl_cell_count = 0;
  atf_line_lg(&l);
  atf_line_node(LINE_MTS);
  atf_line_host();
  atf_line_id();
  atf_line_label();
  ag_gdl_handoff(lnode->mloc, lnode);
}

void
ag_line_o_bil(Mloc l)
{
  atf_lg_guard();
  atf_line_node(LINE_BIL);
  atf_line_host();
  already_lemmed = 0;
  note_initialize_line();
  atf_xprop(lnode,"type", "bil");
  ag_gdl_handoff(lnode->mloc, lnode);
}

void
ag_line_o_var(Mloc l, const char *tok)
{
  atf_lg_guard();
  struct node *lnode = atf_push("v", &l);
  lnode->mloc = mloc_mloc(&l);
  line_register(l, LINE_EXX, lnode);
  atf_line_host();
  already_lemmed = 0;
  note_initialize_line();  
  atf_xprop(lnode,"type", "var");

  /* FIXME: stabilize this so that the same siglum maps
     to the same exemplar_offset within each text and 
     output a map of the siglum::exemplar_offset pairs */
  ++exemplar_offset;
  
  /* appendAttr(lnode,attr(a_type,ucc("var"))); */

  v_register(line_id_buf);
  
  (void)sprintf(line_id_buf+strlen(line_id_buf),(const char *)"v%d", exemplar_offset);
  /*set_tr_id(line_id_buf);*/
  atf_xprop(lnode, "xml:id", (clid = (ccp)pool_copy((uccp)line_id_buf, atfmp->pool)));
  char *tmp = line_id_buf + strlen(line_id_buf);
  while (tmp[-1] != 'v')
    --tmp;
  tmp[-1] = '\0';

  char *entry = strdup(tok);
  char *s = entry, *n, *n_vbar;
  while (*s && !isspace(*s))
    ++s;

  n = s-1; /* now n points at final ':' */
  *n = '\0';
  n = entry;
  if ((n_vbar = strchr((char*)n,','))) /* used to be | but now , */
    *n_vbar++ = '\0';
  atf_xprop(lnode,"varnum",(ccp)pool_copy((uccp)entry, atfmp->pool));

  if (atfp->edoc == EDOC_SCORE)
    {
      struct symbolattr *sa = NULL;
      sa = symbolattr_get(textid, (const char*)n);

      if (sa)
	{
	  const char *hlid = NULL;
	  if (n_vbar)
	    {
	      hlid = label_to_id(sa->qualified_id, (const char *)n_vbar);
	      if (hlid)
		{
		  char *tmp = compute_fragid(sa->qualified_id, hlid);
		  atf_xprop(lnode,"hlid",(ccp)pool_copy((uccp)hlid, atfmp->pool));
		  if (tmp)
		    atf_xprop(lnode,"fragid",(ccp)pool_copy((uccp)tmp, atfmp->pool));
		}
	    }
	  atf_xprop(lnode,"n",sa->pname);
	  atf_xprop(lnode,"p",sa->qualified_id);
	}
    }
  char lab[strlen((ccp)curr_line_label)+strlen(n)+4];
  sprintf((char*)lab, "%s [%s]", curr_line_label, n);
  atf_xprop(lnode,"label",(ccp)pool_copy((uccp)lab, atfmp->pool));
  if (n_vbar)
    atf_xprop(lnode,"ex_label",(ccp)map_uscore((uccp)n_vbar));

  ag_gdl_handoff(lnode->mloc, lnode);
}

#define ag_common_c() \
  Node *w;	      \
  nonw_found = 0;						\
  for (w = list_first(wd_list); w; w = list_next(wd_list))	\
    gdl_word_attr(w);						\
  if (nonw_found)						\
    wd_list = gdl_rem_nonw(wd_list);				\
  curr_line->wl = gdl_get_word_list();				\
  if (gdl_cell_count > atf_cell_count)				\
    atf_cell_count = gdl_cell_count;				\
  ag_gdl_lex_closers()

void
ag_line_c_mts(Mloc l)
{
  Node *w;
  nonw_found = 0;

  for (w = list_first(wd_list); w; w = list_next(wd_list))
    gdl_word_attr(w);

  if (nonw_found)
    wd_list = gdl_rem_nonw(wd_list);

  curr_line->wl = gdl_get_word_list();
  /* gdl_cell_count is the number of times gdl_cell was
     called, i.e., one less than the number of columns */
  if (gdl_cell_count > atf_cell_count)
    atf_cell_count = gdl_cell_count;
  /* possibly some gdl break/state wrapup? */
}

void
ag_line_c_bil(Mloc l)
{
  ag_common_c();
}

void
ag_line_c_var(Mloc l)
{
  ag_common_c();
}

void
ag_line_o_nts(Mloc l)
{
}

void
ag_line_o_gus(Mloc l)
{
}

void
ag_line_o_lgs(Mloc l)
{
}

void
ag_line_c_nts(Mloc l)
{
}

void
ag_line_c_gus(Mloc l)
{
}

void
ag_line_c_lgs(Mloc l)
{
}

