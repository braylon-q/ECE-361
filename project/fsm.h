#pragma once
#include <time.h>
#include <stdint.h>

typedef enum {GREEN, YELLOW, RED, WALK, FLASH_DONT_WALK, N_STATES} state_t;
typedef enum {E_NONE, E_BUTTON, E_TIME, E_BOTH, N_EVENTS} event_t;
typedef enum {A_NONE, A_ENTER, A_ENTER_CLEAR} action_t;

typedef struct {state_t next; action_t action;} transition_t; //keep as structure in case extra actions are needed later.

extern const transition_t crossing_table[N_STATES][N_EVENTS];

state_t fsm_nextState(state_t curr, event_t event);
action_t fsm_nextAction(state_t curr, event_t event);

event_t register_event(time_t first, time_t second, uint32_t pressed, uint32_t timeout);