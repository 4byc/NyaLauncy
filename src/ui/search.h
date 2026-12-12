#ifndef SEARCH_H
#define SEARCH_H
// 1 if q is empty or appears in name (case ignored).
int search_match(const char *name, const char *q);
// Lets the user type a search; shows matching names live. Returns 1 with
// the text in q when done (START or OK), 0 when cancelled (q unchanged).
int search_screen(char *q, int cap, const char *const *names, int count);
#endif
