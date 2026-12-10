#include <oraccsys.h>
#include "atf.h"
#include "otf-defs.h"
#include "etcsl.h"

int saa_mode;

int line_id, start_lnum;
char line_id_buf[MAX_LINE_ID_BUF+1];
char *line_id_insertp;

static Hash *my_label_table = NULL;
static Hash *xid_to_label_table = NULL;
static char m_label[1024];
char m_label2[1024];
int m_label_col_index = 0;
unsigned char line_label_buf[1024];
static unsigned char frag_buf[128];
static int complained_already = 0;
extern unsigned char last_label_buf[128];
char *label2 = NULL;

unsigned const char *curr_line_label;

unsigned char maybe_prime[256] = { ['\''] = 1, ['"'] = 1, [0xe2] = 1 };

#include "ncname.c"

void
label_frag(struct node *current,unsigned const char *l)
{
  xstrcpy(frag_buf,l);
#if 0
  if (atfp->frag_type == F_SUBSURF)
    mesg_verr(node->mloc, "@fragment must have previous object, surface or column");
#endif
}

void
label_segtab(const char *st, unsigned const char *tok)
{
  if (lnum_labels)
    return;
  
  enum div_label_code { dlc_version , dlc_tablet , dlc_segment , dlc_kirugu, dlc_top } dlc;
  static char div_labels[dlc_top][128];

  if (!st)
    {
      div_labels[0][0] = div_labels[1][0] = div_labels[2][0]  = div_labels[3][0] = '\0';
      return;
    }

  if (!strcmp(st,"Seg.") && isupper(tok[0]) && islower(tok[1]))
    st = "";
  if (atfp->edoc == EDOC_COMPOSITE || *m_label)
    {
      char *have_stp = NULL;
      const char *sp;
      if (!strcmp(st, "Ver."))
	{
	  dlc = dlc_version;
	  div_labels[1][0] = div_labels[2][0] = div_labels[3][0] = '\0';
	}
      else if (!strcmp(st,"Tab."))
	{
	  dlc = dlc_tablet;
	  div_labels[dlc_segment][0] = div_labels[dlc_kirugu][0] = '\0';
	}
      else if (!strcmp(st,"Seg."))
	{
	  dlc = dlc_segment;
	  div_labels[dlc_kirugu][0] = '\0';
	}
      else if (!strcmp(st,"Kir."))
	dlc = dlc_kirugu;
      else
	dlc = dlc_top;
      if (st && st[strlen(st)-1] == '.')
	sp = "";
      else
	sp = " ";
      sprintf(div_labels[dlc],"%s%s%s%s",st,sp,tok,(tok&&*tok)?",":"");
      if (dlc < dlc_top)
	{
	  if (div_labels[dlc_version][0])
	    strcpy((char*)line_label_buf,div_labels[dlc_version]);
	  else
	    *line_label_buf = '\0';
	  if (div_labels[dlc_tablet][0])
	    {
	      if (*line_label_buf)
		strcat((char*)line_label_buf," ");
	      sprintf((char*)line_label_buf+strlen((char*)line_label_buf), "%s", div_labels[dlc_tablet]);
	    }
	  if (div_labels[dlc_segment][0])
	    {
	      if (*line_label_buf)
		strcat((char*)line_label_buf," ");
	      sprintf((char*)line_label_buf+strlen((char*)line_label_buf), "%s", div_labels[dlc_segment]);
	    }
	  if (div_labels[dlc_kirugu][0])
	    {
	      if (*line_label_buf)
		strcat((char*)line_label_buf," ");
	      sprintf((char*)line_label_buf+strlen((char*)line_label_buf), "%s", div_labels[dlc_kirugu]);
	    }
	  m_label_col_index = 0;
	}
      else
	{
	  strcpy((char*)line_label_buf,div_labels[dlc]);
	  have_stp = strstr(cc(line_label_buf),st);
	  if (have_stp)
	    m_label_col_index = have_stp - (char*)line_label_buf;
	}
      update_mlabel(B_DIVISION,line_label_buf);
      *line_label_buf = '\0'; /* hack of hacks */
    }
  else
    sprintf((char*)line_label_buf,"%s%s%s",st,tok,*tok?",":"");  
}

/* Note that this function is overloaded to clean the user portion of
   the ID so it contains only NCName chars */
static unsigned char *
prepend_text_id(unsigned const char *s)
{
  if (textid && s)
    {
      char new[strlen(textid)+strlen((ccp)s)+6];
      strcpy(new, textid);
      strcat(new, ".");
      unsigned char *dest = (unsigned char *)strchr((char*)new,'.');
      ++dest;
      int nprimes = 0;
      while (*s)
	if (maybe_prime[*s]
	    && (nprimes = scan_primes((ccp)s, (const char **)&s)))
	  {
	    strcpy((char*)dest, Primes[nprimes-1]);
	    dest += strlen(Primes[nprimes]);
	  }
	else if (!ncname[*s])
	  {
	    *dest++ = '_';
	    ++s;
	  }
	else
	  *dest++ = *s++;
      *dest = '\0';
#if 0
      /* In O2 we make the line ID elsewhere so we can drop this and keep surface/column IDs cleaner */
      sprintf((char*)dest,".%d", ++line_id);
#endif
      return (unsigned char *)strdup(new);
    }
  else
    return NULL;
}

void
reset_mlabel(void)
{
  *m_label2 = *m_label = '\0';
  m_label_col_index = 0;
  if (label2)
    {
      /*free(label2);*//*not now we use memo_auto*/
      label2 = NULL;
    }
}

void
update_mlabel(Block_level type, unsigned const char *tok)
{
  switch (type)
    {
    case B_OBJECT:
      /*      break; */
    case B_SURFACE:
      m_label_col_index = 0;
    case B_DIVISION:
      m_label_col_index += sprintf(m_label+m_label_col_index,"%s ",tok);
      break;
    case B_COLUMN:
      sprintf(m_label+m_label_col_index,"%s ",
	      isdigit(*tok) ? cc(roman[atoi(cc(tok))]) : cc(tok));
      strcpy(m_label2, isdigit(*tok) ? cc(roman[atoi(cc(tok))]) : cc(tok));
      strcat(m_label2, " ");
      break;
    case B_bl_top:
      sprintf(m_label+strlen(m_label),"%s ",tok);
      break;
    default:
      abort(); /* programmer error */
      break;
    }
}

const unsigned char *
line_label(Mloc *mp, const unsigned char *tok, enum e_tu_types transtype,
	   const unsigned char *xid)
{
  unsigned char *label = NULL;
  /* FIXME: these mallocs/strdups are probably unnecessary; 
     does the label always get saved immediately as an attr? */
  if (*line_label_buf)
    {
      label = memo_auto(xxstrlen(line_label_buf)+xxstrlen(tok)+2);
      sprintf((char*)label,"%s%s",line_label_buf,(char*)tok);
    }
  else if (*m_label)
    {
      label = memo_auto(xxstrlen(m_label)+xxstrlen(tok)+2);
      sprintf((char*)label,"%s%s",m_label,(char*)tok);
#if 0
      /* Don't free this now we use memo_auto */
      if (label2)
	free(label2);
#endif
      label2 = memo_auto(xxstrlen(m_label2)+xxstrlen(tok)+2);
      sprintf((char*)label2,"%s%s",m_label2,(char*)tok);
    }
  else
    {
      char *buf = memo_auto(xxstrlen(tok)+1);
      strcpy(buf,(char*)tok);
      label = (unsigned char *)buf;
    }
  if ('.' == label[strlen((ccp)label)-1])
    label[strlen((ccp)label)-1] = '\0';
  if (check_label(mp,label,transtype,xid))
    {
      return label;
    }
  else
    {
      /*free((void*)label);*//* don't free labels because they use memo_auto */
      return NULL;
    }
}

void
reset_labels(void)
{
  complained_already = 0;
  *line_label_buf = '\0';
  *frag_buf = '\0';
  *m_label = '\0';
  if (my_label_table)
    hash_free(my_label_table,NULL);
  my_label_table = hash_create(1024);
  if (xid_to_label_table)
    hash_free(xid_to_label_table,NULL);
  xid_to_label_table = hash_create(1024);
  reset_mlabel();
}

void
label_term(void)
{
  if (my_label_table)
    hash_free(my_label_table,NULL);
  if (xid_to_label_table)
    hash_free(xid_to_label_table,NULL);
  my_label_table = xid_to_label_table = NULL;
}

/* return NULL if label is duplicate or, for translation check, undefined
   id value if label is unique or, for translation check, defined */
unsigned const char *
check_label(Mloc *mp, unsigned const char *lab,
	    enum e_tu_types transtype, unsigned const char *xid)
{
  unsigned const char *hashdata = (xid ? xid : (unsigned const char *)"nowt"), *labelp;
  void *ok = NULL;
  /*extern int start_lnum;*/
  if (!lab || !*lab)
    {
      static unsigned char default_ret[64];
      sprintf((char*)default_ret,"%s.1",xid);
      return default_ret;
    }

  if (etcsl_labels)
    {
      if (!(ok = hash_find(etcsl_labels,uc(lab))))
	ok = hash_find(my_label_table,uc(lab));
    }      
  else
    ok = hash_find(my_label_table,uc(lab));

  if (transtype)
    {
      if (!ok)
	{
	  static char tmplabel[128], primes[6];
	  char *tmp;

	  if (strncmp((char*)lab,"o ",2))
	    {
	      sprintf(tmplabel,"o %s",lab);
	      ok = hash_find(my_label_table,uc(tmplabel));
	      if (ok)
		return ok;
	    }

	  *primes = '\0';
	  strcpy(tmplabel,(const char*)lab);
	  tmp = tmplabel+strlen(tmplabel);
	  while ('\'' == tmp[-1])
	    --tmp;
	  if (*tmp)
	    {
	      strcpy(primes,tmp);
	      *tmp = '\0';
	    }
	  if (strlen(tmplabel) > 1 && isalpha(tmplabel[strlen(tmplabel)-1]))
	    {
	      tmplabel[strlen(tmplabel)-1] = '\0';
	      ok = hash_find(my_label_table,(unsigned char *)tmplabel);
	      if (ok)
		return ok;

	      strcat(tmplabel,*primes ? primes : "'");
	      ok = hash_find(my_label_table,(unsigned char *)tmplabel);
	      if (ok)
		return ok;

	      if (tmplabel[strlen(tmplabel)-1] == '\''
		  && isalpha(tmplabel[strlen(tmplabel)-1]))
		{
		  tmplabel[strlen(tmplabel)-2] = '\'';
		  tmplabel[strlen(tmplabel)-1] = '\0';
		  ok = hash_find(my_label_table,(unsigned char *)tmplabel);
		  if (ok)
		    return ok;
		}
	      tmplabel[strlen(tmplabel)-2] = '\0';
	    }

	  strcat(tmplabel,"'");
	  ok = hash_find(my_label_table,(unsigned char *)tmplabel);
	  if (ok)
	    return ok;

	  if (strlen(tmplabel) > 1 && isalpha(tmplabel[strlen(tmplabel)-1]))
	    {
	      tmplabel[strlen(tmplabel)-1] = '\0';
	      ok = hash_find(my_label_table,(unsigned char *)tmplabel);
	      if (ok)
		return ok;
	    }

	  if (isdigit(*lab) || strchr("orltreivx",*lab))
	    {
	      const char *trythese[] = { "o ","b.e. ","r ","t.e. ","l.e. ","r.e. ","e.", NULL }, **tryp;
	      char *lab2 = NULL;
	      static char tmplabel2[128] /*, primes2[6]*/;
	      strcpy(tmplabel2,(const char *)lab);
	      lab2 = tmplabel2;
	      if (*lab2 == 'r')
		lab2 += 2;

	      tmp = lab2+strlen(lab2);
	      while ('\'' == tmp[-1])
		--tmp;
	      if (*tmp)
		{
		  strcpy(primes,tmp);
		  *tmp = '\0';
		}

	      for (tryp = trythese; *tryp; ++tryp)
		{
		  strcpy(tmplabel,(const char*)*tryp);
		  strcat(tmplabel,(const char*)lab2);
		  strcat(tmplabel,*primes ? primes : "'");
		  ok = hash_find(my_label_table,(unsigned char *)tmplabel);
		  if (ok)
		    return ok;

		  strcpy(tmplabel,(const char*)*tryp);
		  strcat(tmplabel,(const char*)lab2);
		  ok = hash_find(my_label_table,(unsigned char *)tmplabel);
		  if (ok)
		    return ok;

		  strcpy(tmplabel,(const char *)*tryp);
		  strcat(tmplabel,lab2);
		  if (strlen(tmplabel) > 1 && isalpha(tmplabel[strlen(tmplabel)-1]))
		    {
		      tmplabel[strlen(tmplabel)-1] = '\0';
		      strcat(tmplabel,*primes ? primes : "'");
		      ok = hash_find(my_label_table,(unsigned char *)tmplabel);
		      if (ok)
			return ok;

		      tmplabel[strlen(tmplabel)-strlen(*primes?primes:"'")] = '\0';
		      ok = hash_find(my_label_table,(unsigned char *)tmplabel);
		      if (ok)
			return ok;
		    }
		}
	    }
	  mesg_verr(mp,"%s: translation uses undefined label",lab);
	  return NULL;
	}
    }
  else
    {
      if (ok)
	{
	  if (!complained_already/* || report_all_label_errors*/)
	    {
	      mesg_verr(mp,
			"%s: duplicate label (double obv/rev/col/line? One per text reported)",
			lab);
	      complained_already = 1;
	    }
	  return NULL;
	}
      ok = pool_copy(uc(hashdata), atfmp->pool);
      labelp = pool_copy(uc(lab), atfmp->pool);
      hash_add(my_label_table,labelp,ok);
      hash_add(xid_to_label_table,ok,(void*)labelp);
    }
  return ok;
}

#if 1
const char *
newlabel(const char *p)
#else
struct label *
newlabel(char type, enum block_levels level, const void *p)
#endif
{
#if 1
  /* ax implementation makes all labels a simple string */
  return (ccp)pool_copy((uccp)p, atfmp->pool);
#else
  struct label *lp = memo_new(atfmp->mlabels);
  lp->type = type;
  lp->level = level;
  lp->ptr = p;
  return lp;
#endif
}

/* This routine is responsible for leaving a trailing space in line_label_buf
 * if it is needed in the line labels before the line number
 */
void
update_label(struct node *current,enum e_tu_types transtype)
{
  const char*ancestors[3] = { NULL , NULL, NULL };
  unsigned char idbuf[1024],*idbufp, *idtmp;

  switch (((Block*)current->user)->bt->type)
    {
    case B_OBJECT:
      if (!strcmp(current->name, "fragment"))
	{
	  strcpy((char*)frag_buf, "frg.");
	  strcat((char*)frag_buf, ((Block*)current->user)->subt);
	  ancestors[0] = (ccp)frag_buf;
	}
      else
	ancestors[0] = ((Block*)current->user)->label;
      break;
    case B_SURFACE:
      ancestors[1] = ((Block*)current->user)->label;
      if (((Block*)current->rent->user)->label
	  && 'x' != *(((Block*)current->rent->user)->label))
	ancestors[0] = ((Block*)current->rent->user)->label;
      break;
    case B_SRFFRAG:
      {
	atfp->frag_type = F_SURFACE;
	if (((Block*)current->rent->user)->bt->type == B_OBJECT)
	  {
	  }
	else if (((Block*)current->rent->user)->bt->type == B_SURFACE)
	  {
	    ancestors[0] = ((Block*)current->rent->user)->label;
	    strcpy((char*)frag_buf, ((Block*)current->user)->subt);
	  }
	else if (((Block*)current->rent->user)->bt->type == B_COLUMN)
	  {
	  }
	else
	  {
	  }
      }
      break;
    case B_COLFRAG:
      strcpy((char*)frag_buf, ((Block*)current->user)->subt);
      /* FALLS THROUGH */
    case B_COLUMN:
      ancestors[2] = ((Block*)current->user)->label;
      if (((Block*)current->rent->user)->label
	  && 'x' != *(((Block*)current->rent->user)->label))
	ancestors[1] = ((Block*)current->rent->user)->label;
      if (current->rent->rent->user
	  && ((Block*)current->rent->rent->user)->label
	  && 'x' != *(((Block*)current->rent->rent->user)->label))
	ancestors[0] = ((Block*)current->rent->rent->user)->label;
    default:
      /* can't happen */
      break;
    }

  *line_label_buf = '\0';

  if (ancestors[0])
    sprintf((char*)line_label_buf, "%s ", ancestors[0]);
  
  if (*frag_buf && ((Block*)current->user)->bt->type != B_COLFRAG /* atfp->frag_type == F_SURFACE */)
    sprintf((char*)line_label_buf+xxstrlen(line_label_buf), "frg.%s ", frag_buf);

  if (ancestors[1])
    sprintf((char*)line_label_buf+xxstrlen(line_label_buf), "%s ", ancestors[1]);
  
  if (ancestors[2])
    sprintf((char*)line_label_buf+xxstrlen(line_label_buf), "%s ", ancestors[2]);

  if (*frag_buf && ((Block*)current->user)->bt->type == B_COLFRAG /*atfp->frag_type == F_SUBSURF*/)
    sprintf((char*)line_label_buf+xxstrlen(line_label_buf), "frg.%s ", frag_buf);

  *frag_buf = '\0';
  
  xstrcpy(idbuf,line_label_buf);
  idbufp = idbuf+xxstrlen(idbuf);
  while (idbufp > idbuf && isspace(idbufp[-1]))
    --idbufp;
  *idbufp = '\0';

  /* yes, idbuf--that has just been set from line_label_buf and
     ws-truncated */
  atf_xprop(current, "label", (ccp)pool_copy(idbuf, atfmp->pool)); 
  
  for (idbufp = idbuf; *idbufp; ++idbufp)
    if (isspace(*idbufp))
      *idbufp = '.';
  
  idtmp = prepend_text_id(idbuf);
  if (idtmp)
    {
      const unsigned char *tmp2 = check_label(current->mloc,idbuf,transtype,idtmp);
      if (tmp2)
	atf_xprop(current, "xml:id", (ccp)tmp2);
      free(idtmp);
    }

  if (xxstrlen(line_label_buf) > 1000)
    {
      fprintf(stderr,"overfull line_label_buf = %d\n",(int)xxstrlen(line_label_buf));
      exit(2);
    }
}

const unsigned char *
label_from_line_id(const unsigned char *line_idp)
{
  return hash_find(xid_to_label_table,line_idp);
}

void
register_label(const char *xid, const char *lab)
{
  hash_add(atfp->hlabmap, (uccp)xid, (void*)lab);
}

const char *
find_label(const char *l)
{
  const char *ret = hash_find(atfp->hlabmap, (uccp)l);
  if (ret)
    return ret;
  
  if (saa_mode)
    {
      char buf[strlen(l)+10];
      if (*l >= '0' && *l <= '9')
	xstrcpy(buf,"o ");
      else
	*buf = '\0';
      xstrcat(buf,l);

      /* try with a 'o ' prefix */
      if ((ret = hash_find(atfp->hlabmap, (uccp)buf)))
	return ret;
      
      /* try again with a ' suffix */
      xstrcat(buf,"'"); /* may need to use prime instead */
      if ((ret = hash_find(atfp->hlabmap, (uccp)buf)))
	return ret;
    }
  return NULL;
}
