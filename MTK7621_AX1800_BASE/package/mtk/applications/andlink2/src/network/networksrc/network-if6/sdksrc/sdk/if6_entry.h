#ifndef IF6_ENTRY_H
#define IF6_ENTRY_H

 #include <stdio.h>
 #include <stdlib.h>
 #include <unistd.h>
 #include <string.h>

/************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

int if6_init(void);
int if6_start(void);
int if6_stop(void);

#ifdef __cplusplus
}
#endif

#endif

