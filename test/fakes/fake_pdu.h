#ifndef TEST_FAKE_PDU_H
#define TEST_FAKE_PDU_H

#include <stdbool.h>
#include <stdint.h>

#define FAKE_PDU_GROUP_COUNT 2U

struct fake_pdu
{
    /* Feedback controlled by the test. */
    bool powered;
    bool available;
    bool output_state;
    bool voltage_feedback_valid;
    uint16_t voltage_feedback_0d1v;

    /* Commands recorded by the fake. */
    bool power_on_requested;
    bool output_enable_requested;
    uint16_t voltage_requested_0d1v;
    uint32_t current_requested_0d1a;
};

void fake_pdu_reset(void);
struct fake_pdu *fake_pdu_at(uint8_t pdu_idx);
void fake_pdu_set_voltage_feedback(uint8_t pdu_idx, uint16_t voltage_0d1v);
unsigned int fake_pdu_output_command_count(void);

#endif /* TEST_FAKE_PDU_H */
