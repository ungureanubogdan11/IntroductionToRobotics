#include <Arduino.h>
#include <string>

#define BUILTINLED 2

const int interval_led = 1000;
bool led_state = 0;
int previous_millis_led = 0;

const int interval_display = 400;
int previous_millis_display = 0;

const double smooth_rate = 0.01;
double last_reading = 0.;
const int led_pin = 18;
const int pot_pin = 34;
const int red_pin = 25;
const int green_pin = 26;
const int blue_pin = 27;


const int buzzer_pin = 23;
const int buzzer_tone = 1000;
bool buzzer_state = 0;

void setup() {
  // led pins
  pinMode(BUILTINLED, OUTPUT);
  pinMode(led_pin, OUTPUT);
  
  // potentiometer pin
  pinMode(pot_pin, INPUT);
  
  // rgb pins
  pinMode(red_pin, OUTPUT);
  pinMode(green_pin, OUTPUT);
  pinMode(blue_pin, OUTPUT);

  // buzzer pin
  pinMode(buzzer_pin, OUTPUT);

  Serial.begin(115200);
  analogReadResolution(12);

  
}

void loop() {
  unsigned long current_millis = millis();

  if(current_millis - previous_millis_led > interval_led) {
    led_state = !led_state;
    digitalWrite(BUILTINLED, led_state);
    previous_millis_led = current_millis;
  }

  const int reading = analogRead(pot_pin);
  double smooth_reading = smooth_rate * reading + (1 - smooth_rate) * last_reading;
  last_reading = smooth_reading;

  double intensity = (double) smooth_reading / (4095. / 255.);
  analogWrite(led_pin, intensity);

  char * operating_state;
  if(intensity < 255 / 3) {
    operating_state = "low";
    buzzer_state = 0;
    digitalWrite(red_pin, LOW);
    digitalWrite(green_pin, LOW);
    digitalWrite(blue_pin, HIGH);
  }
  else if(intensity >= 255 / 3 && intensity < 2 * 255 / 3) {
    operating_state = "medium";
    if(intensity < 2 * 255 / 3 - 10) {
      buzzer_state = 0;
    }
    digitalWrite(red_pin, HIGH);
    digitalWrite(green_pin, HIGH);
    digitalWrite(blue_pin, LOW);
  }
  else if(intensity >= 2 * 255 / 3 && intensity < 255) {
    operating_state = "high";
    if(buzzer_state == 0) {
      buzzer_state = 1;
      tone(buzzer_pin, buzzer_tone, 200);
    }

    digitalWrite(red_pin, HIGH);
    digitalWrite(green_pin, LOW);
    digitalWrite(blue_pin, LOW);
  }

  current_millis = millis();
  
  if(current_millis - previous_millis_display > interval_display) {
    Serial.printf("Potentiometer reading: %d\n", reading);
    Serial.printf("Smooth reading: %f\n", smooth_reading);
    Serial.printf("PWM output: %f\n", intensity);
    Serial.printf("Operating state: %s\n", operating_state);
    previous_millis_display = current_millis;
  }

}