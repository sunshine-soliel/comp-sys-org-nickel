#include "status.h"
#include "bits.h"

uint32_t status_pack(status_t s)
{
    uint32_t word = 0;   // start from all zeros, so unused bits stay 0

    // set_field trims each value to its width, so a bad state can't spill
    // into the MAGNETRON bit
    word = set_field(word, STATUS_STATE_POS, STATUS_STATE_WIDTH, (uint32_t)s.state);
    word = set_field(word, STATUS_MAGNETRON_POS, STATUS_MAGNETRON_WIDTH, s.magnetron ? 1u : 0u);
    word = set_field(word, STATUS_LAMP_POS, STATUS_LAMP_WIDTH, s.lamp ? 1u : 0u);
    word = set_field(word, STATUS_TIME_LEFT_POS, STATUS_TIME_LEFT_WIDTH, s.time_left ? 1u : 0u);
    return word;
}

status_t status_unpack(uint32_t word)
{
    status_t s;

    s.state     = (fsm_state_t)get_field(word, STATUS_STATE_POS, STATUS_STATE_WIDTH);
    s.magnetron = get_field(word, STATUS_MAGNETRON_POS, STATUS_MAGNETRON_WIDTH) != 0;
    s.lamp      = get_field(word, STATUS_LAMP_POS, STATUS_LAMP_WIDTH) != 0;
    s.time_left = get_field(word, STATUS_TIME_LEFT_POS, STATUS_TIME_LEFT_WIDTH) != 0;
    return s;
}
