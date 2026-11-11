#pragma once

#include "MicroBit.h"

/* Motors */
enum MotorId { 
    MOTOR_LEFT = 0x00, 
    MOTOR_RIGHT = 0x02 
};
/* Movement directions */
enum MotorDirection { 
    DIR_FORWARD = 0, 
    DIR_REVERSE = 1 
};
/* Leds */
enum LedId { 
    LED_LEFT, 
    LED_RIGHT 
};
/* Line sensors */
enum LineSensorId { 
    LINE_SENSOR_LEFT = 0x5100, 
    LINE_SENSOR_RIGHT = 0x5101 
};
/* Setup the car */
void carInit();
/* Drive the car's motor */
int carMotorRun(MotorId motor, MotorDirection direction, uint8_t speed);
/* Turn an LED on or off */
void carLedSet(LedId led, bool on);
/* Check if a line is detected by a sensor */
bool carLineDetected(LineSensorId sensor);
/* Get light level between 0-255 from the micro:bit LED matrix */
int carLightLevel();
/* Get distance from the range sensor */
int carDistanceCm();