#include "fake_pdu.h"

#include <string.h>

#include "App/ccu/pdu/pdu.h"
#include "unity.h"

static struct fake_pdu pdus[FAKE_PDU_GROUP_COUNT];
static unsigned int output_command_count;

void fake_pdu_reset(void)
{
    memset(pdus, 0, sizeof(pdus));
    output_command_count = 0U;
}

struct fake_pdu *fake_pdu_at(uint8_t pdu_idx)
{
    TEST_ASSERT_LESS_THAN_UINT8(FAKE_PDU_GROUP_COUNT, pdu_idx);
    return &pdus[pdu_idx];
}

void fake_pdu_set_voltage_feedback(uint8_t pdu_idx, uint16_t voltage_0d1v)
{
    struct fake_pdu *pdu = fake_pdu_at(pdu_idx);
    pdu->voltage_feedback_0d1v = voltage_0d1v;
    pdu->voltage_feedback_valid = true;
}

unsigned int fake_pdu_output_command_count(void)
{
    return output_command_count;
}

bool device_pdu_get_power_state(uint8_t pdu_idx)
{
    return fake_pdu_at(pdu_idx)->powered;
}

bool device_pdu_is_available(uint8_t pdu_idx)
{
    return fake_pdu_at(pdu_idx)->available;
}

bool device_pdu_set_power_state(uint8_t pdu_idx, bool power_on)
{
    fake_pdu_at(pdu_idx)->power_on_requested = power_on;
    return true;
}

bool device_pdu_set_output_vol(uint8_t pdu_idx, uint16_t target_voltage_0d1v)
{
    fake_pdu_at(pdu_idx)->voltage_requested_0d1v = target_voltage_0d1v;
    ++output_command_count;
    return true;
}

bool device_pdu_get_output_vol(uint8_t pdu_idx, uint16_t *voltage_0d1v)
{
    const struct fake_pdu *pdu = fake_pdu_at(pdu_idx);
    if (voltage_0d1v == NULL || !pdu->voltage_feedback_valid)
    {
        return false;
    }

    *voltage_0d1v = pdu->voltage_feedback_0d1v;
    return true;
}

bool device_pdu_set_output_cur(uint8_t pdu_idx, uint32_t total_current_0d1a)
{
    fake_pdu_at(pdu_idx)->current_requested_0d1a = total_current_0d1a;
    ++output_command_count;
    return true;
}

bool device_pdu_set_output_state(uint8_t pdu_idx, bool enable)
{
    fake_pdu_at(pdu_idx)->output_enable_requested = enable;
    ++output_command_count;
    return true;
}

bool device_pdu_get_output_state(uint8_t pdu_idx)
{
    return fake_pdu_at(pdu_idx)->output_state;
}
