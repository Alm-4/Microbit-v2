#include "MicroBit.h"
#include "car.h"

// Car modes 
enum Mode { 
    MODE_STRAIGHT = 1, 
    MODE_ALTERNATE = 2, 
    MODE_LIGHT = 3 
};     
// Intersection states      
enum Phase { 
    PHASE_FOLLOW, 
    PHASE_CROSSING, 
    PHASE_TURNING, 
    PHASE_IGNORE 
};  

const uint8_t NUM_CONFIG = 3;
// Robot speeds
const uint8_t BASE_V = 20;
const uint8_t PIVOT_V = 15;
const uint8_t TURN_V = 10;
// Light mode parameters
const uint8_t LIGHT_V = 30;
const uint8_t LIGHT_MIN = 60;
const uint8_t STOP_CM = 4;
const uint8_t LIGHT_TURN_MS = 250;
const uint8_t LIGHT_MARGIN = 5;
// Intersection turning times 
const int LEFT_TURN_MS = 600;
const int RIGHT_TURN_MS = 500;
const int IGNORE_MS = 1000;
Phase phase = PHASE_FOLLOW;
uint64_t ignore_until = 0;
bool turn_left = true;
int config = MODE_STRAIGHT;
MicroBit uBit;

/* Drive both motors forward at the requested speeds. */
static void drive(uint8_t left_speed, uint8_t right_speed)
{
    carMotorRun(MOTOR_LEFT, DIR_FORWARD, left_speed);
    carMotorRun(MOTOR_RIGHT, DIR_FORWARD, right_speed);
}

/* Pivot the car on the spot to the right. */
static void pivotRight(uint8_t speed)
{
    carMotorRun(MOTOR_LEFT, DIR_FORWARD, speed);
    carMotorRun(MOTOR_RIGHT, DIR_REVERSE, speed);
}

/* Pivot the car on the spot to the left */
static void pivotLeft(uint8_t speed)
{
    carMotorRun(MOTOR_LEFT, DIR_REVERSE, speed);
    carMotorRun(MOTOR_RIGHT, DIR_FORWARD, speed);
}

/* Ignore intersections for some time */
static void startIgnoring()
{
    phase = PHASE_IGNORE;
    ignore_until = uBit.systemTime() + IGNORE_MS;
}

/* Go across an intersection and turn left */
static void crossIntersection(bool left, bool right)
{
    if (!left && right) {
        // Back on the right edge of the far line. Turn left with the right motor only
        phase = PHASE_TURNING;
        drive(0, BASE_V + TURN_V);
        uBit.sleep(LEFT_TURN_MS);
        drive(BASE_V, BASE_V);
        startIgnoring();
    } else {
        drive(BASE_V, BASE_V);
    }
}

/* Select and begin a turn at an intersection */
static void atIntersection()
{
    if (phase == PHASE_IGNORE || config == MODE_STRAIGHT) {
        drive(BASE_V, BASE_V);
    } else if (turn_left) {
        // Cross the intersection first then pivot left
        turn_left = false;
        phase = PHASE_CROSSING;
        drive(BASE_V, BASE_V);
    } else {
        // Pivot right immediately
        turn_left = true;
        phase = PHASE_TURNING;
        pivotRight(BASE_V + PIVOT_V);
        uBit.sleep(RIGHT_TURN_MS);
        drive(BASE_V, BASE_V);
        // Sleep for a bit
        startIgnoring();
    }
}

/* Read the line sensors and adjust the car's movement */
static void followLine()
{
    bool left = carLineDetected(LINE_SENSOR_LEFT);
    bool right = carLineDetected(LINE_SENSOR_RIGHT);
    carLedSet(LED_LEFT, left);
    carLedSet(LED_RIGHT, right);
    // Logic for turning at an intersection 
    if (phase == PHASE_TURNING) {
        return;
    }
    if (phase == PHASE_IGNORE && uBit.systemTime() >= ignore_until) {
        phase = PHASE_FOLLOW;
    }

    if (phase == PHASE_CROSSING) {
        crossIntersection(left, right);
    } else if (left && right) {
        // Both white. Turn left
        drive(0, BASE_V + 10);
    } else if (!left && !right) {
        // Both black. Pivot right
        pivotRight(BASE_V + PIVOT_V);
    } else if (!left && right) {
        // On the right edge. Go forward
        drive(BASE_V, BASE_V);
    } else {
        // Intersection
        atIntersection();
    }
}

/* Follow a light and stop infront of obstacles */
static void followLight()
{
    static int previousLight = 0;
    static bool turnLeft = true;
    static bool turning = false;
    static uint64_t next_sample = 0;
    int distance = carDistanceCm();
    int light = carLightLevel();
    uint64_t now = uBit.systemTime();
    // Stop if an obstacle is too close
    if (distance <= STOP_CM) {
        previousLight = 0;
        turning = false;
        drive(0, 0);
    } else if (!turning) {
        // Drive forward or start turning when the light is not bright enough or dimmed 
        if (light < LIGHT_MIN || (previousLight != 0 && light + LIGHT_MARGIN < previousLight)) {
            turning = true;
            next_sample = now + LIGHT_TURN_MS;
        } else {
            drive(LIGHT_V, LIGHT_V);
        }
        previousLight = light;
    } else if (now >= next_sample) {
        // Check the light direction again after LIGHT_TURN_MS
        if (light >= LIGHT_MIN && light > previousLight + LIGHT_MARGIN) {
            // Good light detected. Move towards it
            turning = false;
            previousLight = light;
            drive(LIGHT_V, LIGHT_V);
        } else {
            // Turn to find a better light source
            if (light + LIGHT_MARGIN < previousLight) {
                turnLeft = !turnLeft;
            }
            previousLight = light;
            next_sample = now + LIGHT_TURN_MS;
            if (turnLeft) {
                pivotLeft(LIGHT_V);
            } else {
                pivotRight(LIGHT_V);
            }
        }
    } else {
        // Not sampling time yet
        if (turnLeft) {
            pivotLeft(LIGHT_V);
        } else {
            pivotRight(LIGHT_V);
        }
    }
}

/* Handle a line sensor event */
static void onLineChange(MicroBitEvent)
{
    if (config != MODE_LIGHT) {
        // Ignore line events in light following mode
        followLine();
    }
}

/* Cycle through the car modes */
static void changeConfig(MicroBitEvent)
{
    config++;
    if (config > NUM_CONFIG) {
        config = MODE_STRAIGHT;
        drive(0, 0);
    }
    turn_left = true;
    phase = PHASE_FOLLOW;
    // Display mode numbers
    uBit.display.scrollAsync(ManagedString(config));    
}

/* Setup the robot and run the main loop */
int main()
{
    uBit.init();
    carInit();
    uBit.messageBus.listen(LINE_SENSOR_LEFT, DEVICE_EVT_ANY, onLineChange);
    uBit.messageBus.listen(LINE_SENSOR_RIGHT, DEVICE_EVT_ANY, onLineChange);
    uBit.messageBus.listen(DEVICE_ID_BUTTON_A, DEVICE_BUTTON_EVT_CLICK, changeConfig);

    followLine();
    while (true) {
        if (config == MODE_LIGHT) {
            // Enter light following mode
            followLight();
        }
        // Let other things run
        uBit.sleep(100);
    }
}