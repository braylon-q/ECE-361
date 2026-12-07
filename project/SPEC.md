# SPEC: Pedestrian Crossing

Device type C (pedestrian crossing), key K3 (BST), S4 (hash table, separate chaining), Q1 (time-window report).

## 1. Overview

The first mode runs the program with an input scenario file, outputting in the following format:
    <timestamp> <state> <temp> <relative humidity> <switches> <pressed (rising edge> <led outputs> <status>
While adding --report t0 t1 to the end runs in report mode, only displaying a timestamp, state, temperature and relative humidity. 

```
./crossing scenario.txt                  # prints one trace line per tick
./crossing scenario.txt --report t0 t1   # prints only the report
```

Module map:

| File | Responsibility |
|---|---|
| `sensor.[ch]` | Holds structure reading_t and converts temperature and RH values.  |
| `fsm.[ch]` | Finite state machine: transition table, enumeration type definitions, transition return functions and event decoding. |
| `store.[ch]` | Binary search tree and related accessing functions,  as well as store_t and record_t.  |
| `aux.[ch]` | Hash Table and related accessing functions; all types here are opaque. |
| `report.[ch]` | Report output function and helper functions, as well as scenario_t  |
| `main.c` | Program entry point:  handles the hardware emulation and integrates external files. |

---

## 2. State machine (`fsm.[ch]`)

### 2.1 States

| State | Traffic | Pedestrian | Duration (ticks) |
|---|---|---|---|
| GREEN (initial) | green | waits | at least 30, then ends on request  |
| YELLOW | yellow | waits | 4  |
| RED | red | not yet released | 2 |
| WALK | red | walk | 10 (+5 if icy or too hot)  |
| FLASH_DONT_WALK | red | clear the road | 12 (+5 if icy or too hot)  |

### 2.2 Events

| Event | Meaning |
|---|---|
| `E_NONE` | Neither a timeout has been met or button has been pressed.  |
| `E_BUTTON` | A button has been pressed since entering GREEN state. |
| `E_TIME` | Current state's timeout has elapsed. |
| `E_BOTH` | Both a button has been pressed since entering GREEN state and current state's timeout has elapsed. |

Events are produced inside of `fsm.c`. The primary reason for this is simply clutter. Main already has many helper functions and other things it has to handle, while the FSM module is relatively empty. Adding event production here cleans up `main.c` slightly. It also is more logical to handle FSM duties inside of its module if possible, rather than giving them to main.

### 2.3 Transition table

Outputs (LEDs, RGB, status bits) depend only on the current state, so the action column is merely for organization and requirement purposes. 

| State | Event | Next state | Action |
|---|---|---|---|
| GREEN | E_NONE | GREEN | none |
| GREEN | E_BUTTON | GREEN | none |
| GREEN | E_TIME | GREEN | none |
| GREEN | E_BOTH | YELLOW | enter state, clear pending request |
| YELLOW | E_NONE | YELLOW | none |
| YELLOW | E_BUTTON | YELLOW | none |
| YELLOW | E_TIME | RED | enter state |
| YELLOW | E_BOTH | RED | enter state |
| RED | E_NONE | RED | none |
| RED | E_BUTTON | RED | none |
| RED | E_TIME | WALK | enter state |
| RED | E_BOTH | WALK | enter state |
| WALK | E_NONE | WALK | none |
| WALK | E_BUTTON | WALK | none |
| WALK | E_TIME | FLASH_DONT_WALK | enter state |
| WALK | E_BOTH | FLASH_DONT_WALK | enter state |
| FLASH_DONT_WALK | E_NONE | FLASH_DONT_WALK | none |
| FLASH_DONT_WALK | E_BUTTON | FLASH_DONT_WALK | none |
| FLASH_DONT_WALK | E_TIME | GREEN | enter state |
| FLASH_DONT_WALK | E_BOTH | GREEN | enter state |

"Enter state" means: restart the state timer, look up the new state's timeout, and count the entry in the hash table.
"Clear pending request" means: reset crosswalk button tracker, change status "request received" bit.

### 2.4 Diagram


![State machine diagram](361_FSM.png)

### 2.5 Decisions where a rule was silent


| # | Question | Your decision | Why |
|---|---|---|---|
| 1 | Button pressed during WALK | Nothing. | Walk is already occuring, so there is no need to queue another walk. |
| 2 | Temperature crosses 3.0 °C in the middle of WALK or FLASH | Icy condition is checked once, when the state is entered. | Crossing the boundry in th e middle of a walk likely means no ice has built up yet, so no need for the extended time. |
| 3 | Button pressed before 30 ticks of green | The press is remembered and GREEN ends at tick 30. | Someone standing at the crosswalk while traffic is moving will want to walk when ready; not remembering the press would require them to press it again, with no indication of when to do so. |
| 4 | Button pressed in YELLOW, RED, WALK, or FLASH | Ignored, never queued. | The walk sequence is static;  we do not need to look for another walk sequence while one is occuring. |
| 5 | Does the 30-tick clock restart each time GREEN is entered? | Yes | Traffic requires at least 30 ticks of green, every time the light starts. |
| 6 | Is a held button one press or many? | 1 | 1 press still queue's the walk; multiple presses do not add anything to the walk cycle. |
| 7 | Is "at or below 3.0 °C" icy, or only below? Which side of the threshold is which? | At or below. Below 3 °C is icy. | "Freezing" temperatures happen at 0 °C. Below 3 is where  |
| 8 | Is there any humidity threshold? | None. | Humidity will not change walking conditions. |
| 9 | Device type C mentions temperature and humidity "safety interlocks," but the rules give no range. Is there one? | No "safety interlocks," but an upper limit does exist. | Traffic lights need to operate under all conditions. Halting operations would only make things  unsafe. The upper limit has been added as a check on sensor stability. A sensor reading of >48 °C is likely invalid, so we assume the worst case scenario and add time to the walking periods. |
| 10 | Does the FLASH crosswalk LED blink, and at what rate? | Yes - 0.5Hz | A blinking FLASH indicates it's time to clear the road. 0.5Hz is chosen for ease of use, as the blinking can be directly mapped to tick changes. |
| 11 | Exit code when the report window is empty or t0 > t1 | -1 from `report.c`, 1 from `main.c`.  | Tried to access an invalid range of times, so exit with an error. |
| 12 | A scenario row with a bad format, or ticks out of order | Scenario loading stopped | A bad input is an error. |

---

## 3. Sensor (`sensor.[ch]`)

- Functions, types:
  - int sensor_read(uint32_t *base, reading_t *fill)
  - structure reading_t: timestamp, temperature, humidity.
  
- Sensor values here are rounded with roundf() to allow for negative temperature rounding. Prior to this, only positive values would round properly.

---

## 4. Time

- Type and representation: `time_t`, seconds since 1 January 1970 00:00:00 UTC.
- Clock: starts at the scenario's start time and advances 1 second per tick. Clock lives in `main.c`, advanced by one second for every loop iteration, continuing until it reaches a tick in the scenario file, at which point the rest of the code is executed for that tick.
- Printing: `gmtime()` + `strftime()`, format `%Y-%m-%d %H:%M:%S`, all UTC.
- Durations: differences between timestamps, in seconds.

### The 2038 question

**What would happen to your device on 19 January 2038 if `time_t` were 32 bits?**

If time_t were 32 bits (and still signed), at  03:14:08 in the morning, time_t would roll over to the lowest signed 32-bit integer value, -2,147,483,648. Since time is measured relative to 1 January 1970 at 00:00:00 UTC, this means time would read out as December 13, 1901 at roughly 09:00 PM UTC. Obviously, this would be bad, as any time-based calculations would be completely incorrect. Fortunately, 64 bit time_t will take nearly 300 billion years to roll over.

---

## 5. Store (`store.[ch]`)

### 5.1 `record_t`

**Contains:**
- The reading type from sensor.h (timestamp, temp and rh)
- An integer representing the current state
- the 32-bit status word, packed by `packup.c`

### 5.2 `record_compare`

Compares first by state then by timestamp, making use of if-else chain ordering. It then returns a traverse_t type (RIGHT, LEFT, ERROR) to feed input back to its caller, and simplifies the logic inside of store_insert(). Returns ERROR state for a bad input or two timestamps are identical (not possible under proper operation.

### 5.3 What does an in-order walk give you?

An in-order walk returns states left-to-right in the binary search tree. For this project, states are first ordered by state number, then by timestamp. This means an in-order walk will start at the lowest index state and lowest timestamp, then work up in timestamps before moving to the next state.

### 5.4 Interface and ownership

| Function | Purpose | 
|---|---|
| `store_create` | Create BST | 
| `store_insert` | Insert new key | 
| `store_find` | Find key given state and timestamp | 
| `store_walk` | In-order tree walk | 
| `store_count` | Number of nodes in tree | 
| `store_height` | height of longest tree branch | 
| `store_destroy` | Free's memory related to store. | 

`main` allocates each record, while store owns/destroys it. On a failed insert the caller free's it.

---

## 6. Hash table (`aux.[ch]`)

- Maps: state to (number of entries, total ticks spent). 
- Buckets: exactly 3.
- Hash function: State % nbuckets, or state % 3. This was chosen as a the base hash function, but kept for final version as an efficient one. Either way two states will have to share a bin given the specified 3 buckets. 
- States GREEN and WALK share a bucket, as well as YELLOW and FLASH_DONT_WALK

| Function | Purpose | 
|---|---|
| `aux_createTable` | Creates hash table |
| `aux_addState`| Adds state to hash table or  increments state count | 
| `aux_findState`| finds state in hash table |
| `aux_visit`| visits every entry with callback function support | 
| `aux_destroyHt` | free's hash table and related data |
| `aux_size` | count of nodes in hash table |
| `aux_addStateTicks` | Updates total ticks in given state |

---

## 7. Report (`report.[ch]`)

The exact definition of the report:

- Inputs: `t0`, `t1` as Unix timestamps; both ends inclusive. BST store_t. Output file for writing.
- Selects: Every record with `t0 <= timestamp <= t1`
- Order: By timestamp with qsort.
- Line format: 2026-10-06 08:00:28 state=GREEN temp=12.0 rh=70.0.
- `t0 > t1`: Invalid time window.
- No readings in the window: No readings in time window.
- Output stream and exit code: stdout (via main), exit code: 0 upon success, -1 upon failure. `main.c` latches this to 1 for any failure or 0 for success.
- Store access: Through `store.h` only.

---

## 8. Status word

One `uint32_t`, packed and unpacked with `get_field` , `set_field` and `pack_status`. Unused bits are 0.

| Field | Bits | Width |
|---|---|---|
| state | 0 to 2 | 3 |
| `TRAFFIC_GREEN` | 3 | 1 |
| `TRAFFIC_YELLOW` | 4 | 1 |
| `TRAFFIC_RED` | 5 | 1 |
| `WALK` | 6 | 1 |
| crossing requested | 7 | 1 |
| unused | 8 to 31 | 24 |

Packaging has been refactored into `packup.[ch]`, which allows for separate testing of the packaging functions.

---

## 9. Outputs

### 9.1 LEDs

LEDs: bit 0 - green, bit 1 - yellow, bit 2 - red.
| State | Hex Register Value |
|---|---|
| GREEN | 0x1|
| YELLOW | 0x2|
| RED | 0x4|
| WALK | 0xC|
| FLASH_DONT_WALK| 0xC / 0x4, alternating| 


### 9.2 RGB LED

| State | Color (R, G, B) |
|---|---|
| GREEN | (0, 255, 0) |
| YELLOW | (255, 255, 0) |
| RED | (255, 0, 0) |
| WALK | (255, 255, 255) |
| FLASH_DONT_WALK | (255, 165, 0) |

### 9.3 Trace line

```
Regular:
2026-10-06 08:00:00 state=GREEN temp=12.0 rh=70.0 switches=0x0 pressed=0x0 leds=0x1 status=0x8

Report:
2026-10-06 08:00:29 state=GREEN temp=12.0 rh=70.0

```


---

## 10. Scenario files

Format: first non-comment line `start <unix time>`, then `tick temp rh switches_hex` rows. NOTE: All scenarios except for report live in scenarios/ and expected/; report has its own folder for its special outputting: report_in/ and report_out/ 

| # | File | What it shows | Expected file |
|---|---|---|---|
| 1 | normal.txt | Normal operation | normal.txt |
| 2 | every_state.txt | Every state at least twice, hash table totals add up to run length | every_state.txt |
| 3 | thresholds.txt | Each threshold at exactly its value | thresholds.txt |
| 4 | rule3.txt | Rule 3 happens, device responds, situation clears | rule3.txt |
| 5 | unexpected_input.txt | Switch changes outside of GREEN state | unexpected_input.txt |
| 6 | report.txt | Report, 30+ readings, special cases | report_normal.txt, report_invalidTime.txt, report_outofRange.txt |
| 7 | midnight.txt | Starts at 23:59:40 and crosses midnight | midnight.txt |

---

## 11. Tests

- How to run: `make test`; each unit ends with summary line, then runs regression tests.
- Build flags: `gcc -std=c11 -Wall -Wextra`, no warnings.

| Area | Test file | What it covers |
|---|---|---|
| `record_compare` | test_record_compare.c | same state different time; different state same time; equal |
| clock | test_clock.c | start time; +59 s; 23:59:59 to 00:00:00; 28 Feb 2027 to 1 Mar |
| store | test_store.c | empty insert; find present and absent; walk order; count and height after 1, 2, 100; destroy empty |
| aux | test_aux.c | never-inserted lookup; two states in a bucket; update; destroy with chains |
| report | test_report.c | empty window; t0 > t1; reading at t0; reading at t1; window before first reading |
| status word | test_packup.c | pack then unpack; unused bits 0 |
| sensor | test_sensor.c | 0 °C; 100 °C; 3.0 °C |
| scenarios | regress.sh | the seven above, each diffed against its expected file |

---

## 12. Design discussion

### 12.1 The given states: defend or criticize

The states I was given make sense and cover standard traffic light operation. Traffic green, yellow, and red represent the three states of the light, but walk and flash_dont_walk are needed as well. The walk sign must have it's own state; walkers released at the moment a light turns red are subject to cars still moving through the intersection. A flashing sign is needed as well, so pedestrians know when to clear the road. There are no states I would add or remove, although I do believe the actions are uneccessary, considering all behavior can be derived directly from the states.

### 12.2 Separate chaining versus an alternative

Separate chaining allows for multiple nodes at one location. An insert takes two pointer writes, one from bin -> new key and one for new key -> old key and a malloc(). A lookup/update requires bin decoding and list walk, being more expensive the longer the chain. Deleting requires two pointer writes and a free(). The size (# nodes) requires walking every list at every bin, and takes significantly more time than linear probing. Linear probing is quicker to insert the first time, but more spots filled means more probes and more time to insert. A lookup/update requires requires bin decoding and probing, which can be faster for small datasets and longer for large ones, having to probe well past original bin. The size/walk is relatively quick, needing to only walk the length of the bin array and count nodes. Deleting requires finding the key and then inserting a tombstone which can be replaced with new data. Overall: Separate chaining is more versitile and ensures the hash table can become as big as is needed, even if there is a computational hit. Most instructions will take longer due to multiple pointers and list walks compared to linear probing. Linear probing is at its best for small datasets, as it can't hold much data and filled bins can require long walks to look for tombstones / probe for late inserts. 


## 13. Known limitations

- Crossing requests at the state transition from GREEN->YELLOW are not reported in status word.