#include <stdlib.h>
#include <ctype.h>
#include <mesg.h>
#include <list.h>
#include <tree.h>
#include <unidef.h>
#include "gdllib.h"

static void
gdl_mod_form(Node *np, const char *f, const char *m)
{
  char buf[strlen(f)+strlen(m)+1];
  strcpy(buf, f);
  strcat(buf, m);
  gdl_prop_kv(np, GP_ATTRIBUTE, PG_GDL_INFO, "form", (ccp)pool_copy((uccp)buf, gdlpool));
}

/* Mod nodes attached to the current grapheme ynp */
Node *
gdl_mod(Tree *ytp, const char *data)
{
  Node *np = NULL;
  const char *n = NULL;
  int mpushed = 0;
  int times_pending = 0;

  if (!gdl_unicode && !strcmp(ytp->curr->name, "g:c") && 'x' == data[strlen(data)-1])
    {
      times_pending = 1;
      char *d = (char*)data;
      d[strlen(d)-1] = '\0';
    }

  Prop *form = prop_find_kv(ytp->curr->props, "form", NULL);
  if (form)
    gdl_mod_form(ytp->curr, form->u.k->v, data);
  
  /* if we have )@c we need to add to the extant parent and not push;
     this may also need to test for g:q nodes but it may be that all
     g:q nodes that exhibit this behaviour are actually g:n nodes and
     get converted to g:n before gdl_mod is called in this context */
  if (strcmp(ytp->curr->last->name, "g:gp")
      && strcmp(ytp->curr->name, "g:n")
      && 'M' != ytp->curr->last->name[2]
      && 'A' != ytp->curr->last->name[2])
    mpushed = 1;

  switch (*data++)
    {
    case '@':
      n = mpushed ? "g:m" : "g:M";
      break;
    case '~':
      n = mpushed ? "g:a" : "g:A";
      break;
    case '\\':
      n = mpushed ? "g:f" : "g:F";
      break;
    default:
      fprintf(stderr, "gdl_mod: internal error: unknown mod %s\n", data-1);
      break;
    }

  if (gdltrace)    
    fprintf(stderr, "gt: MOD: %s\n", data);

  if (mpushed)
    (void)tree_push(ytp);
    
  if (!ytp->curr->kids)
    {
      np = tree_add(ytp, NS_GDL, ytp->curr->name, ytp->curr->depth+1, NULL);
      np->text = (ccp)pool_copy((uccp)ytp->curr->text,gdlpool);
      np->mloc = np->rent->mloc;
      if (N_U_GVL == np->rent->utype)
	{
	  const char *m = (ccp)((gvl_g*)np->rent->user)->mess;
	  if (m && strstr(m, "unknown sign name"))
	    {
	      ((gvl_g*)np->rent->user)->mess = NULL;
	      if (!mesg_remove_error(np->rent->mloc->file, np->rent->mloc->line,
				     "unknown sign name"))
		mesg_remove_error(np->rent->mloc->file, np->rent->mloc->line,
				  "unknown sign/value");
	    }
	}
    }

  np = tree_add(ytp, NS_GDL, n, ytp->curr->depth+1, NULL);
  np->text = (ccp)pool_copy((uccp)data,gdlpool);
  np->mloc = np->rent->mloc;

  if (mpushed)
    tree_pop(ytp);

  if (times_pending)
    {
      Node *op = tree_add(ytp, NS_GDL, "g:o", ytp->curr->depth+1, NULL);
      op->text = U_X_u8str;
      gdl_prop_kv(op, GP_ATTRIBUTE, PG_GDL_INFO, "atf:ascii", (ccp)"x");
      c_delim_sentinel = 1;
    }
  
  /* return the node that wraps the mod */
  return np;
}

/* A sign with mods has a copy of the sign in a g:b(ase) node and the
   mods as kids.  Process the child version of the sign, build the
   full form and make that the current node's text, then process the
   top-level sign+mods combo.

   To preserve original input in the case of GANA₂@t, which is c10ed
   to GAN₂@t, we rebuild both the original and c10e forms and reset
   top-level gp->orig to the built orig.

   For |(LAK079&LAK079)@g| the mod has been added to the group not
   LAK079. In this case ynp->kids is NULL and we return without
   further processing.
*/
void
gdl_mod_wrap(Node *ynp, int sub_simplexg)
{
  List *op = NULL, *cp = NULL;
  Node *np = NULL;
  gvl_g*gp = NULL;

  if (NULL == ynp->kids)
    return;

  op = list_create(LIST_SINGLE);
  cp = list_create(LIST_SINGLE);

  gvl_simplexg(ynp->kids);

  /* For 00~a ynp->name is "g:B" so we fix that here */
  if (!strcmp(ynp->kids->name, "g:n"))
    ynp->name = "g:n";
  
  for (np = ynp->kids; np; np = np->next)
    {
      if (np->user && ((gvl_g*)np->user)->orig)
	{
	  np->name = "g:b";
	  np->props = NULL;
	  list_add(op, (void*)((gvl_g*)np->user)->orig);
	  if (!gdl_orig_mode && ((gvl_g*)np->user)->c10e)
	    list_add(cp, (void*)((gvl_g*)np->user)->c10e);
	  else
	    list_add(cp, (void*)((gvl_g*)np->user)->orig);
	}
      else
	{
	  if (np->name[2] == 'm' || np->name[2] == 'M')
	    {
	      list_add(op, "@");
	      list_add(cp, "@");
	    }
	  else if (np->name[2] == 'a' || np->name[2] == 'A')
	    {
	      list_add(op, "~");
	      list_add(cp, "~");
	    }
	  if (np->name[2] != 'f' || np->name[2] == 'F')
	    {
	      list_add(op, (void*)np->text);
	      list_add(cp, (void*)np->text);
	    }
	}
    }

  {
    unsigned char *o = NULL, *c = NULL;

    c = list_concat(cp);
    o = list_concat(op);

    if (!(ynp->user = hash_find(curr_sl->h, o)))
      {
	ynp->user = gp = memo_new(curr_sl->m);
	gp->utype = N_U_GVL;
	gp->type = ynp->name + 2;
	gp->c10e = pool_copy(c,curr_sl->p);
	if (strcmp((ccp)c, (ccp)o))
	  gp->orig = pool_copy(o,curr_sl->p);
	else
	  gp->orig = gp->c10e;
	if ((gp->oid = (ccp)gvl_lookup(c)))
	  gp->sign = gp->c10e;
	else if ((gp->oid = (ccp)gvl_lookup(o)))
	  gp->sign = gp->orig;
	hash_add(curr_sl->h,pool_copy(gp->orig,curr_sl->p),gp);
      }
    else
      gp = ynp->user;

    if (gvl_lookup(c) && !gdl_orig_mode)
      ynp->text = (ccp)(gp->c10e ? gp->c10e : gp->orig);
    else
      ynp->text = (ccp)gp->orig;

    list_free(cp, NULL);
    list_free(op, NULL);

    free(c);
    free(o);
  }
  /* For valuqal type q gdl_mod_wrap_q attaches the mods to the top
     level; if gdl_mod_wrap is being called on a sign that is a child
     of g:n we need to update the top-level here; note ynp->rent->name can be 'f' */
  if (ynp->rent->name[1] && ynp->rent->name[2] == 'n')
    {
      gvl_g *ng = memo_new(curr_sl->m); /* update in a new gvl_g */
      /*gvl_g *rg = ynp->rent->user;*/
      gvl_g *gg = ynp->user;

      unsigned char *o2 = NULL, *c2 = NULL;
      
      const char *r = ynp->rent->kids->text;
      o2 = pool_alloc(strlen(r) + strlen((ccp)gg->orig) + 3, curr_sl->p);
      sprintf((char*)o2, "%s(%s)", r, gg->orig);
      c2 = pool_alloc(strlen(r) + strlen((ccp)gg->c10e) + 3, curr_sl->p);
      sprintf((char*)c2, "%s(%s)", r, gg->orig);

      ng->orig = o2;
      if (gvl_lookup(c2))
	{
	  if (gdl_orig_mode)
	    {
	      ynp->rent->text = (ccp)o2;
	      gdl_prop_kv(ynp->rent, GP_ATTRIBUTE, PG_GDL_INFO, "form", (ccp)o2);
	    }
	  else
	    {
	      ynp->rent->text = (ccp)c2;
	      gdl_prop_kv(ynp->rent, GP_ATTRIBUTE, PG_GDL_INFO, "form", (ccp)c2);
	    }
	  ng->c10e = c2;
	}
      else
	{
	  ng->mess = gvl_vmess("unknown sign name: %s", ng->orig);
	  ynp->rent->text = (ccp)o2;
	  gdl_prop_kv(ynp->rent, GP_ATTRIBUTE, PG_GDL_INFO, "form", (ccp)o2);
	  ng->c10e = o2;
	}
      ynp->rent->user = ng;
    }
}

void
gdl_modq_init(void)
{
  modq = list_create(LIST_SINGLE);
  modm = memo_init(sizeof(gvl_g), 32);
}

void
gdl_mod_term(void)
{
}

void
gdl_modq_reset(void)
{
  if (modq)
    {
      modq = list_reset(modq);
      memo_reset(modm);
    }
  else
    gdl_modq_init();
}

void
gdl_modq_flush(void)
{
  Node *last = NULL;
  Node *curr = NULL;
  for (curr = list_first(modq); curr; curr = list_next(modq))
    {
      if (curr != last)
	{
	  last = curr;
	  if ('n' == curr->rent->name[2])
	    gdl_mod_wrap_q(curr->rent);
	  /* Don't gdl_mod_wrap when curr->rent is compound or group */
	  else if ('c' != curr->rent->name[2] && strcmp(curr->rent->name, "g:gp"))
	    (void)gdl_mod_wrap(curr->rent, 0);
	  else if (curr->prev && !strcmp(curr->prev->name, "g:gp"))
	    {
	      if (!c_dangling_gps)
		c_dangling_gps = list_create(LIST_SINGLE);
	      list_add(c_dangling_gps, curr->prev);
	    }		    
	}
    }
  gdl_modq_reset();
}

void
gdl_modq_add(Node *np)
{
  list_add(modq, np);
}

void
gdl_mod_wrap_q(Node *np)
{
  List *mp = list_create(LIST_SINGLE);
  const char *res = "";
  Node *tmp;

  for (tmp = np->kids; tmp; tmp = tmp->next)
    {
      if (tmp->name[2] == 'm' || tmp->name[2] == 'M')
	{
	  tmp->name = "g:m";
	  list_add(mp, "@");
	  list_add(mp, (void*)tmp->text);
	}
      else if (tmp->name[2] == 'a' || tmp->name[2] == 'A')
	{
	  tmp->name = "g:a";
	  list_add(mp, "~");
	  list_add(mp, (void*)tmp->text);
	}
      else if (tmp->name[2] == 'f' || tmp->name[2] == 'F')
	{
	  tmp->name = "g:f";
	  /* ignore graphetics */ /* Why am I ignoring graphetics here? */
	}
      else
	{
	  /* only cat mod nodes */
	}
    }  
  if (list_len(mp))
    res = (ccp)list_concat(mp);

  list_free(mp, NULL);
  if (res && *res)
    {
      unsigned char *o = NULL, *c = NULL;

      /* 2023-10-13: Not clear that this is valid any more */
      if (strcmp(np->name, "g:n"))
	{
	  if (np->user)
	    ((gvl_g*)(np->user))->mess = gvl_vmess("%s: modifiers are not allowed on qualified signs", np->text);
	  else
	    mesg_verr(np->mloc, "%s: modifiers are not allowed on qualified signs", np->text);
	  return;
	}
  
      if (np->user)
	{
	  gvl_g *ng = memo_new(curr_sl->m); /* update in a new gvl_g */
	  o = pool_alloc(strlen((ccp)((gvl_g*)np->user)->orig) + strlen(res) + 1, gdlpool);
	  sprintf((char*)o, "%s%s", (ccp)((gvl_g*)np->user)->orig, (ccp)res);

	  if (((gvl_g*)np->user)->c10e)
	    {
	      c = pool_alloc(strlen((ccp)((gvl_g*)np->user)->c10e) + strlen(res) + 1, gdlpool);
	      sprintf((char*)c, "%s%s", ((gvl_g*)np->user)->orig, res);
	    }

	  const char *oid = NULL;
	  if ((c && (oid = (ccp)gvl_lookup(c)))
	      || (o && (oid = (ccp)gvl_lookup(o))))
	    {
	      if (gdl_orig_mode)
		np->text = (ccp)o;
	      else
		np->text = (ccp) (c ? c : o);
	      ng->sign = ng->c10e = (c ? c : o);
	      ng->orig = o;
	      ng->oid = oid;
	      np->user = ng;
	    }
	  else
	    {
	      np->text = (ccp)o;
	      ng->orig = ng->c10e = o;
	      np->user = ng;
	      /*((gvl_g*)np->user)->orig = ((gvl_g*)np->user)->c10e = o; */
	    }
	}  
      free((void*)res);
    }
}

Node *
gdl_mod_cmod(Mloc *locp, Node *np, Node *mnp, const char *m)
{
  if (!mnp)
    {
      Node *cb = tree_node(np->tree, NS_GDL, "g:X", np->depth, NULL);
      cb->mloc = mloc_mloc(locp);
      cb->tree = np->tree;
      np = node_insert(np->rent, cb);
      np->name = "g:c";
      np->kids->name = "g:b";
      mnp = np->kids;
      Node *mb = tree_node(np->tree, NS_GDL, "g:X", 1+np->depth, NULL);
      mb->mloc = cb->mloc;
      mb->name = (*m == '@' ? "g:m" : (*m == '~' ? "g:a" : "g:f"));
      mb->text = (ccp)pool_copy((uccp)m+1,gdlpool);
      mnp->next = mb;
    }
  else
    {
      Node *mb = tree_node(np->tree, NS_GDL, "g:X", 1+np->depth, NULL);
      mb->tree = np->tree;
      mb->mloc = mloc_mloc(locp);
      mb->name = (*m == '@' ? "g:m" : (*m == '~' ? "g:a" : "g:f"));
      mb->text = (ccp)pool_copy((uccp)m+1,gdlpool);
      mnp->next = mb;
      mnp = mb;
    }
  return mnp;
}
