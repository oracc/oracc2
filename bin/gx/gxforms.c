#include <oraccsys.h>

const char *logfile;

int trace = 1;

Hash *h_file_lines = NULL;
Hash *h_fixt_lines = NULL;

char **curr_lines = NULL;
char **fixt_lines = NULL;

int
set_up_file_line(char *f, char *l)
{
  curr_lines = hash_find(h_file_lines, (uccp)f);
  if (!curr_lines)
    {
      if (hash_exists(h_file_lines, (uccp)f))
	return -1;
      else
	{
	  char *mem;
	  size_t nlines;
	  curr_lines = (char**)loadfile_lines3((uccp)f, &nlines, (unsigned char**)&mem);
	  if (curr_lines)
	    {
	      hash_add(h_file_lines, (uccp)strdup(f), curr_lines);
	      fixt_lines = calloc(nlines, sizeof(char*));
	      hash_add(h_fixt_lines, (uccp)strdup(f), fixt_lines);
	      return atoi(l)-1;
	    }
	  else
	    {
	      hash_add(h_file_lines, (uccp)strdup(f), NULL);
	      return -1;
	    }
	}
    }
  else
    {
      fixt_lines = hash_find(h_fixt_lines, (uccp)f);
      return atoi(l)-1;
    }
}

int
m_alt_shouldbe_pri(char *r, char **a1p, char **a2p)
{
  char *s = strstr(r, "alt base ");
  if (s)
    {
      char *a1 = s + strlen("alt base ");
      s = a1+1;
      while (*s && !isspace(*s))
	++s;
      if (*s && !strncmp(s, " should be primary ", strlen(" should be primary ")))
	{
	  *s = '\0';
	  s += strlen(" should be primary ");
	  char *a2 = s;
	  s = a2+1;
	  while (*s && !isspace(*s))
	    ++s;
	  if (!*s)
	    {
	      *a1p = a1;
	      *a2p = a2;
	      return 1;
	    }
	}
    }
  return 0;
}

int
m_base_not_in_bases(char*r)
{
  if (strstr(r, ": base ") && strstr(r, " not found in bases"))
    return 1;
  return 0;
}

int
m_foba_shouldbe(char *r, char **a1p, char **a2p)
{
  char *s = strstr(r, ": form base ");
  if (s)
    {
      char *a1 = s + strlen(": form base ");
      s = a1+1;
      while (*s && !isspace(*s))
	++s;
      if (*s && !strncmp(s, " should be ", strlen(" should be ")))
	{
	  *s = '\0';
	  s += strlen(" should be ");
	  char *a2 = s;
	  s = a2+1;
	  while (*s && !isspace(*s))
	    ++s;
	  if (!*s)
	    {
	      *a1p = a1;
	      *a2p = a2;
	      return 1;
	    }
	}
    }
  return 0;
}

void
x_fix_base(char *f, char *l, char *from, char *to)
{
  int ln = set_up_file_line(f, l);
  if (ln >= 0)
    {
      char *lp = curr_lines[ln];
      char buf[strlen(from)+2];
      sprintf(buf, "/%s", from);
      char *base = strstr(lp, buf);
      if (base)
	{
	  fixt_lines[ln] = malloc(strlen(curr_lines[ln]) + strlen(to) + 1);
	  int pre = base - curr_lines[ln] + 1;
	  strncpy(fixt_lines[ln], curr_lines[ln], pre);
	  strcpy(&fixt_lines[ln][pre], to);
	  strcpy(&fixt_lines[ln][pre+strlen(to)], &curr_lines[ln][pre+strlen(from)]);
	  if (trace)
	    fprintf(stderr, "<<%s\n>>%s\n", curr_lines[ln], fixt_lines[ln]);
	}
      else
	{
	  fprintf(stderr, "%s:%d: failed to find %s\n", f, ln, buf);
	}
    }
}

void
do_line(char *f, char *l, char *r)
{
  char *arg1, *arg2;
  if (m_alt_shouldbe_pri(r, &arg1, &arg2))
    x_fix_base(f, l, arg1, arg2);
  else if (m_foba_shouldbe(r, &arg1, &arg2))
    x_fix_base(f, l, arg1, arg2);
  else if (m_base_not_in_bases(r))
    ; /* needs manual review */
  else
    fprintf(stderr, "no rule: %s\n", r);
}

void
outputs(void)
{
  const char **ff = hash_keys(h_file_lines);
  int i;
  for (i = 0; ff[i]; ++i)
    {
      curr_lines = hash_find(h_file_lines, (uccp)ff[i]);
      if (curr_lines)
	{
	  char outfn[strlen(ff[i])+5];
	  sprintf(outfn, "%s.fix", ff[i]);
	  FILE *outfp = fopen(outfn, "w");
	  if (outfp)
	    {
	      fprintf(stderr, "gxforms: outputting %s\n", outfn);
	      fixt_lines = hash_find(h_fixt_lines, (uccp)ff[i]);
	      int j;
	      for (j = 0; curr_lines[j]; ++j)
		{
		  if (fixt_lines[j])
		    fputs(fixt_lines[j], outfp);
		  else
		    fputs(curr_lines[j], outfp);
		  fputc('\n', outfp);
		}
	    }
	  else
	    fprintf(stderr, "gxforms: can't save %s\n", outfn);
	}
    }
}

int
main(int argc, char * const *argv)
{
  options(argc, argv, "l:");
  if (!logfile)
    {
      fprintf(stderr, "gxforms: must give log file with -l arg\n");
      exit(1);
    }
  FILE *lfp = fopen(logfile, "r");
  if (!lfp)
    {
      fprintf(stderr, "gxforms: failed to open log file %s\n", logfile);
      exit(1);
    }

  h_file_lines = hash_create(1);
  h_fixt_lines = hash_create(1);
  char *lp;
  while ((lp = (char*)loadoneline(lfp, NULL)))
    {
      char *colon = strchr((ccp)lp, ':');
      if (colon)
	{
	  char *file = lp;
	  *colon++ = '\0';
	  if (isdigit(*colon))
	    {
	      char *line = colon++;
	      while (*colon && isdigit(*colon))
		++colon;
	      if (':' == *colon)
		{
		  *colon++ = '\0';
		  char *rest = colon;
		  /*fprintf(stdout, "gxforms: file=%s; line=%s; rest=%s\n", file, line, rest);*/
		  do_line(file, line, rest);
		}
	    }
	}
    }
  outputs();
}

int opts(int och, const char *oarg)
{
  switch (och)
    {
    case 'l':
      logfile = oarg;
      break;
    default:
      return 1;
    }
  return 0;
}

void help(void){}
