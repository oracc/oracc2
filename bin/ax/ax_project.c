#include <oraccsys.h>

char *
xpd_00lib_n(void)
{
  char *cfg = "00lib/subconfig.xml";
  if (access(cfg, R_OK))
    {
      cfg = "00lib/config.xml";
      if (access(cfg, R_OK))
	return NULL;
    }
  char *cfgxml = (char*)slurp("xpd_00lib_n", cfg, NULL);
  char *n = strstr(cfgxml, "n=\"");
  char *project = NULL;
  if (n && n > cfgxml && isspace(n[-1]))
    {
      n += 3;
      char *p = n;
      n = strchr(n, '"');
      if (n)
	{
	  *n = '\0';
	  project = strdup(p);
	}
    }
  free(cfgxml);
  return project;
}
