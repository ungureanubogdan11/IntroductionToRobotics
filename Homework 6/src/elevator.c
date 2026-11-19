#include "elevator.h"
#include "hardware.h"
#include "esp_log.h"
#include <stddef.h>

typedef enum { OPEN, CLOSING, MOVING, OPENING, FAULT } State;
static const char *const names[] = {
    "DOORS_OPEN", "DOORS_CLOSING", "MOVING", "DOORS_OPENING", "FAULT"
};
static const char *TAG = "ELEVATOR";
enum { CLOSE_MS = 1400, TRAVEL_MS = 2000, OPENING_MS = 1200,
       DWELL_MS = 1500, HOLD_MS = 4000 };

static State state, paused_state;
static int floor_now = 1, direction = 1, destination;
static unsigned pending;
static int64_t began, paused_elapsed, open_time;

typedef struct { unsigned hz, ms; } Note;

static const Note opening[] = {
    {2200, 180}, {0, 60}, {2800, 220}, {0, 0}
};

static const Note closing[] = {
    {3000, 220}, {0, 90}, {3000, 220}, {0, 0}
};

static const Note travel[] = {
    {3000, 300}, {0, 0}
};

static const Note arrival[] = {
    {2400, 160}, {0, 70}, {3000, 240}, {0, 100},
    {2200, 180}, {0, 60}, {2800, 220}, {0, 0}
};

static const Note alarm[] = {
    {3000, 250}, {0, 80}, {2000, 250}, {0, 0}
};
static const Note *next_note;
static int64_t note_at;

static void play(const Note *notes, int64_t now)
{
    next_note = notes;
    note_at = now;
}

static void update_sound(int64_t now)
{
    if (!next_note || now < note_at) return;
    buzzer_frequency(next_note->hz);
    if (next_note->ms == 0) {
        next_note = NULL;
    } else {
        note_at = now + next_note->ms;
        ++next_note;
    }
}

static unsigned floor_bit(int floor)
{
    return 1u << (floor - 1);
}

static void requests_changed(void)
{
    char list[] = "[     ]";
    int used = 1;
    for (int f = 1; f <= FLOOR_COUNT; ++f) {
        if (pending & floor_bit(f)) {
            if (used > 1) list[used++] = ',';
            list[used++] = (char)('0' + f);
        }
    }
    list[used++] = ']';
    list[used] = '\0';
    ESP_LOGI(TAG, "Requested floors %s", list);
    show_requests(pending);
}

static void enter(State next, int64_t now)
{
    state = next;
    began = now;
    ESP_LOGI(TAG, "State %s", names[next]);
}

static int next_in_direction(int step)
{
    for (int f = floor_now + step; f >= 1 && f <= FLOOR_COUNT; f += step) {
        if (pending & floor_bit(f)) return f;
    }
    return 0;
}

static void select_destination(int floor)
{
    if (floor != destination) {
        destination = floor;
        ESP_LOGI(TAG, "Destination floor %d", floor);
    }
}

static void start_closing(int64_t now)
{
    int next = next_in_direction(direction);
    if (!next) {
        direction = -direction;
        next = next_in_direction(direction);
    }
    select_destination(next);
    enter(CLOSING, now);
    play(closing, now);
}

static void finish_opening(int64_t now)
{
    if (pending & floor_bit(floor_now)) {
        pending &= ~floor_bit(floor_now);
        ESP_LOGI(TAG, "Completed floor %d", floor_now);
        requests_changed();
    }
    destination = 0;
    open_time = DWELL_MS;
    enter(OPEN, now);
}

static void request_floor(int floor)
{
    if (state == FAULT || (state == OPEN && floor == floor_now)) {
        ESP_LOGI(TAG, "Ignored floor %d in %s", floor, names[state]);
        return;
    }
    unsigned bit = floor_bit(floor);
    if (pending & bit) {
        ESP_LOGI(TAG, "Duplicate floor %d", floor);
        return;
    }
    pending |= bit;
    ESP_LOGI(TAG, "New request for floor %d", floor);
    requests_changed();
    if (state == MOVING || state == CLOSING) {
        select_destination(next_in_direction(direction));
    }
}

static void toggle_fault(int64_t now)
{
    if (state == FAULT) {
        ESP_LOGW(TAG, "Manual reset at last reached floor %d", floor_now);
        enter(paused_state, now - paused_elapsed);
        next_note = NULL;
        buzzer_frequency(0);
        return;
    }
    paused_state = state;
    paused_elapsed = now - began;
    enter(FAULT, now);
    ESP_LOGW(TAG, "Emergency stop; requests retained");
    play(alarm, now);
}

void elevator_event(ButtonEvent event, int64_t now)
{
    if (event >= REQUEST_1 && event <= REQUEST_3) {
        request_floor((int)event);
    } else if (event == EMERGENCY_HOLD) {
        toggle_fault(now);
    } else if (event == DOOR_TAP) {
        if (state == OPEN) {
            began = now;
            open_time = HOLD_MS;
            ESP_LOGI(TAG, "Holding doors for %d ms", HOLD_MS);
        } else if (state == CLOSING) {
            destination = 0;
            enter(OPENING, now);
            play(opening, now);
        } else {
            ESP_LOGI(TAG, "Door tap ignored in %s", names[state]);
        }
    }
}

static void update_indicators(int64_t elapsed)
{
    static int previous_floor, previous_point = -1, previous_movement = -1;
    bool moving = state == MOVING && (elapsed / 250) % 2 == 0;
    bool point = state == OPEN ||
                 ((state == OPENING || state == CLOSING) && (elapsed / 350) % 2 == 0) ||
                 (state == FAULT && (elapsed / 100) % 2 == 0);
    if (floor_now != previous_floor || point != previous_point) {
        show_floor(floor_now, point);
        previous_floor = floor_now;
        previous_point = point;
    }
    if (moving != previous_movement) {
        show_movement(moving);
        previous_movement = moving;
    }
}

void elevator_start(int64_t now)
{
    ESP_LOGI(TAG, "Initialized at floor %d", floor_now);
    enter(OPEN, now);
    requests_changed();
    update_indicators(0);
}

void elevator_tick(int64_t now)
{
    int64_t elapsed = now - began;
    switch (state) {
    case OPEN:
        if (pending && elapsed >= open_time) start_closing(now);
        break;
    case CLOSING:
        if (elapsed >= CLOSE_MS) {
            enter(MOVING, now);
            play(travel, now);
        }
        break;
    case MOVING:
        if (elapsed >= TRAVEL_MS) {
            floor_now += direction;
            ESP_LOGI(TAG, "Reached floor %d", floor_now);
            if (pending & floor_bit(floor_now)) {
                ESP_LOGI(TAG, "Arrived at requested floor %d", floor_now);
                enter(OPENING, now);
                play(arrival, now);
            } else {
                began = now;
                play(travel, now);
            }
        }
        break;
    case OPENING:
        if (elapsed >= OPENING_MS) {
            finish_opening(now);
        }
        break;
    case FAULT:
        if (!next_note && now >= note_at + 1000) play(alarm, now);
        break;
    }
    update_indicators(now - began);
    update_sound(now);
}
