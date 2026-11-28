#include <_Teensy.h>

//SERAPH ACCELEROMETER, BUTTON, and POTENIOMETER DEMO

#include <usb_midi.h>
//TOF
//#include <Wire.h>

int testval = 0;

//assign pins(accelerometer pins are always these values)
int accelX_pin = A15;
int accelY_pin = A16;
int accelZ_pin = A17;

//change these assignments based on your specific circuit
int pot_pin0 = A7;
int pot_pin1 = A6;
int pot_pin2 = A3;
int pot_pin3 = A2;

int ir_pin0 = A9;
int ir_pin1 = A8;

int button_pin0 = 0;
int button_pin1 = 1;
int button_pin2 = 2;
int button_pin3 = 3;

//MIDI CC numbers (one per sensor so the receiving software can tell them apart)
const int CC_ACCEL_X = 16;
const int CC_ACCEL_Y = 17;
const int CC_ACCEL_Z = 18;

const int CC_POT0 = 21;
const int CC_POT1 = 22;
const int CC_POT2 = 23;
const int CC_POT3 = 24;

const int CC_IR0 = 25;
const int CC_IR1 = 26;

const int CC_BUTTON0 = 20;
const int CC_BUTTON1 = 27;
const int CC_BUTTON2 = 28;
const int CC_BUTTON3 = 29;

//instantiate previous values (only updated when a value is actually sent)
int accelX_val_prev = 0;
int accelY_val_prev = 0;
int accelZ_val_prev = 0;

int ir_val0_prev = 0;
int ir_val1_prev = 0;

int pot_val0_prev = 0;
int pot_val1_prev = 0;
int pot_val2_prev = 0;
int pot_val3_prev = 0;

int button_val0_prev = 0;
int button_val1_prev = 0;
int button_val2_prev = 0;
int button_val3_prev = 0;

//instantiate filtered values
int accelX_val_lp = 0;
int accelY_val_lp = 0;
int accelZ_val_lp = 0;

int ir_val0_lp = 0;
int ir_val1_lp = 0;

//setup Function
void setup() {
  pinMode(ir_pin0, INPUT_DISABLE);
  pinMode(ir_pin1, INPUT_DISABLE);

  // Buttons: wire each switch between the middle (S) pad and the GND pad.
  // INPUT_PULLUP reads HIGH when open and LOW when pressed.
  pinMode(button_pin0, INPUT_PULLUP);
  pinMode(button_pin1, INPUT_PULLUP);
  pinMode(button_pin2, INPUT_PULLUP);
  pinMode(button_pin3, INPUT_PULLUP);

  // High current outputs (ULN2003)
  pinMode(28, OUTPUT);
  pinMode(29, OUTPUT);

  Serial.begin(9600);
  while (!Serial) { }  // Wait for Serial Monitor to open
  Serial.println("USB MIDI Test");
  usbMIDI.begin();
}

int mod = 0;

void loop() {
  if (mod % 2 == 0) {
    digitalWrite(29, LOW);
    digitalWrite(28, HIGH);
  } else {
    digitalWrite(28, LOW);
    digitalWrite(29, HIGH);
  }
  mod++;

  //map and read accelerometer values
  int accelX_val = map(analogRead(accelX_pin), 1023, 0, 0, 127);
  int accelY_val = map(analogRead(accelY_pin), 1023, 0, 0, 127);
  int accelZ_val = map(analogRead(accelZ_pin), 1023, 0, 0, 127);

  //map and read potentiometer values
  int pot_val0 = map(analogRead(pot_pin0), 1023, 0, 0, 127);
  int pot_val1 = map(analogRead(pot_pin1), 1023, 0, 0, 127);
  int pot_val2 = map(analogRead(pot_pin2), 1023, 0, 0, 127);
  int pot_val3 = map(analogRead(pot_pin3), 1023, 0, 0, 127);

  //map and read ir values
  int ir_val0 = map(analogRead(ir_pin0), 0, 1023, 0, 127);
  ir_val0 = constrain(ir_val0, 0, 127);

  int ir_val1 = map(analogRead(ir_pin1), 0, 1023, 0, 127);
  ir_val1 = constrain(ir_val1, 0, 127);

  //read button values (inverted because of the pull-ups: pressed = 1)
  int button_val0 = !digitalRead(button_pin0);
  int button_val1 = !digitalRead(button_pin1);
  int button_val2 = !digitalRead(button_pin2);
  int button_val3 = !digitalRead(button_pin3);

  //low pass filter data:
  accelX_val_lp = (accelX_val_prev + accelX_val) / 2;
  accelY_val_lp = (accelY_val_prev + accelY_val) / 2;
  accelZ_val_lp = (accelZ_val_prev + accelZ_val) / 2;

  ir_val0_lp = (ir_val0_prev + ir_val0) / 2;
  ir_val1_lp = (ir_val1_prev + ir_val1) / 2;

  //print values
  Serial.print(" accelX:");
  Serial.print(accelX_val_lp);
  Serial.print(" accelY:");
  Serial.print(accelY_val_lp);
  Serial.print(" accelZ:");
  Serial.print(accelZ_val_lp);

  Serial.print(" Button values:");
  Serial.print(button_val0); Serial.print(" ");
  Serial.print(button_val1); Serial.print(" ");
  Serial.print(button_val2); Serial.print(" ");
  Serial.print(button_val3); Serial.print(" ");

  Serial.print(" Pot values: ");
  Serial.print(pot_val0); Serial.print(" ");
  Serial.print(pot_val1); Serial.print(" ");
  Serial.print(pot_val2); Serial.print(" ");
  Serial.print(pot_val3); Serial.print(" ");

  Serial.print(" IR values:");
  Serial.print(ir_val0); Serial.print(" ");
  Serial.println(ir_val1);

  Serial.println();

  //send Midi CC
  // Each _prev value is updated only when that value is sent, so slow
  // changes still add up and eventually trigger a message.

  //send accelerometer data
  if (accelX_val_lp > 10 || abs(accelX_val - accelX_val_prev) > 1) {
    usbMIDI.sendControlChange(CC_ACCEL_X, accelX_val, 1);
    accelX_val_prev = accelX_val;
  }

  if (accelY_val_lp > 10 || abs(accelY_val - accelY_val_prev) > 1) {
    usbMIDI.sendControlChange(CC_ACCEL_Y, accelY_val, 1);
    accelY_val_prev = accelY_val;
  }

  if (accelZ_val_lp > 10 || abs(accelZ_val - accelZ_val_prev) > 1) {
    usbMIDI.sendControlChange(CC_ACCEL_Z, accelZ_val, 1);
    accelZ_val_prev = accelZ_val;
  }

  //send potentiometer data
  if (abs(pot_val0_prev - pot_val0) > 1) {
    usbMIDI.sendControlChange(CC_POT0, pot_val0, 1);
    pot_val0_prev = pot_val0;
  }
  if (abs(pot_val1_prev - pot_val1) > 1) {
    usbMIDI.sendControlChange(CC_POT1, pot_val1, 1);
    pot_val1_prev = pot_val1;
  }
  if (abs(pot_val2_prev - pot_val2) > 1) {
    usbMIDI.sendControlChange(CC_POT2, pot_val2, 1);
    pot_val2_prev = pot_val2;
  }
  if (abs(pot_val3_prev - pot_val3) > 1) {
    usbMIDI.sendControlChange(CC_POT3, pot_val3, 1);
    pot_val3_prev = pot_val3;
  }

  //send ir data
  if (ir_val0_lp > 10 || abs(ir_val0 - ir_val0_prev) > 1) {
    usbMIDI.sendControlChange(CC_IR0, ir_val0, 1);
    ir_val0_prev = ir_val0;
  }

  if (ir_val1_lp > 10 || abs(ir_val1 - ir_val1_prev) > 1) {
    usbMIDI.sendControlChange(CC_IR1, ir_val1, 1);
    ir_val1_prev = ir_val1;
  }

  //send button data
  if (button_val0_prev != button_val0) {
    usbMIDI.sendControlChange(CC_BUTTON0, button_val0, 1);
    button_val0_prev = button_val0;
  }
  if (button_val1_prev != button_val1) {
    usbMIDI.sendControlChange(CC_BUTTON1, button_val1, 1);
    button_val1_prev = button_val1;
  }
  if (button_val2_prev != button_val2) {
    usbMIDI.sendControlChange(CC_BUTTON2, button_val2, 1);
    button_val2_prev = button_val2;
  }
  if (button_val3_prev != button_val3) {
    usbMIDI.sendControlChange(CC_BUTTON3, button_val3, 1);
    button_val3_prev = button_val3;
  }

  while (usbMIDI.read()) {

  }

  delay(10);
}