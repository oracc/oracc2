#if 0

void
line_mts(Mloc l, unsigned char *lp)
{
  /* Set the context to a lg, wrapping up the current lg if
     necessary */
  atf_line_lg(&l);

#if 1
  atf_line_node(LINE_MTS);
#else
  struct node *lnode = atf_node("l", &l);
  lnode->mloc = mloc_mloc(&l);
  line_register(l, LINE_MTS, lnode, lp);
#endif

#if 1
  atf_line_host();
#else
  if (curr_lem_host && curr_lem_host->wl)
    {
      list_free(curr_lem_host->wl, NULL);
      curr_lem_host->wl = NULL;
    }
  curr_lem_host = curr_line;
#endif

  const char *tok = (ccp)lp;

  ++lninfo.lineno;

  already_lemmed = 0;
  bil_offset = exemplar_offset = 0;
  curr_lang_ctxt = text_lang;
  /*protocol_state = s_intra;*/

#if 1
  atf_line_id();
#else
  sprintf(line_id_insertp,"%d", ++line_id);

  /* In lg_mode the line group carries the ID that is used for word ID bases--the code here
     adds an 'l' suffix to the <l> ID then removes it so the right ID base is used for words
  */
  if (lg_mode)
    {
      (void)strcat(line_id_buf,(const char *)"l");
      /*set_tr_id(line_id_buf);*//*re-expose when translations are reimplemented*/
    }
  atf_xprop(lnode, "xml:id", (clid = (ccp)pool_copy((uccp)line_id_buf, atfmp->pool)));

  if (etcsl_labels)
    etcsl_lid = (ccp)pool_copy((uccp)line_id_buf, atfmp->pool);

  if (lg_mode)
    line_id_buf[strlen(line_id_buf)-1] = '\0';

  if (last_tlit_h_decay)
    {
      last_tlit_h_decay = 0;
      if (!last_tlit_h_decay && lth_used)
	{
	  struct node **tmp = calloc(lth_used+1,sizeof(struct node*));
	  memcpy(tmp,last_tlit_h,lth_used * sizeof(struct node *));
	  if (!last_tlit_h_hash)
	    last_tlit_h_hash = hash_create(3);
	  hash_add(last_tlit_h_hash,(const unsigned char *)clid,tmp);
	}
      lth_used = 0;
    }

  if (!mylines)
    {
      atf_xprop(lnode, "o", (ccp)pool_copy((uccp)tok, atfmp->pool));
      atf_xprop(lnode, "n", (ccp)(tok = pool_copy((uccp)lnstr(NULL, lninfo.lineno,lninfo.lineprimes),
						  atfmp->pool)));
    }
  else
    atf_xprop(lnode, "n", (ccp)pool_copy((uccp)tok, atfmp->pool));
#endif

#if 1
  atf_line_label();
#else
  curr_line_label = line_label(lnode->mloc,tok,0,(unsigned const char *)clid);
  if (curr_line_label)
    {
      const char *label;
      atf_xprop(lnode, "label", (label = (ccp)pool_copy((uccp)curr_line_label, atfmp->pool)));
      list_add(atfmp->label_xmlid, keva_create(tm_keva(abt), label, clid));
      extern char *label2;
      if (label2)
	atf_xprop(lnode, "label2", (ccp)pool_copy((uccp)label2, atfmp->pool));

      register_label(clid,label);
      curr_line_label = ucc(label);
    }
#endif
}

#if 0
void
line_bil(Mloc l, unsigned char *lp)
{
  struct node *lnode = atf_node("l", &l);
  lnode->mloc = mloc_mloc(&l);
  line_register(l, LINE_BIL, lnode, lp);

  if (curr_lem_host && curr_lem_host->wl)
    {
      list_free(curr_lem_host->wl, NULL);
      wd_list = curr_lem_host->wl = NULL;
    }
  curr_lem_host = curr_line;

  unsigned char *s = lp;
  unsigned char *end = lp+xxstrlen(lp);

  already_lemmed = 0;
  note_initialize_line();
  atf_xprop(lnode,"type","bil");
  while (*s && isspace(*s))
    ++s;
  if (s < end)
    {
      while (isspace(end[-1]) && end > s)
	--end;
      if (end > s)
	{
	  *end = '\0';
	  tlit_parse_inline(lnode, (ccp)s,
			    1 + (++exemplar_offset * 1000),
			    uc(line_id_buf));
	  curr_words = curr_line->wl = gdl_get_word_list();
	}
    }
#endif
}

/* gloss under stream */
void
line_gus(Mloc l, unsigned char *lp)
{
  struct node *lnode = atf_node("l", &l);

  line_register(l, LINE_GUS, lnode, lp);
  
  unsigned char *s = lp+2;
  unsigned char *end = lp+xxstrlen(lp);

  atf_xprop(lnode,"type","gus");

#if 0
  while (*s && isspace(*s))
    ++s;
  if (s < end)
    {
      while (isspace(end[-1]) && end > s)
	--end;
      if (end > s)
	{
	  *end = '\0';
	  tlit_parse_inline(lnode, (ccp)s, 1001, uc(line_id_buf));
	}
    }
#endif
}

/* normalized transliteration stream */
void
line_nts(Mloc l, unsigned char *lp)
{
  struct node *lnode = atf_node("l", &l);
  lnode->mloc = mloc_mloc(&l);

  line_register(l, LINE_NTS, lnode, lp);
  curr_lem_host = curr_line;
  
  unsigned char *s = lp+2;
  unsigned char *end = lp+xxstrlen(lp);
  
  already_lemmed = 0;
  atf_xprop(lnode,"type","nts");

#if 0
  while (*s && isspace(*s))
    ++s;
  if (s < end)
    {
      while (isspace(end[-1]) && end > s)
	--end;
      if (end > s)
	{
	  *end = '\0';
	  tlit_parse_inline(lnode, (ccp)s, 2001, uc(line_id_buf));
	  curr_words = curr_line->wl = gdl_get_word_list();
	}
    }
#endif
}

void
line_lgs(Mloc l, unsigned char *lp)
{
  extern int suppress_lem;
  suppress_lem = 1;

  struct node *lnode = atf_node("l", &l);
  lnode->mloc = mloc_mloc(&l);

  line_register(l, LINE_LGS, lnode, lp);
  
  unsigned char *s = lp+2;
  unsigned char *end = lp+xxstrlen(lp);
  atf_xprop(lnode,"type","lgs");
#if 0
  while (isspace(*s))
    ++s;
  if (s < end)
    {
      while (isspace(end[-1]) && end > s)
	--end;
      if (end > s)
	{
	  *end = '\0';
	  tlit_parse_inline(lnode, (ccp)s, 3001, uc(line_id_buf));
	}
    }
#endif
  suppress_lem = 0;
}

/* This is called for both exemplar (^A: ) and variant (^:31v1.1: ) */
void
line_var(Mloc l, unsigned char *lp)
{
  struct node *lnode = atf_node("v", &l);
  lnode->mloc = mloc_mloc(&l);

  line_register(l, LINE_EXX, lnode, lp);
  if (curr_lem_host && curr_lem_host->wl)
    {
      list_free(curr_lem_host->wl, NULL);
      curr_lem_host->wl = NULL;
    }
  curr_lem_host = curr_line;

  unsigned char *s = lp, *entry = lp;
  unsigned char *end = lp+xxstrlen(lp);
  unsigned char *n, *n_vbar;
  unsigned char lab[128];
  struct symbolattr *sa = NULL;
  char *tmp = NULL;

  note_initialize_line();

  /* FIXME: stabilize this so that the same siglum maps
     to the same exemplar_offset within each text and 
     output a map of the siglum::exemplar_offset pairs */
  ++exemplar_offset;
  
  /* appendAttr(lnode,attr(a_type,ucc("var"))); */

  v_register(line_id_buf);
  
  (void)sprintf(line_id_buf+strlen(line_id_buf),(const char *)"v%d", exemplar_offset);
  /*set_tr_id(line_id_buf);*/
  atf_xprop(lnode, "xml:id", (clid = (ccp)pool_copy((uccp)line_id_buf, atfmp->pool)));
  tmp = line_id_buf + strlen(line_id_buf);
  while (tmp[-1] != 'v')
    --tmp;
  tmp[-1] = '\0';

  while (*s && !isspace(*s))
    ++s;

  n = s-1; /* now n points at final ':' */
  *n = '\0';
  n = entry;
  if ((n_vbar = (unsigned char*)strchr((char*)n,','))) /* used to be | but now , */
    *n_vbar++ = '\0';
  atf_xprop(lnode,"varnum",(ccp)pool_copy((uccp)entry, atfmp->pool));

  if (atfp->edoc == EDOC_SCORE)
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

  sprintf((char*)lab, "%s [%s]", curr_line_label, n);
  atf_xprop(lnode,"label",(ccp)pool_copy((uccp)lab, atfmp->pool));
  if (n_vbar)
    atf_xprop(lnode,"ex_label",(ccp)map_uscore(n_vbar));

#if 0
  s[-1] = ':';

  while (*s && isspace(*s))
    ++s;
  if (s < end)
    {
      while (isspace(end[-1]) && end > s)
	--end;
      if (end > s)
	{
	  *end = '\0';
	  tlit_parse_inline(lnode, (ccp)s, 1 + (1000 * exemplar_offset), uc(line_id_buf));
	}
    }
#endif
}

#endif
