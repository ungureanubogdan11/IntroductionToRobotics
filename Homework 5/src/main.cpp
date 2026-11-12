#include <Arduino.h>
#include <math.h>
#include <iomanip>
#include <cstdlib>
#include <time.h>


// 74HC595 connections
const uint8_t dataPin = 23; // DS
const uint8_t clockPin = 18; // SHCP
const uint8_t latchPin = 22; // STCP

// Four-digit display connections
const uint8_t displayDigits[4] = {25, 26, 27, 33};
const uint8_t displayCount = 4;

// Set according to your display type
const bool COMMON_ANODE = false;

// Display control logic
const uint8_t DIGIT_ON = COMMON_ANODE ? HIGH : LOW;
const uint8_t DIGIT_OFF = COMMON_ANODE ? LOW : HIGH;


// Joystick connections
const uint8_t joystickXPin = 34;
const uint8_t joystickYPin = 35;
const uint8_t joystickSWPin = 32;

// RGB pins
const uint8_t redPin = 5;
const uint8_t greenPin = 17;
const uint8_t bluePin = 16;

// Segment order: A B C D E F G DP
const uint8_t byteEncodings[] = {
  0b11111100, // 0
  0b01100000, // 1
  0b11011010, // 2
  0b11110010, // 3
  0b01100110, // 4
  0b10110110, // 5
  0b10111110, // 6
  0b11100000, // 7
  0b11111110, // 8
  0b11110110, // 9
  0b11101110, // A
  0b00111110, // b
  0b10011100, // C
  0b01111010, // d
  0b10011110, // E
  0b10001110, // F
  0b00101010, // n
  0b01101110, // H
};

const uint32_t DIGIT_INTERVAL = 2;
uint32_t lastDigitRefresh = 0;
uint8_t nextDigit = 0;

// different mode variables
const uint8_t mode[] = {10, 5, 1}; // 10 -> easy, 8 -> medium (20% faster), 60 -> hard(40% faster) 
uint8_t mode_idx = 0;
const uint8_t MODE_COUNT = 3;

// Manually transmit an 8-bit segment pattern
void writeReg(uint8_t logicalPattern) {
  // Convert logical segments to electrical levels
  uint8_t pattern = COMMON_ANODE? static_cast<uint8_t>(~logicalPattern) : logicalPattern;
  digitalWrite(latchPin, LOW);
  // Transmit 8 bits, MSB first
  for (int i = 7; i >= 0; i--) {
    // Extract the current bit
    uint8_t bit = (pattern >> i) & 0x01;

    // Generate the clock signal manually
    digitalWrite(dataPin, bit);
    digitalWrite(clockPin, HIGH);
    digitalWrite(clockPin, LOW);
  }

  // Update the parallel outputs
  digitalWrite(latchPin, HIGH);
}

void deactivateAllDigits() {
  for (uint8_t i = 0; i < displayCount; i++) {
    digitalWrite(displayDigits[i], DIGIT_OFF);
  }
}

void activateDisplay(uint8_t displayNumber) {
  deactivateAllDigits();
  if (displayNumber < displayCount) {
    digitalWrite(
      displayDigits[displayNumber],
      DIGIT_ON
    );
  }
}

uint8_t number_to_arr(uint16_t number, uint8_t digits[]) {

  for(int i = 0; i < displayCount; ++i) digits[i] = 0;

  if(number == 0) {
    digits[3] = 0;
    return 3;
  }


  uint8_t firstVisible = 3;
  uint16_t copyNumber = number;

  for(int i = 0; copyNumber; ++i) {
    uint8_t digit = copyNumber % 10;
    digits[displayCount - i - 1] = digit;
    copyNumber /= 10;
    if(copyNumber == 0) firstVisible = displayCount - i - 1;
  }

  return firstVisible;
}

void display_number(uint16_t number) {
  uint8_t digits[4];

  uint8_t firstVisible = number_to_arr(number, digits);
  firstVisible = std::min(static_cast<uint8_t>(1), firstVisible);

  uint32_t now = millis();

  if(now - lastDigitRefresh < DIGIT_INTERVAL) {
    return;
  }

  bool decimal_point = (nextDigit == 1);
  writeReg(byteEncodings[digits[nextDigit]] | decimal_point);
  activateDisplay(nextDigit);
  nextDigit = (nextDigit + 1) % displayCount; 
  nextDigit = max(nextDigit, firstVisible);

  lastDigitRefresh = now;

}

void display_mode(uint8_t mode) {
  if(mode == 0) {
    writeReg(byteEncodings[14]);
  }
  else if(mode == 1) {
    writeReg(byteEncodings[16]);
  }
  else if(mode == 2) {
    writeReg(byteEncodings[17]);
  }

  activateDisplay(1 + mode);
}

uint16_t gen_random_target() {
  uint16_t new_target = random() % 700;
  return new_target;
}

uint16_t target = 0;

void setup() {
  pinMode(joystickSWPin, INPUT_PULLUP);
  analogReadResolution(12);
  Serial.begin(115200);
  pinMode(dataPin, OUTPUT);
  pinMode(clockPin, OUTPUT);
  pinMode(latchPin, OUTPUT);
  digitalWrite(dataPin, LOW);
  digitalWrite(clockPin, LOW);
  digitalWrite(latchPin, LOW);

  // Initially disable all four digits
  for (uint8_t i = 0; i < displayCount; i++) {
    pinMode(displayDigits[i], OUTPUT);
    digitalWrite(displayDigits[i], DIGIT_OFF);
  }

  // Initially turn off all segments
  writeReg(0b00000000);
  
  // gen seed based on time for complete randomness
  randomSeed(time(NULL));

  target = gen_random_target();
}

uint16_t number = target;
// const uint16_t 
uint8_t state = 0; // 0 -> stand by, 1 -> in-game
uint32_t last_time = 0;
const uint16_t countdown_freq = 10000;
bool last_reading = 0;
uint32_t last_debouncing = 0;
bool pressed = 0;
const uint32_t debounce_pass = 20000;

void handle_debouncing(const bool reading, const uint32_t now) {
  if(reading != last_reading) {
    last_debouncing = now;
  }   
  else if(now - last_debouncing >= debounce_pass) {
    if(pressed != reading) {
      pressed = reading;
    }
  }

  last_reading = reading;
}

void lightRGB(const uint16_t error) {
  analogWrite(redPin, 0);
  analogWrite(greenPin, 0);
  analogWrite(bluePin, 0);
  if(error <= 4) { // within 40 ms
    // small error -> green
    analogWrite(greenPin, 255);
  }
  else if(error <= 100) { // within 1000 ms
    // medium error -> yellow
    analogWrite(redPin, 255);
    analogWrite(greenPin, 255);
  }
  else {
    // big error -> red
    analogWrite(redPin, 255);
  }
}

const uint32_t blink_freq = 300000;
uint32_t last_blink_time = 0;
bool blink = false;
bool blink_state = true;

bool modify = 0;

uint16_t last_Y_reading = 2000;

uint16_t high_score = 0;

void end_game(bool print = 1) {
  state = 2;
  if(!print) return;
  auto old_target = target;
  target = gen_random_target();
  blink = true;
  last_blink_time = micros();
  const uint16_t error = std::abs(old_target - number);
  high_score = std::max(high_score, static_cast<uint16_t>(999 - error));
  lightRGB(error);
  Serial.printf("target: %.2f\n", old_target / 100.);
  Serial.printf("result: %.2f\n", number / 100.);
  Serial.printf("error: %.2f\n", error / 100.);
  Serial.printf("high score: %.2f\n", high_score);
  Serial.printf("new target: %.2f\n", target / 100.);
}

void loop() {
  const uint32_t now = micros();

  // game states
  if(state == 0) {
    // show target number
    number = target;
  }
  else if(state == 1) {
    // count down from 9999 to target number
    if(now - last_time >= countdown_freq * (mode[mode_idx] / 10.)) {
      number--;
      if(number == 0) {
        end_game();
      }
      last_time = now;
    }
  }

  // read joystick values
  const uint16_t X = analogRead(joystickXPin);
  const uint16_t Y = 0.99 * last_Y_reading + 0.01 * analogRead(joystickYPin);
  last_Y_reading = Y;

  if(state != 3) {
    if(blink_state) display_number(number);
    else deactivateAllDigits();
  }
  else {
    display_mode(mode_idx);
    if(Y <= 500) {
      if(modify) mode_idx = (mode_idx + MODE_COUNT - 1) % MODE_COUNT, modify = 0;
    }
    else if(Y >= 3600) {
      if(modify) mode_idx = (mode_idx + 1) % MODE_COUNT, modify = 0;
    }
    else modify = 1;
  }
  
  const bool reading = (digitalRead(joystickSWPin) == LOW);

  handle_debouncing(reading, now);  

  if(state == 0 && X >= 3600) { // joystick up -> start game
    number = 1000;
    state = 1;
  }
  else if(state > 0 && X <= 500) { // joystick down -> reset game
    end_game(0);
    state = 0;
    blink_state = 1;
    blink = 0;
  } 
  if(state == 1 && pressed) { // button pressed during game -> stop timer + calculate error
    end_game();
  }
  if(state == 2 && blink) {
    if(now - last_blink_time >= blink_freq) {
      blink_state = !blink_state;
      last_blink_time = now;
    }
  }

  if(state == 0 && (Y <= 500 || Y >= 3600)) state = 3;

}