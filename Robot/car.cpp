#include "car.h"

// Line event types
enum LineEvent { 
    LINE_FOUND = 1, 
    LINE_LOST = 2 
};

extern MicroBit uBit;
const uint8_t I2C_ADDRESS = 0x10 << 1;
const int LINE_LEVEL = 1;
// Range sensor values
const int DISTANCE_NONE = 500;
const int TIMEOUT_US = 25000;
// Speed of sound in s/m times 2 for going and returning converted to us/cm = 1/343 * 2 * 10^6/10^2 
const int US_PER_CM = 58;       

/* Return the pin for a line sensor */
static MicroBitPin& sensorPin(LineSensorId sensor)
{
    if (sensor == LINE_SENSOR_LEFT) {
        return uBit.io.P13;
    } else {
        return uBit.io.P14;
    }
}

/* Return the pin for an led */
static MicroBitPin& ledPin(LedId led)
{
    if (led == LED_LEFT) {
        return uBit.io.P8;
    }
    else {
        return uBit.io.P12;
    }
}

/* Convert a physical pin edge event into a microbit event */
static void onPinEdge(MicroBitEvent event)
{
    LineSensorId sensor = LINE_SENSOR_RIGHT;
    LineEvent lineEvent = LINE_LOST;
    if (event.source == uBit.io.P13.id) {
        sensor = LINE_SENSOR_LEFT;
    }
    if (event.value == DEVICE_PIN_EVT_RISE) {
        lineEvent = LINE_FOUND;
    }

    MicroBitEvent(sensor, lineEvent);
}

/* Make a pin generate events when its value changes */
static void watchPin(MicroBitPin& pin)
{
    pin.getDigitalValue(PullMode::None);
    pin.eventOn(DEVICE_PIN_EVENT_ON_EDGE);
    uBit.messageBus.listen(pin.id, DEVICE_EVT_ANY, onPinEdge);
}

/* Setup the car */
void carInit()
{
    watchPin(sensorPin(LINE_SENSOR_LEFT));
    watchPin(sensorPin(LINE_SENSOR_RIGHT));
    // Make the car stationary
    carMotorRun(MOTOR_LEFT, DIR_FORWARD, 0);
    carMotorRun(MOTOR_RIGHT, DIR_FORWARD, 0);
}

/* Drive the car's motor */
int carMotorRun(MotorId motor, MotorDirection direction, uint8_t speed)
{
    uint8_t buf[3] = {motor, direction, speed};
    return uBit.i2c.write(I2C_ADDRESS, buf, 3);
}

/* Turn an LED on or off */
void carLedSet(LedId led, bool on)
{
    ledPin(led).setDigitalValue(on);
}

/* Return true if a line is detected by a sensor */
bool carLineDetected(LineSensorId sensor)
{
    return sensorPin(sensor).getDigitalValue() == LINE_LEVEL;
}

/* Get light level from the micro:bit LED matrix. Level is between 0-255
 * The maqueen robot version given doesn't have light sensors :(
 */
int carLightLevel()
{
    return uBit.display.readLightLevel();
}

/* Returns the distance in cm from the range  
 * sensor or DISTANCE_NONE if no object.
 */
int carDistanceCm()
{
    // Signal the sensor to start measuring
    uBit.io.P1.setDigitalValue(1);
    target_wait_us(10);
    uBit.io.P1.setDigitalValue(0);
    // Wait for the sensor to start 
    uint64_t wait_start = system_timer_current_time_us();
    while (uBit.io.P2.getDigitalValue() == 0) {
        if (system_timer_current_time_us() - wait_start > TIMEOUT_US) {
            return DISTANCE_NONE;
        }
    }

    // Time the measurement
    uint64_t echo_start = system_timer_current_time_us();
    while (uBit.io.P2.getDigitalValue() == 1) {
        if (system_timer_current_time_us() - echo_start > TIMEOUT_US) {
            return DISTANCE_NONE;
        }
    }

    return (system_timer_current_time_us() - echo_start) / US_PER_CM;
}