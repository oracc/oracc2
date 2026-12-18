#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "runexpat.h"

extern int options(int, char**,const char*);
extern int optind;
int verbose = 0;
int bad_POS[26];
FILE *qpnfps[26], *currqfp;
List *fp_list = NULL;

/* This printText implements the same escaping as used by oracc2's
   xmlify library routine */
void
printText(const char *s, FILE *frag_fp)
{
  while (*s)
    {
      if (*s == '<')
	fputs("&lt;",frag_fp);
      else if (*s == '>')
	fputs("&gt;",frag_fp);
      else if (*s == '&')
	fputs("&amp;",frag_fp);
#if 0
      else if (*s == '\'')
	fputs("&apos;",frag_fp);
#endif
      else if (*s == '"')
	fputs("&quot;",frag_fp);
      else
	fputc(*s,frag_fp);
      ++s;
    }
}

void
printStart(FILE *fp, const char *name, const char **atts)
{
  if (fp)
    {
      const char **ap = atts;
      printText((const char*)charData_retrieve(), fp);
      fprintf(fp, "<%s", name);
      if (atts)
	{
	  for (ap = atts; ap[0]; )
	    {
	      fprintf(fp, " %s=\"",*ap++);
	      printText(*ap++, fp);
	      fputc('"', fp);
	    }
	}
      fputc('>', fp);
    }
}

void
printEnd(FILE *fp, const char *name)
{
  if (fp)
    {
      printText((const char *)charData_retrieve(), fp);
      fprintf(fp, "</%s>", name);
    }
}

void
ei_sH(void *userData, const char *name, const char **atts)
{
  if (!strcmp(name, "entry"))
    {
      const char *n = findAttr(atts, "n");
      const char *p = strchr(n, ']');
      if (p[2] && p[1] >= 'A' && p[1] <= 'Z')
	{
	  if (qpnfps[p[1]-'A'])
	    currqfp = qpnfps[p[1]-'A'];
	  else
	    {
	      currqfp = NULL;
	      if (!bad_POS[(int)p[1]-'A'])
		{
		  fprintf(stderr, "qpnsplitx: no file output for POS %s\n", p);
		  bad_POS[(int)p[1]] = 1;
		}
	    }
	  printStart(currqfp, name, atts);
	}
      else
	{
	  currqfp = NULL;
	  fprintf(stderr, "qpnsplitx: unexpected POS %s in qpn glossary\n", p);	  
	}
    }
  else if (!strcmp(name, "letter"))
    {
    }
  else if (!strcmp(name, "entries"))
    {
      FILE *fp;
      for (fp = list_first(fp_list); fp; fp = list_next(fp_list))
	printStart(fp, name, atts);
    }
  else
    {
      printStart(currqfp, name, atts);
    }
}

void
ei_eH(void *userData, const char *name)
{
  if (!strcmp(name, "letter"))
    {
    }
  else if (!strcmp(name, "entries"))
    {
      FILE *fp;
      for (fp = list_first(fp_list); fp; fp = list_next(fp_list))
	printEnd(fp, name);
    }
  else
    {
      printEnd(currqfp, name);
    }
}

void
expat_identity(const char *fname, const char *xml_id, FILE *outfp)
{
  char const *fnlist[2];
  fnlist[0] = fname;
  fnlist[1] = NULL;
  runexpatNSuD(i_list, fnlist, ei_sH, ei_eH, NULL, outfp);
}

void
qpnfp_setup(const char *n, const char *N)
{
  char buf[strlen(n)+strlen("01bld//articles-with-periods.xml0")];
  sprintf(buf, "01bld/%s/%s", n, "articles-with-periods.xml");
  FILE *fp = fopen(buf, "w");
  if (fp)
    {
      list_add(fp_list, fp);
      int i = 0;
      while (N[i])
	qpnfps[N[i++]-'A'] = fp;
    }
  else
    {
      fprintf(stderr, "qpnsplitx: can't write %s. Stop\n", buf);
      exit(1);
    }
}

int
main(int argc, char **argv)
{
  options(argc, argv, "");
  fp_list = list_create(LIST_SINGLE);
  qpnfp_setup("qpn-x-celest", "C");
  qpnfp_setup("qpn-x-divine", "D");
  qpnfp_setup("qpn-x-ethnic", "E");
  qpnfp_setup("qpn-x-lineag", "L");
  qpnfp_setup("qpn-x-months", "M");
  qpnfp_setup("qpn-x-object", "O");
  qpnfp_setup("qpn-x-people", "PR");
  qpnfp_setup("qpn-x-places", "AFGS");
  qpnfp_setup("qpn-x-temple", "T");
  qpnfp_setup("qpn-x-ynames", "Y");
  qpnfp_setup("qpn-x-znames", "Z");
  runexpat_omit_rp_wrap();
  expat_identity(argv[optind], NULL, stdout);
}

int
opts(int argc, char *arg)
{
  switch (argc)
    {
    default: return 1;
    }
  return 0;
}
void help(void) {}
