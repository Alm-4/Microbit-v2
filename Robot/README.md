# Line Following Robot

A line following microbit v2 Maqueen robot car implementation using the
micro:bit CODAL libraries with extra light following capability 

## Building and Running
Follow the microbit v2 [build instructions](https://github.com/lancaster-university/microbit-v2-samples) listed under 'Building', using the Robot source files 

## Line following

The robot follows the right hand edge of a black line and:
- Drives straight when it is on the edge
- Turns left by powering the right wheel only when both sensors see white 
- Pivots right by reversing with the right wheel and moving forward with the left wheel when both sensors see black

The robot has three modes that can be cycled between:
- Mode 1: The robot passes straight through intersections
- Mode 2: The robot alternately turns left and right at subsequent intersections
- Mode 3: The robot follows a light source and stops before objects

Intersections are detected as their own sensor pattern. At intersections the robot turns left and right, as stated above, for fixed time periods.    

## Advanced options

1. **Switchable modes without reprogramming**  
   Pressing **Button A** cycles through the available 3 modes while the program
   is running. The selected mode number is displayed on the microbit so the
   robot can be changed between behaviors without rebuilding or reflashing it.

2. **Light following**  
   In light following mode, the robot repeatedly reads the light level from the microbit. It
   drives forward when the light is sufficiently bright. If the reading is too
   low or becomes darker than the previous reading it pivots and samples
   again after a short interval. It keeps the direction that produces a
   brighter reading, turning towards the light source.

3. **Ultrasonic obstacle stopping**  
   The ultrasonic sensor measures the time taken for an echo to return and
   converts that time into centimetres. In light following mode, the robot stops when
   the measured distance is below the configured stopping distance.

## Implementation details
`car.cpp` has the functions and definitions to use the robot's hardware accessible through `car.h`. The microbit CODAL libraries are used to do pretty much all of this. Pin numbers were gotten from the Zephyr [example](https://github.com/zephyrproject-rtos/zephyr/tree/main/samples/boards/bbc/microbit/line_follower_robot) and from the MakeCode [maqueen.ts](https://github.com/DFRobot/pxt-maqueen/blob/master/maqueen.ts) file. I guessed how the ultrasonic sensor work based on how other sensors like it apparently work.

`main.cpp` has the program logic. 
