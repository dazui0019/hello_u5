#include "fake_par.h"

#include "App/ccu/pwr_alloc/power_allocation_port_bsp.h"
#include "unity.h"

static bool feedback_closed;
static bool close_requested;

void fake_par_reset(void)
{
    feedback_closed = false;
    close_requested = false;
}

void fake_par_set_closed_feedback(bool closed)
{
    feedback_closed = closed;
}

bool fake_par_close_requested(void)
{
    return close_requested;
}

uint8_t power_alloc_set_par_contactor(uint8_t idx, uint8_t close)
{
    TEST_ASSERT_EQUAL_UINT8(0U, idx);
    close_requested = (close != 0U);
    return 1U;
}

uint8_t power_alloc_read_par_feedback(uint8_t idx)
{
    TEST_ASSERT_EQUAL_UINT8(0U, idx);
    return feedback_closed;
}
