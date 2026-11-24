#include <oraccsys.h>
#include <gdllib.h>
#include <lng.h>
#include "atf.h"
#include "atf_bld.h"
#include "atf_line.h"
#include "otf-defs.h"
#include "symbolattr.h"
#include "etcsl.h"

int atf_cell_count = 0;
#if 0
int already_lemmed = 0;
int line_trace = 0;
#endif
int suppress_lem = 0;

int lnum_labels;

Hash *vreg;

#if 1
struct lang_context *line_lang = NULL;
#else
struct lang_context *curr_lang_ctxt;
struct lang_context *text_lang;
#endif

void
atf_set_line_id(Mloc *mp)
{
  extern char line_id_buf[MAX_LINE_ID_BUF+1];
  extern char *line_id_insertp;
  size_t nl = MAX_LINE_ID_BUF - strlen(line_id_buf);
  size_t nr = snprintf(line_id_insertp, nl, "%d", ++line_id);
  if (nr >= nl)
    mesg_verr(mp,
	      "line_id beginning `%s' is too long (> %d)\n",
	      line_id_buf, MAX_LINE_ID_BUF);
}

void
atf_group_wrapup(void)
{
  if (atfmp->llines)
    {
      if (list_len(atfmp->llines))
	{
	  Group *gp = memo_new(atfmp->mgroups);
	  gp->utype = N_U_GROUP;
	  gp->lines = (Line**)list2array_c(atfmp->llines, &gp->nlines);
	  memo_list(gp->lines);
	  gp->parent = abt->curr->user;

	  /* this is just the lines that contribute to an <lg>, excludes #note: */
	  gp->line_lines = line_lines;

	  Node *np = node_ancestor_or_self(abt->curr, "lg");
	  np->user = gp;
	  np->utype = N_U_GROUP;
	  tree_curr(np->rent);
	}
      else
	{
	  Node *np = node_ancestor_or_self(abt->curr, "lg");
	  if (np)
	    {
	      Node *rent = np->rent;
	      kids_rem_last(abt);
	      tree_curr(rent);
	    }
	}
      /*list_free(atfmp->llines, NULL);*/
      atfmp->llines = NULL;
      line_lines = 0;
    }
  if (curr_lem_host)
    {
      atf_free_wd_list();
      curr_lem_host = NULL;
    }
}

/* Start a new line group; if we are already in a group, wrap the
 * current group up first.
 *
 * This is different from ox's lg because this lg here is an internal
 * wrapper around all line groups which is unwrapped on output unless
 * it is needed because of bilinguals etc.
 *
 * The output routines need to promote the xml:id of the child MTS
 * line to be the lg xml:id and replace the child lines with the
 * lg_mode ID's that ox used (e.g., with a suffixed ell 'l').
 *
 * Although lg_mode is referenced in the code at the time of this
 * comment (20260929) it is never set and cannot work because of the
 * ax wrapper-dropped-on-output approach.  Its functionally needs to
 * be replicated in ax_jox vel sim.
 */
void
atf_line_lg(Mloc *mp)
{
  Node *np = node_ancestor_or_self(abt->curr, "lg");
  
  if (np)
    {
      atf_group_wrapup();
      tree_curr(np->rent);
    }
  else
    set_block_curr(mp, B_LINE);

  atf_push("lg", mp);

  line_lang = text_lang;
}

void
line_register(Mloc l, Linet lt, Node *np)
{
  if (lt >= LINE_MTS)
    ++line_lines;
#if 0
  if (line_trace)
    atf_lex_line_trace(&l);
#endif
  if (!atfmp->llines)
    {
      if (lt == LINE_MTS)
	{
	  atfmp->llines = list_create(LIST_SINGLE);
	  list_add(atfmp->lllines, atfmp->llines);
	}
      else
	{
	  mesg_verr(&l, "out of place line\n");
	  return;
	}
    }

  curr_line = memo_new(atfmp->mlines);
  curr_line->t = lt;
  curr_line->np = np;
#if 0
  curr_line->ap = list_last(atfp->input);
#endif

  list_add(atfmp->llines, curr_line);
}

void
v_register(const char *id)
{
  if (!id)
    {
      if (vreg)
	{
	  hash_free(vreg, NULL);
	  vreg = NULL;
	}
      return;
    }

  if (!vreg)
    vreg = hash_create(128);
  uintptr_t v = (uintptr_t)hash_find(vreg, (uccp)id);
  if (!v)
    hash_add(vreg, pool_copy((uccp)id, atfmp->pool), (void*)(uintptr_t)1);
  else
    {
      /*fprintf(stderr, "adding to vreg id=%s; v => %lu\n", id, v+1);*/
      hash_add(vreg, hash_exists(vreg, (uccp)id), (void*)++v);
    }
}

void
line_lem(Mloc ml, unsigned char *l)
{
  if (!curr_lem_host)
    {
      mesg_verr(&ml, "#lem: line with no preceding transliteration line");
      return;
    }

  List *llem = list_create(LIST_SINGLE);
  while (*l)
    {
      list_add(llem, l);
      while (*l && (*l != ';' || ('+' == l[-1] || '-' == l[-1] 
                                  || (l[1] && !isspace(l[1])))))
        ++l;
      if (';' == *l)
        {
          *l++ = '\0';
          while (isspace(*l))
            ++l;
          if ('\0' == *l)
            mesg_verr(&ml, "spurious ';' at end of #lem: line");
          else if (';' == *l)
            mesg_verr(&ml, "empty lemmatization in #lem: line");
        }
    }

  if (list_len(llem) != list_len(curr_lem_host->wl))
    {
      if (list_len(llem) > list_len(curr_lem_host->wl))
        mesg_verr(&ml, "too many lemmata");
      else
        mesg_verr(&ml, "too few lemmata");      
    }
  else
    {
      Node *w;
      uccp l;
      for (w = list_first(curr_lem_host->wl), l = list_first(llem);
	   w && l;
	   w = list_next(curr_lem_host->wl), l = list_next(llem))
	{
	  gdl_prop_kv(w, GP_ATTRIBUTE, PG_GDL_INFO, "lem",
		      (ccp)pool_copy((uccp)l, atfmp->pool));
	  atf_save_lem(w,(ccp)l);
	}
    }
  /* This needs to be done here in case there are multiple lines that have associated #lem */
  if (curr_lem_host)
    {
      atf_free_wd_list();
      curr_lem_host = NULL;
    }
  list_free(llem, NULL);
}

void
line_note(Mloc l, const char *ltext)
{
  Note *n = memo_new(atfmp->mnotes);
  n->utype = N_U_NOTE;
  n->text = (uccp)ltext;
  n->xid = (ccp)pool_copy((uccp)note_create_id(), atfmp->pool);

  Node *np = NULL;
  if (atfmp->llines)
    {
      np = atf_node("note:text", &l);
      line_register(l, LT_NOTE, np);
    }
  else
    {
      np = atf_add("note:text", &l);
    }
  atf_xprop(np, "xml:id", n->xid);
  atf_xprop(np, "note:mark", "1");/*place-holder*/
  np->user = n;
  np->utype = N_U_NOTE;
  /*atf_input(l, LT_NOTE, n);*/  
}

