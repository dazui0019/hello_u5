#ifndef TEST_FAKE_PAR_H
#define TEST_FAKE_PAR_H

#include <stdbool.h>

void fake_par_reset(void);
void fake_par_set_closed_feedback(bool closed);
bool fake_par_close_requested(void);

#endif /* TEST_FAKE_PAR_H */
