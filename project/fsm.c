#include <stdint.h>
#include <time.h>
#include "fsm.h"

const transition_t crossing_table[N_STATES][N_EVENTS] = {
    /*                  E_NONE              E_BUTTON           E_TIME          E_BOTH */
    [GREEN]           = {{GREEN},           {YELLOW},          {GREEN},           {YELLOW},},
    [YELLOW]          = {{YELLOW},          {YELLOW},          {RED},             {RED}},
    [RED]             = {{RED},             {RED},             {WALK},            {WALK}},
    [WALK]            = {{WALK},            {WALK},            {FLASH_DONT_WALK}, {FLASH_DONT_WALK}},
    [FLASH_DONT_WALK] = {{FLASH_DONT_WALK}, {FLASH_DONT_WALK}, {GREEN},           {GREEN}}
};

state_t fsm_next(state_t curr, event_t event) {
    /*
    Return the next state based on the current state and event.
    */
    return crossing_table[curr][event].next;
}

event_t register_event(time_t first, time_t second, uint32_t pressed, state_t curr_state, uint32_t timeout)
{   
    /*
    Parameters: time_t for first tick, time_t for second tick, and uint32_t
    for pressed switches (only one button, so only one bit should be set)
    Returns: event_t for the event that occurred based on pressed switches and time delta

    Maps pressed button and time delta to an event_t for FSM. For any state: 
    time requirements met when time delta >= timeout. If button pressed and time requirements met, return E_BOTH.
    If button pressed and time requirements not met, return E_BUTTON. If button not pressed 
    and time requirements met, return E_TIME. If button not pressed and time requirements not met, return E_NONE.
    */
    int time_delta = second - first;

    if (pressed != 0 && time_delta >= timeout) {
        return E_BOTH;
    } else if (pressed != 0 && time_delta < timeout) {
        return E_BUTTON;
    } else if (pressed == 0 && time_delta >= timeout) {
        return E_TIME;
    } else {
        return E_NONE;
    }
}
