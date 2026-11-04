#include <Arduino.h>

const int button_pin = 21;
const int led_pin = 18;
const int builtin_led = 2;

volatile bool button_event = false;
bool bled_state = LOW;
bool led_state = LOW;
bool button_state = HIGH;
unsigned long prev_bled_time = 0;
unsigned long prev_led_time;
const unsigned long bled_blink_time = 500;
const unsigned long led_blink_time = 500;

int prev = 0;
bool last_state = false;
unsigned long debounce_delay = 30;

unsigned long prev_debounce = 0;
int last_reading = 0;

unsigned long press_start_time = 0;
const unsigned long long_press_time = 1000;
bool long_press = 0;
bool skip_button_off = 0;

int count_interrupts = 0;
int count_valid_presses = 0;

enum LampMode {
  MODE_OFF = 0,
  MODE_DIM,
  MODE_MEDIUM,
  MODE_FULL,
  MODE_BLINK
};
const int MODE_COUNT = 5;

int lamp_state = MODE_OFF;


void IRAM_ATTR handleButtonInterrupt() {
  button_event = true;
}


void setup() {
  pinMode(builtin_led, OUTPUT);
  pinMode(button_pin, INPUT_PULLUP);
  pinMode(led_pin, OUTPUT);
  digitalWrite(led_pin, led_state);

  Serial.begin(115200);
  Serial.println("Initial state: 0");

  attachInterrupt(
    digitalPinToInterrupt(button_pin),
    handleButtonInterrupt,
    FALLING
  );
}



void state_change() {
  Serial.print("Current state: ");
  Serial.println(lamp_state);

  if(lamp_state == MODE_OFF) {
    analogWrite(led_pin, 0);
  }
  else if(lamp_state == MODE_DIM) {
    analogWrite(led_pin, 64);
  }
  else if(lamp_state == MODE_MEDIUM) {
    analogWrite(led_pin, 128);
  }
  else if(lamp_state == MODE_FULL) {
    analogWrite(led_pin, 255);
  }
  else if(lamp_state == MODE_BLINK) {
    analogWrite(led_pin, 255);
    led_state = 1;
    prev_led_time = millis();
  }
}

void handle_heartbeat(const unsigned long current_time) {

  if(current_time - prev_bled_time >= bled_blink_time) {
    bled_state = !bled_state;
    digitalWrite(builtin_led, bled_state);
    prev_bled_time = current_time;
  }
}

void handle_blink(const unsigned long current_time) {

  if(lamp_state != MODE_BLINK) return;

  if(current_time - prev_led_time >= led_blink_time) {
    led_state = !led_state;
    analogWrite(led_pin, led_state * 255);
    prev_led_time = current_time;
  }
}

void handle_button_press(const unsigned long current_time) {

  // vars for treating button bouncing edge case (see documentation)
  static bool tracking_press = false;
  static unsigned long tracking_start = 0;
  const unsigned long max_tracking_time = 3000;

  if(button_event) {
    button_event = 0;
    count_interrupts++;
    if(!tracking_press) {
      tracking_press = true;
      tracking_start = millis();
    }
  }

  // logic for button bouncing edge case (see documentation)
  if(tracking_press && current_time - tracking_start >= max_tracking_time) { // track a press for max 3s
    tracking_press = 0;
    button_state = HIGH;
    return;
  }

  if(tracking_press) {

    const int reading = digitalRead(button_pin);

    if(reading != last_reading) {
      prev_debounce = current_time;
    }

    if(current_time - prev_debounce >= debounce_delay) {
      
      if(reading != button_state) {
        button_state = reading;

        if(button_state == LOW) { // confirmed press
          count_valid_presses++;
          press_start_time = current_time; // start timing press
        }

        if(button_state == HIGH) { // confirmed release
          if(skip_button_off) skip_button_off = false;
          else {
            lamp_state = (lamp_state + 1) % MODE_COUNT;
            state_change();
          }

          tracking_press = 0;
        }
      }
      else if(button_state == LOW) { // check for long press
        if(long_press == false && current_time - press_start_time >= long_press_time ) {
          // long press detected
          Serial.println("Long press detected. Switching to MODE_OFF...");
          long_press = true;
          skip_button_off = true; // skip next release 
          lamp_state = 0;
          state_change();
        }
      }
    }

    last_reading = reading;

  }
}

void print_counter_difference(const unsigned long current_time) {
  if(current_time % 2000 == 0) {
    Serial.print("Interrupt counter: ");
    Serial.println(count_interrupts);
    Serial.print("Valid press counter: "); 
    Serial.println(count_valid_presses);
  }
}

void loop() {
  unsigned long now = millis();

  handle_heartbeat(now); 
  handle_blink(now); 
  handle_button_press(now);
  print_counter_difference(now);
  
}