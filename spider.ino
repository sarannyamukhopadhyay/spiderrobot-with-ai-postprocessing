
/* Includes ------------------------------------------------------------------*/
#include <Servo.h>    //to define and control servos
#include "FlexiTimer2.h"//to set a timer to manage all servos
#define __AVR_ATmega328P__
/* Servos --------------------------------------------------------------------*/
//define 12 servos for 4 legs
char data = 0;
Servo servo[4][3];
//define servos' ports
const int servo_pin[4][3] = { {2, 3, 4}, {5, 6, 7}, {8, 9, 10}, {11, 12, 13} };

const int buzzerPin = A3; 

// Professional Musical Notes for the "DJI" sound

/* Size of the robot ---------------------------------------------------------*/
const float length_a = 55;
const float length_b = 77.5;
const float length_c = 27.5;
const float length_side = 71;
const float z_absolute = -28;
/* Constants for movement ----------------------------------------------------*/
const float z_default = -50, z_up = -30, z_boot = z_absolute;
const float x_default = 62, x_offset = 0;
const float y_start = 0, y_step = 40;
const float y_default = x_default;// Control flag for breathing
/* variables for movement ----------------------------------------------------*/
volatile float site_now[4][3];    //real-time coordinates of the end of each leg
volatile float site_expect[4][3]; //expected coordinates of the end of each leg
float temp_speed[4][3];   //each axis' speed, needs to be recalculated before each movement
float move_speed;     //movement speed
float speed_multiple = 1; //movement speed multiple
const float spot_turn_speed = 4;
const float leg_move_speed = 8;
const float body_move_speed = 3;
const float stand_seat_speed = 1;
volatile int rest_counter;      //+1/0.02s, for automatic rest
//functions' parameter
const float KEEP = 255;
//define PI for calculation
const float pi = 3.1415926;
const int numReadings = 10;
int batteryReadings[numReadings];      
int batteryReadIndex = 0;              
long batteryTotal = 0;
/* Constants for turn --------------------------------------------------------*/
//temp length
const float temp_a = sqrt(pow(2 * x_default + length_side, 2) + pow(y_step, 2));
const float temp_b = 2 * (y_start + y_step) + length_side;
const float temp_c = sqrt(pow(2 * x_default + length_side, 2) + pow(2 * y_start + y_step + length_side, 2));
const float temp_alpha = acos((pow(temp_a, 2) + pow(temp_b, 2) - pow(temp_c, 2)) / 2 / temp_a / temp_b);
//site for turn
const float turn_x1 = (temp_a - length_side) / 2;
const float turn_y1 = y_start + y_step / 2;
const float turn_x0 = turn_x1 - temp_b * cos(temp_alpha);
const float turn_y0 = temp_b * sin(temp_alpha) - turn_y1 - length_side;
/* ---------------------------------------------------------------------------*/

/*
  - setup function
   ---------------------------------------------------------------------------*/
void setup()
{
  pinMode(buzzerPin, OUTPUT);
  playDjiStartup();
  delay(1000);
  //start serial for debug
  Serial.begin(115200);
  
  Serial.println("Robot starts initialization");
  for (int i = 0; i < numReadings; i++) batteryReadings[i] = 0;
  //initialize default parameter
  pinMode(14, OUTPUT);
  set_site(0, x_default - x_offset, y_start + y_step, z_boot);
  set_site(1, x_default - x_offset, y_start + y_step, z_boot);
  set_site(2, x_default + x_offset, y_start, z_boot);
  set_site(3, x_default + x_offset, y_start, z_boot);
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 3; j++)
    {
      site_now[i][j] = site_expect[i][j];
    }
  }
  //start servo service
  FlexiTimer2::set(20, servo_service);
  FlexiTimer2::start();
  
  Serial.println("Servo service started");
  //initialize servos
  servo_attach();
  
  
  Serial.println("Servos initialized");
  Serial.println("Robot initialization Complete");
}

void playDjiStartup() {
  // Pre-boot chirps (The "System Initializing" sound)
  playNote(2500, 40); 
  delay(40);
  playNote(2800, 40);
  
  delay(350); // The "DJI" boot delay

  // The Iconic Four-Note Chime
  playNote(587, 160);  // Note D5
  playNote(740, 160);  // Note F#5
  playNote(880, 160);  // Note A5
  playNote(1175, 450); // Note D6 (The long finish)
}

void playNote(int freq, int duration) {
  tone(buzzerPin, freq);
  delay(duration);
  noTone(buzzerPin);
  delay(10); // Digital gap for a "crisp" sound
}
void servo_attach(void)
{
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 3; j++)
    {
      servo[i][j].attach(servo_pin[i][j]);
      delay(100);
    }
  }
}

void servo_detach(void)
{
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 3; j++)
    {
      servo[i][j].detach();
      delay(100);
    }
  }
}
/*
  - loop function
   ---------------------------------------------------------------------------*/
void loop()
{
  // --- START BATTERY MONITOR SECTION ---
  // --- START BATTERY MONITOR SECTION ---
  
  // --- END BATTERY MONITOR SECTION ---
  
  if(Serial.available() > 0)      
  {
      data = Serial.read();        
      Serial.print(data);          
      Serial.print("\n");        
      if(data == 'F') 
        { 
         Serial.println("Step forward");
         step_forward();
        }
      else if(data == 'B')        
         { 
          Serial.println("Step back");
          step_back();
        }    
      else if(data == 'L')        
        { 
         Serial.println("Turn left");
         turn_left();

        }
      else if(data == 'R')        
        { 
          Serial.println("Turn right");
          turn_right();

        } 
        else if(data == 'X')
        {
         Serial.println("Stand");
         stand();
        }
         else if(data == 'x')
        {
          Serial.println("Sit");
          sit();   
        }
       
        else if(data == 'n'){
          pushups(3);
        }
        else if(data == 'W')        
        { 
          robot_sleep();
        } 
        else if(data == 'w')        
        { 
          wake_up();
        }
        else if(data == 'V')        
        { 
          Serial.println("Hand wave");
          hand_shake(3);
        } 
          else if(data == 'v')        
        { 
         Serial.println("Hand wave");
         hand_shake(3);
        }
         else if(data == 'U')        
        { 
          Serial.println("Body dance");
          body_dance(10);
        } 
          else if(data == 'u')        
        { 
          Serial.println("Body dance");
          body_dance(10);
        }
         // In Arduino loop
        else if (data == '1') speed_multiple = 0.5; // Precision
        else if (data == '2') speed_multiple = 1.0; // Normal
        else if (data == '3') speed_multiple = 2.0; // Turbo
        else if(data == 'c') body_twist();
        else if(data == 'o')body_roll();
        else if(data == 'y')head_shake(3);
        else if(data == 'b')scared();
        else if(data == 'f')shiver();
        // ... existing commands ...
        else if(data == 'a') fighting_mode(); // Attack
        else if(data == 'q') happy_jump();    // Jump
        else if(data == 'd') play_dead();     // Command 'd' triggers Dead
        else if(data == 'm') moonwalk();
        else if(data == 'p') dog_pee();       // Pee
        else if(data == 'e') angry_stomp();
        else if(data == '/') high_five();
        else if(data == 'k') bow();  
        else if(data == 't') sneak(); 
        else if(data == 'z') dizzy();
        else if(data == 'h') happy_wiggle(); 
        else if(data == 'j') handstand();
        else if(data == 's') scratch(); 
        else if(data == 'T') tiptoe();
        else if(data == 'P') propose(); 
        
        else if(data == 'I') tap_foot(); 
        else if(data == 'K') blow_kiss();
        else if(data == 'D') digging(); 
        else if(data == 'G') salute();
        else if(data == 'Y') shy(); 
        else if(data == 'M') radar_scan();
      
      // ... existing commands ...
        
        // Command 'f' for Front-Down (Nose Dive)
       
        while(Serial.available()) {Serial.read();}
  }


   
}
/*
  - sit
  - blocking function
   ---------------------------------------------------------------------------*/
/*
  - Bow (Command 'k')
  - Robot lowers front body and raises back body
*/
/*
  - Happy Wiggle (Command 'h')
  - Robot shakes its "butt" (Back legs) side to side
*/
/*
  - Ear Scratch (Command 's')
  - Balances on 3 legs and scratches "ear" with back leg
*/
/*
  - Propose (Command 'P') - Note: Use Capital P
  - Robot gets on "one knee" and offers a hand
*/
/*
  - Tap Foot (Command 'I')
  - Robot taps front foot impatiently
*/
/*
  - Digging (Command 'D')
  - Rapidly scrapes front legs on the ground
*/
/*
  - Shy (Command 'Y')
  - Hides face with front legs
*/
void shy() {
  Serial.println("I'm Shy...");
  move_speed = 3;
  
  // 1. Sit Down first
  set_site(1, x_default, y_start, z_boot); 
  set_site(2, x_default, y_start, z_boot);
  set_site(0, x_default, y_start, z_default + 10); // Fronts slightly lower
  set_site(3, x_default, y_start, z_default + 10);
  wait_all_reach();

  // 2. Cover Face
  move_speed = 2; // Slow
  // Bring Front Right (0) IN and UP
  set_site(0, x_default - 30, y_start + 20, z_default - 20); 
  // Bring Front Left (3) IN and UP
  set_site(3, x_default - 30, y_start + 20, z_default - 20); 
  
  wait_all_reach();
  delay(2500); // Hide for 2.5 seconds
  
  stand();
}
/*
  - Surrender (Command 'M') - as in "Mercy"
  - Hands in the air!
*/
/*
  - Surrender (Command 'M') - FIXED BALANCE
  - Hands in the air (but lower)
*/
/* - Radar Scan (Command 'M')
  - Replaces 'surrender'
  - Keeps feet planted and rotates body Left/Right to scan area
*/
void radar_scan() {
  Serial.println("Radar Scan Initiated...");
  stand();
  wait_all_reach();

  // Settings
  move_speed = 4;        // Moderate speed
  int scan_range = 30;   // How far to twist (in mm)
  int step_size = 2;     // Smoothness (lower is smoother)

  // --- PHASE 1: Scan LEFT ---
  // To turn body Left, we move:
  // FL(0) & BR(3) Forward (X+)
  // FR(1) & BL(2) Backward (X-)
  for (int i = 0; i <= scan_range; i += step_size) {
    set_site(0, x_default + i, y_start, z_default); // FL Forward
    set_site(1, x_default - i, y_start, z_default); // FR Back
    set_site(2, x_default - i, y_start, z_default); // BL Back
    set_site(3, x_default + i, y_start, z_default); // BR Forward
    wait_all_reach();
    delay(10);
  }
  
  delay(200); // Pause at Left

  // --- PHASE 2: Scan RIGHT (All the way to the other side) ---
  // We go from +30 to -30
  for (int i = scan_range; i >= -scan_range; i -= step_size) {
    set_site(0, x_default + i, y_start, z_default);
    set_site(1, x_default - i, y_start, z_default);
    set_site(2, x_default - i, y_start, z_default);
    set_site(3, x_default + i, y_start, z_default);
    wait_all_reach();
    delay(10);
  }

  delay(200); // Pause at Right

  // --- PHASE 3: Return to CENTER ---
  // We go from -30 back to 0
  for (int i = -scan_range; i <= 0; i += step_size) {
    set_site(0, x_default + i, y_start, z_default);
    set_site(1, x_default - i, y_start, z_default);
    set_site(2, x_default - i, y_start, z_default);
    set_site(3, x_default + i, y_start, z_default);
    wait_all_reach();
    delay(10);
  }

  stand(); // Ensure perfect reset
}
void digging() {
  Serial.println("Digging a hole...");
  stand();
  wait_all_reach();
  
  // 1. Tilt Forward (Head down)
  move_speed = 3;
  set_site(0, x_default, y_start, z_default + 20); // Fronts Lower
  set_site(3, x_default, y_start, z_default + 20); 
  set_site(1, x_default, y_start, z_default - 10); // Backs Higher
  set_site(2, x_default, y_start, z_default - 10);
  wait_all_reach();

  // 2. The Dig Loop (Scrape front feet)
  move_speed = 10; // Fast scraping
  int dig_len = 30;
  
  for(int i=0; i<6; i++) {
    // Lift Front Right (0) Forward
    set_site(0, x_default, y_start + dig_len, z_default - 10); 
    wait_all_reach();
    // Drag Front Right Back (Scrape)
    set_site(0, x_default, y_start, z_default + 20); 
    wait_all_reach();
    
    // Lift Front Left (3) Forward
    set_site(3, x_default, y_start + dig_len, z_default - 10); 
    wait_all_reach();
    // Drag Front Left Back (Scrape)
    set_site(3, x_default, y_start, z_default + 20); 
    wait_all_reach();
  }
  
  stand(); // Done
}
/*
  - Salute (Command 'G')
  - Sits tall and places one leg at "forehead"
*/
void salute() {
  Serial.println("Sir, Yes Sir!");
  move_speed = 3; 

  // 1. Sit Tall on Back Legs
  set_site(1, x_default, y_start, z_default + 20); 
  set_site(2, x_default, y_start, z_default + 20);
  wait_all_reach();

  // 2. The Salute (Right Front Leg - 0)
  // Lift Z High (-40) and pull X very close (-20) to touch "head"
  set_site(0, x_default - 20, y_start + 10, z_default - 40); 
  
  wait_all_reach();
  delay(2000); // Hold the salute
  
  // 3. Sharp Return
  move_speed = 6;
  set_site(0, x_default, y_start, z_default); 
  wait_all_reach();
  
  stand();
}
void tap_foot() {
  Serial.println("Waiting... *Taps Foot*");
  stand();
  wait_all_reach();
  
  // 1. Shift weight to Left to balance
  // Move Leg 2 & 3 slightly Left
  set_site(2, x_default, y_start + 10, z_default); 
  set_site(3, x_default, y_start + 10, z_default);
  wait_all_reach();

  // 2. The Tap Loop
  for(int i=0; i<4; i++) {
    move_speed = 8; // Fast lift
    // Lift leg 0 slightly
    set_site(0, x_default, y_start, z_default + 20); 
    wait_all_reach();
    
    move_speed = 12; // Very fast tap down
    // Tap floor
    set_site(0, x_default, y_start, z_default); 
    wait_all_reach();
    
    delay(100); // Small pause between taps
  }
  
  // 3. Reset
  stand();
}
/*
  - Blow Kiss (Command 'K')
  - Lifts leg to face, then pushes it out
*/
void blow_kiss() {
  Serial.println("Mwah!");
  stand();
  wait_all_reach();
  move_speed = 3; 

  // 1. Bring hand to mouth
  // Lift high (z - 30) and pull in tight (x - 20)
  set_site(0, x_default - 20, y_start, z_default - 30);
  wait_all_reach();
  
  delay(500); // Hold it at the mouth

  // 2. The "Blow" (Extend outward)
  move_speed = 2; // Slow and gentle
  // Move leg forward (y + 40) and slightly down
  set_site(0, x_default, y_start + 40, z_default - 10);
  wait_all_reach();
  
  delay(1000);
  
  stand();
}
void propose() {
  Serial.println("Will you marry me?");
  stand();
  wait_all_reach();
  move_speed = 2; // Slow and romantic

  // 1. Lower the Rear (Sit on back legs)
  set_site(1, x_default, y_start, z_default + 20); 
  set_site(3, x_default, y_start, z_default + 20);
  wait_all_reach();

  // 2. The "Knee" (Front Left stays low/planted)
  set_site(3, x_default, y_start, z_default + 20); // Ensure Left is low

  // 3. The "Offer" (Front Right lifts up and forward)
  // Lift Z high (-40) and reach Y forward (+40)
  set_site(0, x_default, y_start + 40, z_default - 40); 
  
  wait_all_reach();
  delay(3000); // Hold the pose for effect
  
  stand(); // Get back up nervously
}
/*
  - Super Stretch (Command 'S') - Note: Use Capital S
  - Goes flat on belly, then stands tall
*/
void super_stretch() {
  Serial.println("Stretching...");
  
  // 1. GO FLAT (Spread legs wide)
  move_speed = 2; 
  for (int leg = 0; leg < 4; leg++) {
    // Increase X (Spread Out) and Increase Z (Body Down)
    set_site(leg, x_default + 40, y_start, z_default + 30);
  }
  wait_all_reach();
  delay(1000); // Feels good

  // 2. STAND TALL (Pull legs in)
  move_speed = 4;
  for (int leg = 0; leg < 4; leg++) {
    // Decrease X (Tuck In) and Decrease Z (Body Up)
    set_site(leg, x_default - 10, y_start, z_default - 30);
  }
  wait_all_reach();
  delay(500);

  stand(); // Relax
}
void scratch() {
  Serial.println("Scratching Ear...");
  move_speed = 3; 

  // 1. Shift weight to LEFT side to balance
  // Move Leg 2 & 3 (Left side) slightly out for stability
  set_site(2, x_default, y_start + 10, z_default); 
  set_site(3, x_default, y_start + 10, z_default);
  
  // Plant Right Front (Leg 0) firmly
  set_site(0, x_default, y_start, z_default);
  wait_all_reach();

  // 2. Lift Right Back (Leg 1) to "Scratch" position
  // Lift high (Z = -20) and move forward towards front leg (Y = y_start - 30)
  set_site(1, x_default, y_start - 30, z_default + 30);
  wait_all_reach();

  // 3. The Scratching Motion (Fast loop)
  move_speed = 10; // Fast!
  for(int i=0; i<6; i++) {
    // Move leg Up and Down/Forward quickly
    set_site(1, x_default, y_start - 40, z_default + 20); // Scratch Down
    wait_all_reach();
    set_site(1, x_default, y_start - 30, z_default + 35); // Scratch Up
    wait_all_reach();
  }

  // 4. Put foot back down slowly
  move_speed = 3;
  stand();
}
/*
  - Tiptoe (Command 'T')
  - Stands max height with legs tucked in
*/
void tiptoe() {
  Serial.println("Tiptoeing...");
  move_speed = 2; // Slow rise
  
  // z_default is usually -50. 
  // We change to -10 (Almost straight legs)
  // We change X to x_default - 30 (Feet pulled under body)
  
  for (int leg = 0; leg < 4; leg++) {
    set_site(leg, x_default - 30, y_start, z_default + 40);
  }
  wait_all_reach();
}
void happy_wiggle() {
  Serial.println("Happy Wiggle!");
  stand();
  wait_all_reach();
  
  move_speed = 8; // Fast shaking
  int wiggle_amp = 20; // How far to wiggle
  
  for(int i=0; i<4; i++) {
    // 1. Swing Butt RIGHT
    // We move Back Legs (1 & 2) to the Left
    set_site(1, x_default, y_start - wiggle_amp, z_default); 
    set_site(2, x_default, y_start - wiggle_amp, z_default);
    wait_all_reach();
    
    // 2. Swing Butt LEFT
    // We move Back Legs (1 & 2) to the Right
    set_site(1, x_default, y_start + wiggle_amp, z_default); 
    set_site(2, x_default, y_start + wiggle_amp, z_default);
    wait_all_reach();
  }
  
  // Return to center
  stand();
}
/*
  - Handstand (Command 'j')
  - Front legs down, Back legs high in the air
*/
void handstand() {
  Serial.println("Doing a Handstand!");
  move_speed = 3; 

  // 1. Front Legs (0 & 3) -> GO LOW
  // We lower the front body (increase Z)
  set_site(0, x_default, y_start, z_default + 20); 
  set_site(3, x_default, y_start, z_default + 20);

  // 2. Back Legs (1 & 2) -> GO HIGH & WIDE
  // We lift the back legs (decrease Z) and spread them (increase Y/X) for balance
  set_site(1, x_default + 20, y_start + 30, z_default - 60); 
  set_site(2, x_default + 20, y_start + 30, z_default - 60); 
  
  wait_all_reach();
  delay(1500); // Hold the pose
  
  stand(); // Drop back down
}
void bow() {
  Serial.println("Bowing...");
  move_speed = 3; // Nice and slow
  
  // 1. Front Legs (0 & 3) -> CROUCH (Lower body)
  // z_default is -50. We change it to -20 (closer to body)
  set_site(0, x_default, y_start, z_default + 30); 
  set_site(3, x_default, y_start, z_default + 30); 

  // 2. Back Legs (1 & 2) -> EXTEND (Lift butt)
  // We change it to -70 (further from body)
  set_site(1, x_default, y_start, z_default - 20); 
  set_site(2, x_default, y_start, z_default - 20); 
  
  wait_all_reach();
  
  // 3. Hold the pose
  delay(1500);
  
  // 4. Return to standing
  stand();
}

/*
  - Sneak Mode (Command 't')
  - Robot drops body low and spreads legs wide (Stealth Mode)
*/
void sneak() {
  Serial.println("Sneaking...");
  move_speed = 2; // Move slowly and quietly
  
  // Lower body and spread legs
  for (int leg = 0; leg < 4; leg++) {
    // z_default + 30 = -20 (Very low to ground)
    // x_default + 30 = Legs spread wide
    set_site(leg, x_default + 30, y_start, z_default + 30);
  }
  wait_all_reach();
}

/*
  - Dizzy (Command 'z')
  - Robot wobbles head in circles then stumbles
*/
void dizzy() {
  Serial.println("I'm Dizzy!");
  stand();
  wait_all_reach();

  // 1. Fast Circular Wobble (Repeat 3 times)
  int wobble = 30;
  move_speed = 8; // Fast!
  
  for(int i=0; i<3; i++) {
    // Lean Left-Forward
    set_site(0, x_default, y_start, z_default - wobble); // Right Front High
    set_site(3, x_default, y_start, z_default + wobble); // Left Front Low
    wait_all_reach();
    
    // Lean Right-Forward
    set_site(0, x_default, y_start, z_default + wobble); // Right Front Low
    set_site(3, x_default, y_start, z_default - wobble); // Left Front High
    wait_all_reach();
  }
  
  // 2. The "Stumble" (Reset unevenly)
  move_speed = 3;
  set_site(0, x_default, y_start, z_default + 10);
  set_site(3, x_default, y_start, z_default - 10);
  wait_all_reach();
  delay(500);
  
  // 3. Shake it off (Return to normal)
  stand();
}

void sit(void)
{
  move_speed = stand_seat_speed;
  for (int leg = 0; leg < 4; leg++)
  {
    set_site(leg, KEEP, KEEP, z_boot);
  }
  wait_all_reach();
}

/*
  - stand
  - blocking function
   ---------------------------------------------------------------------------*/
void stand(void)
{
  move_speed = stand_seat_speed;
  for (int leg = 0; leg < 4; leg++)
  {
    set_site(leg, KEEP, KEEP, z_default);
  }
  wait_all_reach();
}

/*
  - jump
  - Automatically crouches (sit) then stands up at max speed (pop)
  ---------------------------------------------------------------------------*/
/*
  - fighting_mode
  - The robot enters an aggressive stance and performs a strike
  ---------------------------------------------------------------------------*/
/*
  - sleep_mode
  - Folds legs and turns off power to servos
  ---------------------------------------------------------------------------*/
void robot_sleep()
{
  Serial.println("Robot going to sleep...");
  
  // 1. First, sit down slowly
  move_speed = 2; 
  sit(); 
  
  // 2. Fold legs inward (decrease x_default to bring legs toward the body)
  for (int leg = 0; leg < 4; leg++)
  {
    set_site(leg, x_default - 20, y_start, z_boot);
  }
  wait_all_reach();
  
  // 3. Turn off the servos
  // This stops current draw and prevents the servos from heating up
  delay(500);
  servo_detach();
  
  
  Serial.println("Zzz... Servos detached.");
}

/*
  - wake_up
  - Reattaches servos and restores the leg coordinates
  ---------------------------------------------------------------------------*/
void wake_up()
{
  Serial.println("System Wake-up Initiated...");
  
  // 1. Re-establish PWM signal to all 12 servos
  servo_attach(); 
  
  // 2. Short delay to allow power to stabilize (prevents brownouts)
  delay(200); 

  // 3. Reset the IK targets to the 'Sit' position 
  // This tells the math: "We are starting from the floor"
  move_speed = stand_seat_speed;
  for (int leg = 0; leg < 4; leg++)
  {
    set_site(leg, x_default, y_start, z_boot);
  }
  
  // 4. Update site_now to match site_expect so there is no sudden jump
  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 3; j++)
    {
      site_now[i][j] = site_expect[i][j];
    }
  }
  

  Serial.println("Robot is Awake and Ready.");
}

/*
  - handsome_mode
  - Robot takes a wide, tall stance and performs a smooth "breathing" animation
  ---------------------------------------------------------------------------*/


/*
  - pushups
  - A smooth, animated push-up sequence
  ---------------------------------------------------------------------------*/
/*
  - pushups
  - Parameters: Number of times to repeat the motion
  ---------------------------------------------------------------------------*/
void pushups(int reps) {
  Serial.println("Pushups started...");
  
  // Start from a stable Standing position
  stand();
  wait_all_reach();
  delay(500);

  for (int i = 0; i < reps; i++) {
    // 1. GO DOWN SLOWLY
    move_speed = 1; // Setting speed to 1 makes the motion very smooth
    for (int leg = 0; leg < 4; leg++) {
      // We keep X and Y same, only change Z to lower the body
      set_site(leg, KEEP, KEEP, -15); 
    }
    wait_all_reach(); // Wait until the body is at the bottom
    delay(200);       // Brief pause at the "effort" point

    // 2. GO UP
    move_speed = 3; // Pushing up is usually a bit faster
    for (int leg = 0; leg < 4; leg++) {
      set_site(leg, KEEP, KEEP, z_default); 
    }
    wait_all_reach(); // Wait until fully standing
    delay(300);       // Pause before the next rep
  }
  
  Serial.println("Pushups complete.");
}
/*
  - scared
  - Robot drops to the floor rapidly and tucks legs in defensive posture
  ---------------------------------------------------------------------------*/
/*
  - scared
  - Posture: Rearing Up (Back legs Crouch, Front legs Extend)
  - Action: Fast reaction
  ---------------------------------------------------------------------------*/
void scared() {
  Serial.println("Scared! Rearing up...");
  move_speed = 6; // Fast reaction
  
  // Front Legs (0 & 2): EXTEND (Make Z more negative to stand tall)
  set_site(0, x_default, y_start, z_default - 30); // Target Z = -80
  set_site(2, x_default, y_start, z_default - 30); 

  // Back Legs (1 & 3): CROUCH (Make Z closer to 0 to sit low)
  set_site(1, x_default, y_start, z_default + 20); // Target Z = -30
  set_site(3, x_default, y_start, z_default + 20); 

  wait_all_reach();
}

/*
  - shiver
  - Posture: Nose Dive (Front legs Crouch, Back legs Extend)
  - Action: Vibrate/Shake while holding this pose
  ---------------------------------------------------------------------------*/
void shiver() {
  Serial.println("Shivering in fear...");
  move_speed = 4;
  
  // --- STEP 1: Assume the "Nose Dive" Pose ---
  // Front Legs (0 & 2): CROUCH (Low)
  set_site(0, x_default, y_start, z_default + 20); // Target Z = -30
  set_site(2, x_default, y_start, z_default + 20);

  // Back Legs (1 & 3): EXTEND (High)
  set_site(1, x_default, y_start, z_default - 30); // Target Z = -80
  set_site(3, x_default, y_start, z_default - 30);
  
  wait_all_reach();
  
  // --- STEP 2: The Shaking Loop ---
  move_speed = 8; // Max speed for vibration
  int shake_amp = 4; // Magnitude of shake (mm)
  
  for (int k = 0; k < 15; k++) { // Shake 15 times
    
    // Shake Body RIGHT (Move feet Left)
    // We keep the Z height we set above!
    set_site(0, x_default - shake_amp, y_start, z_default + 20);
    set_site(2, x_default - shake_amp, y_start, z_default + 20);
    set_site(1, x_default - shake_amp, y_start, z_default - 30);
    set_site(3, x_default - shake_amp, y_start, z_default - 30);
    wait_all_reach();
    
    // Shake Body LEFT (Move feet Right)
    set_site(0, x_default + shake_amp, y_start, z_default + 20);
    set_site(2, x_default + shake_amp, y_start, z_default + 20);
    set_site(1, x_default + shake_amp, y_start, z_default - 30);
    set_site(3, x_default + shake_amp, y_start, z_default - 30);
    wait_all_reach();
  }
  
  // Optional: Return to normal standing after shivering
  stand(); 
}
/*
  - fighting_mode
  - Robot rears up and swipes front legs (Attack)
  ---------------------------------------------------------------------------*/
void fighting_mode() {
  Serial.println("Fighting Mode: Attack!");
  move_speed = 5;

  // 1. Rear Up Pose (Back legs low, Front legs high)
  // Back Legs (1 & 3) -> Crouch (Z = -30)
  set_site(1, x_default, y_start, z_default + 20); 
  set_site(3, x_default, y_start, z_default + 20);
  
  // Front Legs (0 & 2) -> Lift High and Wide (Z = -70)
  set_site(0, x_default + 15, y_start + 15, z_default - 20); 
  set_site(2, x_default + 15, y_start + 15, z_default - 20); 
  wait_all_reach();
  delay(200);

  // 2. The Strike Action (Repeat 3 times)
  move_speed = 8; // Fast slash
  for (int i = 0; i < 3; i++) {
    // Slash Down
    set_site(0, x_default + 25, y_start, z_default + 10); // Front Left Down
    set_site(2, x_default + 25, y_start, z_default + 10); // Front Right Down
    wait_all_reach();
    
    // Swipe Up
    set_site(0, x_default + 15, y_start + 15, z_default - 20); // Front Left Up
    set_site(2, x_default + 15, y_start + 15, z_default - 20); // Front Right Up
    wait_all_reach();
  }
  
  // 3. Return to Stand
  stand();
}

/*
  - happy_jump
  - Robot crouches and pops up quickly
  ---------------------------------------------------------------------------*/
void happy_jump() {
  Serial.println("Happy! Jumping!");
  
  // 1. Crouch Down Slow (Preparation)
  move_speed = 2;
  for (int leg = 0; leg < 4; leg++) {
    set_site(leg, x_default, y_start, z_boot); // Sit (-28)
  }
  wait_all_reach();
  delay(100);

  // 2. Pop Up Fast! (Jump)
  move_speed = 8; // Max speed
  for (int leg = 0; leg < 4; leg++) {
    set_site(leg, x_default, y_start, z_default - 15); // Over-extend height (-65)
  }
  wait_all_reach();
  
  // 3. Land (Return to normal height)
  move_speed = 4;
  stand(); // Normal height (-50)
}
/* - caterpillar_stretch: Front and back legs expand and contract
   - body_roll: The body moves in a circular "orbit" while feet stay fixed
---------------------------------------------------------------------------*/

void body_twist() {
  move_speed = 6;
  int twist_offset = 25;
  
  // Twist Left
  set_site(0, x_default, y_start + twist_offset, z_default); // Front Left forward
  set_site(1, x_default, y_start - twist_offset, z_default); // Front Right backward
  set_site(2, x_default, y_start - twist_offset, z_default); // Back Left backward
  set_site(3, x_default, y_start + twist_offset, z_default); // Back Right forward
  wait_all_reach();
  delay(400);

  // Twist Right
  set_site(0, x_default, y_start - twist_offset, z_default);
  set_site(1, x_default, y_start + twist_offset, z_default);
  set_site(2, x_default, y_start + twist_offset, z_default);
  set_site(3, x_default, y_start - twist_offset, z_default);
  wait_all_reach();
  delay(400);

  stand(); // Return to normal center
}
void body_roll() {
  move_speed = 1; // Very slow for a smooth rolling effect
  int radius = 15;
  
  // A circular motion is created by shifting Z heights in a sequence
  // 1. Tilt Left
  set_site(0, KEEP, KEEP, z_default + radius); set_site(2, KEEP, KEEP, z_default + radius);
  set_site(1, KEEP, KEEP, z_default - radius); set_site(3, KEEP, KEEP, z_default - radius);
  wait_all_reach();
  
  // 2. Lean Forward
  set_site(0, KEEP, KEEP, z_default + radius); set_site(1, KEEP, KEEP, z_default + radius);
  set_site(2, KEEP, KEEP, z_default - radius); set_site(3, KEEP, KEEP, z_default - radius);
  wait_all_reach();
  
  // 3. Tilt Right
  set_site(1, KEEP, KEEP, z_default + radius); set_site(3, KEEP, KEEP, z_default + radius);
  set_site(0, KEEP, KEEP, z_default - radius); set_site(2, KEEP, KEEP, z_default - radius);
  wait_all_reach();

  stand(); // Return to stable center
}
void head_shake(int repetitions) {
  move_speed = 8; // Fast speed for a sharp "No"
  int shake_offset = 25; 
  
  for (int i = 0; i < repetitions; i++) {
    // --- Step 1: Front Left (0) Forward, Front Right (2) Backward ---
    set_site(0, KEEP, y_start + shake_offset, z_default); 
    set_site(2, KEEP, y_start - shake_offset, z_default); 
    // Keep the back legs (1 and 3) perfectly still
    set_site(1, KEEP, y_start, z_default);
    set_site(3, KEEP, y_start, z_default);
    wait_all_reach();
    
    // --- Step 2: Front Left (0) Backward, Front Right (2) Forward ---
    set_site(0, KEEP, y_start - shake_offset, z_default); 
    set_site(2, KEEP, y_start + shake_offset, z_default);
    set_site(1, KEEP, y_start, z_default);
    set_site(3, KEEP, y_start, z_default);
    wait_all_reach();
  }
  
  stand(); // Reset to neutral
}
/*
  - spot turn to left
  - blocking function
  - parameter step steps wanted to turn
/* - Play Dead (Command 'd')
  - Robot collapses to the floor and legs splay out loosely
*/
void play_dead() {
  Serial.println("System Failure... Playing Dead.");
  move_speed = 2; // Slow collapse for drama
  
  // 1. Lower body to floor (Sit)
  for (int leg = 0; leg < 4; leg++) {
    set_site(leg, x_default, y_start, z_boot); 
  }
  wait_all_reach();
  
  // 2. Splay legs out wide and tilt slightly (Dead bug pose)
  move_speed = 1; // Very slow
  
  // Left side legs (0 & 3) go wide
  set_site(0, x_default + 30, y_start + 30, z_boot); 
  set_site(3, x_default + 30, y_start + 30, z_boot);
  
  // Right side legs (1 & 2) go wide but slightly tilted
  set_site(1, x_default + 30, y_start + 30, z_boot - 10); 
  set_site(2, x_default + 30, y_start + 30, z_boot - 10);
  
  wait_all_reach();
}

/* - Moonwalk (Command 'm')
  - Robot slides backward smoothly
*/
void moonwalk() {
  Serial.println("Moonwalking...");
  stand();
  wait_all_reach();
  
  // Repeat the slide 4 times
  for(int i=0; i<4; i++){
    move_speed = 8; // Fast slide visual
    
    // 1. Slide Body Backwards 
    // (In IK, this means moving all feet FORWARD relative to the body)
    for (int leg = 0; leg < 4; leg++) {
      set_site(leg, x_default, y_start + 30, z_default);
    }
    wait_all_reach();
    
    // 2. Snap legs back to start position one by one (Fast reset)
    move_speed = 10; // Super fast reposition
    
    // Reset Leg 0
    set_site(0, x_default, y_start + 30, z_up); wait_all_reach();
    set_site(0, x_default, y_start, z_default); wait_all_reach();
    
    // Reset Leg 3
    set_site(3, x_default, y_start + 30, z_up); wait_all_reach();
    set_site(3, x_default, y_start, z_default); wait_all_reach();
    
    // Reset Leg 1
    set_site(1, x_default, y_start + 30, z_up); wait_all_reach();
    set_site(1, x_default, y_start, z_default); wait_all_reach();
    
    // Reset Leg 2
    set_site(2, x_default, y_start + 30, z_up); wait_all_reach();
    set_site(2, x_default, y_start, z_default); wait_all_reach();
  }
  stand();
}
/* - The Pee (Command 'p')
   - Balances on 3 legs and lifts one rear leg high
*/
/* - The Pee (Command 'p')
   - Fixed: Leg now lifts UP (Z -> -10) and OUT (Y -> 70)
*/
void dog_pee() {
  Serial.println("Marking Territory...");
  move_speed = 3;
  
  // 1. Shift body weight to the LEFT to balance
  // We move the standing legs (0, 1, 2) slightly to the Right to counterbalance
  set_site(0, x_default, y_start + 20, z_default); 
  set_site(1, x_default, y_start + 20, z_default);
  set_site(2, x_default, y_start + 20, z_default);
  // Keep Leg 3 at default for a split second before lifting
  set_site(3, x_default, y_start, z_default);
  wait_all_reach();
  
  // 2. Lift Rear Right Leg (Leg 3) HIGH and OUT
  move_speed = 2; // Move slowly
  
  // FIX IS HERE: 
  // Z = -10 (Close to body/High up)
  // Y = y_start + 70 (Far out to the side)
  set_site(3, x_default, y_start + 70, -10); 
  wait_all_reach();
  
  delay(1000); // Hold the pose
  
  // 3. Wiggle it a bit (Shake action)
  for(int i=0; i<3; i++){
     set_site(3, x_default, y_start + 70, -5); wait_all_reach(); // Lift higher
     set_site(3, x_default, y_start + 70, -15); wait_all_reach(); // Drop slightly
  }

  // 4. Put it down slowly
  move_speed = 3;
  set_site(3, x_default, y_start + 20, z_default); 
  wait_all_reach();
  
  // 5. Return entire body to center
  stand();
}

/* - The Stomp (Command 'e')
   - Aggressive stepping in place
*/
void angry_stomp() {
  Serial.println("Angry Stomp!");
  stand();
  wait_all_reach();
  
  for(int i=0; i<4; i++){
    move_speed = 10; // Very Fast
    
    // Lift Front Right High
    set_site(0, x_default, y_start, z_default - 50); 
    wait_all_reach();
    delay(50);
    // Slam Down
    set_site(0, x_default, y_start, z_default); 
    wait_all_reach();
    
    // Lift Front Left High
    set_site(1, x_default, y_start, z_default - 50); 
    wait_all_reach();
    delay(50);
    // Slam Down
    set_site(1, x_default, y_start, z_default); 
    wait_all_reach();
  }
}
/* - High Five / Beg (Command '/')
   - Robot sits on back legs and lifts front legs high
*/
/* - Puppy Beg & Wave (Command '/')
   - Sits on back legs
   - Front legs wave up and down
*/
/* - Puppy Beg & Wave (Command '/')
   - Sits on back legs
   - Front legs Wave Side-to-Side (Hello Gesture)
*/
void high_five() {
  Serial.println("Puppy Wave...");
  move_speed = 3;
  
  // 1. Sit Down on Back Legs (1 & 3)
  set_site(1, x_default, y_start, z_boot); 
  set_site(3, x_default, y_start, z_boot);
  wait_all_reach();
  
  // 2. Lift Front Legs (0 & 2) High for the wave
  move_speed = 3;
  // Lift Z high (-50) and keep X normal
  set_site(0, x_default, y_start, z_default - 50); 
  set_site(2, x_default, y_start, z_default - 50); 
  wait_all_reach();
  
  // 3. Side-to-Side Wave Gesture (Repeat 4 times)
  int wave_amp = 30; // How wide the wave is
  
  for(int i=0; i<4; i++) {
    move_speed = 5; // Medium speed for visibility
    
    // Wave OUT (Hands move away from body)
    set_site(0, x_default + wave_amp, y_start, z_default - 50); 
    set_site(2, x_default + wave_amp, y_start, z_default - 50);
    wait_all_reach();
    
    // Wave IN (Hands move close to head)
    set_site(0, x_default - 10, y_start, z_default - 50); 
    set_site(2, x_default - 10, y_start, z_default - 50);
    wait_all_reach();
  }
  
  // 4. Return to simple beg pose (arms up) briefly
  set_site(0, x_default, y_start, z_default - 40); 
  set_site(2, x_default, y_start, z_default - 40);
  wait_all_reach();
}
/*---------------------------------------------------------------------------*/
void turn_left()
{
    move_speed = spot_turn_speed;
    if (site_now[3][1] == y_start)
    {
      //leg 3&1 move
      set_site(3, x_default + x_offset, y_start, z_up);
      wait_all_reach();

      set_site(0, turn_x1 - x_offset, turn_y1, z_default);
      set_site(1, turn_x0 - x_offset, turn_y0, z_default);
      set_site(2, turn_x1 + x_offset, turn_y1, z_default);
      set_site(3, turn_x0 + x_offset, turn_y0, z_up);
      wait_all_reach();

      set_site(3, turn_x0 + x_offset, turn_y0, z_default);
      wait_all_reach();

      set_site(0, turn_x1 + x_offset, turn_y1, z_default);
      set_site(1, turn_x0 + x_offset, turn_y0, z_default);
      set_site(2, turn_x1 - x_offset, turn_y1, z_default);
      set_site(3, turn_x0 - x_offset, turn_y0, z_default);
      wait_all_reach();

      set_site(1, turn_x0 + x_offset, turn_y0, z_up);
      wait_all_reach();

      set_site(0, x_default + x_offset, y_start, z_default);
      set_site(1, x_default + x_offset, y_start, z_up);
      set_site(2, x_default - x_offset, y_start + y_step, z_default);
      set_site(3, x_default - x_offset, y_start + y_step, z_default);
      wait_all_reach();

      set_site(1, x_default + x_offset, y_start, z_default);
      wait_all_reach();
    }
    else
    {
      //leg 0&2 move
      set_site(0, x_default + x_offset, y_start, z_up);
      wait_all_reach();

      set_site(0, turn_x0 + x_offset, turn_y0, z_up);
      set_site(1, turn_x1 + x_offset, turn_y1, z_default);
      set_site(2, turn_x0 - x_offset, turn_y0, z_default);
      set_site(3, turn_x1 - x_offset, turn_y1, z_default);
      wait_all_reach();

      set_site(0, turn_x0 + x_offset, turn_y0, z_default);
      wait_all_reach();

      set_site(0, turn_x0 - x_offset, turn_y0, z_default);
      set_site(1, turn_x1 - x_offset, turn_y1, z_default);
      set_site(2, turn_x0 + x_offset, turn_y0, z_default);
      set_site(3, turn_x1 + x_offset, turn_y1, z_default);
      wait_all_reach();

      set_site(2, turn_x0 + x_offset, turn_y0, z_up);
      wait_all_reach();

      set_site(0, x_default - x_offset, y_start + y_step, z_default);
      set_site(1, x_default - x_offset, y_start + y_step, z_default);
      set_site(2, x_default + x_offset, y_start, z_up);
      set_site(3, x_default + x_offset, y_start, z_default);
      wait_all_reach();

      set_site(2, x_default + x_offset, y_start, z_default);
      wait_all_reach();
    }
}

/*
  - spot turn to right
  - blocking function
  - parameter step steps wanted to turn
   ---------------------------------------------------------------------------*/
void turn_right()
{
    move_speed = spot_turn_speed;

    if (site_now[2][1] == y_start)
    {
      //leg 2&0 move
      set_site(2, x_default + x_offset, y_start, z_up);
      wait_all_reach();

      set_site(0, turn_x0 - x_offset, turn_y0, z_default);
      set_site(1, turn_x1 - x_offset, turn_y1, z_default);
      set_site(2, turn_x0 + x_offset, turn_y0, z_up);
      set_site(3, turn_x1 + x_offset, turn_y1, z_default);
      wait_all_reach();

      set_site(2, turn_x0 + x_offset, turn_y0, z_default);
      wait_all_reach();

      set_site(0, turn_x0 + x_offset, turn_y0, z_default);
      set_site(1, turn_x1 + x_offset, turn_y1, z_default);
      set_site(2, turn_x0 - x_offset, turn_y0, z_default);
      set_site(3, turn_x1 - x_offset, turn_y1, z_default);
      wait_all_reach();

      set_site(0, turn_x0 + x_offset, turn_y0, z_up);
      wait_all_reach();

      set_site(0, x_default + x_offset, y_start, z_up);
      set_site(1, x_default + x_offset, y_start, z_default);
      set_site(2, x_default - x_offset, y_start + y_step, z_default);
      set_site(3, x_default - x_offset, y_start + y_step, z_default);
      wait_all_reach();

      set_site(0, x_default + x_offset, y_start, z_default);
      wait_all_reach();
    }
    else
    {
      //leg 1&3 move
      set_site(1, x_default + x_offset, y_start, z_up);
      wait_all_reach();

      set_site(0, turn_x1 + x_offset, turn_y1, z_default);
      set_site(1, turn_x0 + x_offset, turn_y0, z_up);
      set_site(2, turn_x1 - x_offset, turn_y1, z_default);
      set_site(3, turn_x0 - x_offset, turn_y0, z_default);
      wait_all_reach();

      set_site(1, turn_x0 + x_offset, turn_y0, z_default);
      wait_all_reach();

      set_site(0, turn_x1 - x_offset, turn_y1, z_default);
      set_site(1, turn_x0 - x_offset, turn_y0, z_default);
      set_site(2, turn_x1 + x_offset, turn_y1, z_default);
      set_site(3, turn_x0 + x_offset, turn_y0, z_default);
      wait_all_reach();

      set_site(3, turn_x0 + x_offset, turn_y0, z_up);
      wait_all_reach();

      set_site(0, x_default - x_offset, y_start + y_step, z_default);
      set_site(1, x_default - x_offset, y_start + y_step, z_default);
      set_site(2, x_default + x_offset, y_start, z_default);
      set_site(3, x_default + x_offset, y_start, z_up);
      wait_all_reach();

      set_site(3, x_default + x_offset, y_start, z_default);
      wait_all_reach();
    }
}

/*
  - go forward
  - blocking function
  - parameter step steps wanted to go
   ---------------------------------------------------------------------------*/
void step_forward()
{
    move_speed = leg_move_speed;

    if (site_now[2][1] == y_start)
    {
      //leg 2&1 move
      set_site(2, x_default + x_offset, y_start, z_up);
      wait_all_reach();
      set_site(2, x_default + x_offset, y_start + 2 * y_step, z_up);
      wait_all_reach();
      set_site(2, x_default + x_offset, y_start + 2 * y_step, z_default);
      wait_all_reach();

      move_speed = body_move_speed;

      set_site(0, x_default + x_offset, y_start, z_default);
      set_site(1, x_default + x_offset, y_start + 2 * y_step, z_default);
      set_site(2, x_default - x_offset, y_start + y_step, z_default);
      set_site(3, x_default - x_offset, y_start + y_step, z_default);
      wait_all_reach();

      move_speed = leg_move_speed;

      set_site(1, x_default + x_offset, y_start + 2 * y_step, z_up);
      wait_all_reach();
      set_site(1, x_default + x_offset, y_start, z_up);
      wait_all_reach();
      set_site(1, x_default + x_offset, y_start, z_default);
      wait_all_reach();
    }
    else
    {
      //leg 0&3 move
      set_site(0, x_default + x_offset, y_start, z_up);
      wait_all_reach();
      set_site(0, x_default + x_offset, y_start + 2 * y_step, z_up);
      wait_all_reach();
      set_site(0, x_default + x_offset, y_start + 2 * y_step, z_default);
      wait_all_reach();

      move_speed = body_move_speed;

      set_site(0, x_default - x_offset, y_start + y_step, z_default);
      set_site(1, x_default - x_offset, y_start + y_step, z_default);
      set_site(2, x_default + x_offset, y_start, z_default);
      set_site(3, x_default + x_offset, y_start + 2 * y_step, z_default);
      wait_all_reach();

      move_speed = leg_move_speed;

      set_site(3, x_default + x_offset, y_start + 2 * y_step, z_up);
      wait_all_reach();
      set_site(3, x_default + x_offset, y_start, z_up);
      wait_all_reach();
      set_site(3, x_default + x_offset, y_start, z_default);
      wait_all_reach();
    }
}

/*
  - go back
  - blocking function
  - parameter step steps wanted to go
   ---------------------------------------------------------------------------*/
void step_back()
{
    move_speed = leg_move_speed;
    if (site_now[3][1] == y_start)
    {
      //leg 3&0 move
      set_site(3, x_default + x_offset, y_start, z_up);
      wait_all_reach();
      set_site(3, x_default + x_offset, y_start + 2 * y_step, z_up);
      wait_all_reach();
      set_site(3, x_default + x_offset, y_start + 2 * y_step, z_default);
      wait_all_reach();

      move_speed = body_move_speed;

      set_site(0, x_default + x_offset, y_start + 2 * y_step, z_default);
      set_site(1, x_default + x_offset, y_start, z_default);
      set_site(2, x_default - x_offset, y_start + y_step, z_default);
      set_site(3, x_default - x_offset, y_start + y_step, z_default);
      wait_all_reach();

      move_speed = leg_move_speed;

      set_site(0, x_default + x_offset, y_start + 2 * y_step, z_up);
      wait_all_reach();
      set_site(0, x_default + x_offset, y_start, z_up);
      wait_all_reach();
      set_site(0, x_default + x_offset, y_start, z_default);
      wait_all_reach();
    }
    else
    {
      //leg 1&2 move
      set_site(1, x_default + x_offset, y_start, z_up);
      wait_all_reach();
      set_site(1, x_default + x_offset, y_start + 2 * y_step, z_up);
      wait_all_reach();
      set_site(1, x_default + x_offset, y_start + 2 * y_step, z_default);
      wait_all_reach();

      move_speed = body_move_speed;

      set_site(0, x_default - x_offset, y_start + y_step, z_default);
      set_site(1, x_default - x_offset, y_start + y_step, z_default);
      set_site(2, x_default + x_offset, y_start + 2 * y_step, z_default);
      set_site(3, x_default + x_offset, y_start, z_default);
      wait_all_reach();

      move_speed = leg_move_speed;

      set_site(2, x_default + x_offset, y_start + 2 * y_step, z_up);
      wait_all_reach();
      set_site(2, x_default + x_offset, y_start, z_up);
      wait_all_reach();
      set_site(2, x_default + x_offset, y_start, z_default);
      wait_all_reach();
    }
}

// add by RegisHsu

void body_left(int i)
{
  set_site(0, site_now[0][0] + i, KEEP, KEEP);
  set_site(1, site_now[1][0] + i, KEEP, KEEP);
  set_site(2, site_now[2][0] - i, KEEP, KEEP);
  set_site(3, site_now[3][0] - i, KEEP, KEEP);
  wait_all_reach();
}

void body_right(int i)
{
  set_site(0, site_now[0][0] - i, KEEP, KEEP);
  set_site(1, site_now[1][0] - i, KEEP, KEEP);
  set_site(2, site_now[2][0] + i, KEEP, KEEP);
  set_site(3, site_now[3][0] + i, KEEP, KEEP);
  wait_all_reach();
}

void hand_wave(int i)
{
  float x_tmp;
  float y_tmp;
  float z_tmp;
  move_speed = 1;
  if (site_now[3][1] == y_start)
  {
    body_right(15);
    x_tmp = site_now[2][0];
    y_tmp = site_now[2][1];
    z_tmp = site_now[2][2];
    move_speed = body_move_speed;
    for (int j = 0; j < i; j++)
    {
      set_site(2, turn_x1, turn_y1, 50);
      wait_all_reach();
      set_site(2, turn_x0, turn_y0, 50);
      wait_all_reach();
    }
    set_site(2, x_tmp, y_tmp, z_tmp);
    wait_all_reach();
    move_speed = 1;
    body_left(15);
  }
  else
  {
    body_left(15);
    x_tmp = site_now[0][0];
    y_tmp = site_now[0][1];
    z_tmp = site_now[0][2];
    move_speed = body_move_speed;
    for (int j = 0; j < i; j++)
    {
      set_site(0, turn_x1, turn_y1, 50);
      wait_all_reach();
      set_site(0, turn_x0, turn_y0, 50);
      wait_all_reach();
    }
    set_site(0, x_tmp, y_tmp, z_tmp);
    wait_all_reach();
    move_speed = 1;
    body_right(15);
  }
}

void hand_shake(int i)
{
  float x_tmp;
  float y_tmp;
  float z_tmp;
  move_speed = 1;
  if (site_now[3][1] == y_start)
  {
    body_right(15);
    x_tmp = site_now[2][0];
    y_tmp = site_now[2][1];
    z_tmp = site_now[2][2];
    move_speed = body_move_speed;
    for (int j = 0; j < i; j++)
    {
      set_site(2, x_default - 30, y_start + 2 * y_step, 55);
      wait_all_reach();
      set_site(2, x_default - 30, y_start + 2 * y_step, 10);
      wait_all_reach();
    }
    set_site(2, x_tmp, y_tmp, z_tmp);
    wait_all_reach();
    move_speed = 1;
    body_left(15);
  }
  else
  {
    body_left(15);
    x_tmp = site_now[0][0];
    y_tmp = site_now[0][1];
    z_tmp = site_now[0][2];
    move_speed = body_move_speed;
    for (int j = 0; j < i; j++)
    {
      set_site(0, x_default - 30, y_start + 2 * y_step, 55);
      wait_all_reach();
      set_site(0, x_default - 30, y_start + 2 * y_step, 10);
      wait_all_reach();
    }
    set_site(0, x_tmp, y_tmp, z_tmp);
    wait_all_reach();
    move_speed = 1;
    body_right(15);
  }
}

void head_up(int i)
{
  set_site(0, KEEP, KEEP, site_now[0][2] - i);
  set_site(1, KEEP, KEEP, site_now[1][2] + i);
  set_site(2, KEEP, KEEP, site_now[2][2] - i);
  set_site(3, KEEP, KEEP, site_now[3][2] + i);
  wait_all_reach();
}

void head_down(int i)
{
  set_site(0, KEEP, KEEP, site_now[0][2] + i);
  set_site(1, KEEP, KEEP, site_now[1][2] - i);
  set_site(2, KEEP, KEEP, site_now[2][2] + i);
  set_site(3, KEEP, KEEP, site_now[3][2] - i);
  wait_all_reach();
}

void body_dance(int i)
{
  float x_tmp;
  float y_tmp;
  float z_tmp;
  float body_dance_speed = 2;
  sit();
  move_speed = 1;
  set_site(0, x_default, y_default, KEEP);
  set_site(1, x_default, y_default, KEEP);
  set_site(2, x_default, y_default, KEEP);
  set_site(3, x_default, y_default, KEEP);
  wait_all_reach();
  //stand();
  set_site(0, x_default, y_default, z_default - 20);
  set_site(1, x_default, y_default, z_default - 20);
  set_site(2, x_default, y_default, z_default - 20);
  set_site(3, x_default, y_default, z_default - 20);
  wait_all_reach();
  move_speed = body_dance_speed;
  head_up(30);
  for (int j = 0; j < i; j++)
  {
    if (j > i / 4)
      move_speed = body_dance_speed * 2;
    if (j > i / 2)
      move_speed = body_dance_speed * 3;
    set_site(0, KEEP, y_default - 20, KEEP);
    set_site(1, KEEP, y_default + 20, KEEP);
    set_site(2, KEEP, y_default - 20, KEEP);
    set_site(3, KEEP, y_default + 20, KEEP);
    wait_all_reach();
    set_site(0, KEEP, y_default + 20, KEEP);
    set_site(1, KEEP, y_default - 20, KEEP);
    set_site(2, KEEP, y_default + 20, KEEP);
    set_site(3, KEEP, y_default - 20, KEEP);
    wait_all_reach();
  }
  move_speed = body_dance_speed;
  head_down(30);
}


/*
  - microservos service /timer interrupt function/50Hz
  - when set site expected,this function move the end point to it in a straight line
  - temp_speed[4][3] should be set before set expect site,it make sure the end point
   move in a straight line,and decide move speed.
   ---------------------------------------------------------------------------*/
void servo_service(void)
{
  sei();
  static float alpha, beta, gamma;

  for (int i = 0; i < 4; i++)
  {
    for (int j = 0; j < 3; j++)
    {
      if (abs(site_now[i][j] - site_expect[i][j]) >= abs(temp_speed[i][j]))
        site_now[i][j] += temp_speed[i][j];
      else
        site_now[i][j] = site_expect[i][j];
    }

    cartesian_to_polar(alpha, beta, gamma, site_now[i][0], site_now[i][1], site_now[i][2]);
    polar_to_servo(i, alpha, beta, gamma);
  }
  
  rest_counter++;
}

/*
  - set one of end points' expect site
  - this founction will set temp_speed[4][3] at same time
  - non - blocking function
   ---------------------------------------------------------------------------*/
void set_site(int leg, float x, float y, float z)
{
  float length_x = 0, length_y = 0, length_z = 0;

  if (x != KEEP)
    length_x = x - site_now[leg][0];
  if (y != KEEP)
    length_y = y - site_now[leg][1];
  if (z != KEEP)
    length_z = z - site_now[leg][2];

  float length = sqrt(pow(length_x, 2) + pow(length_y, 2) + pow(length_z, 2));

  temp_speed[leg][0] = length_x / length * move_speed * speed_multiple;
  temp_speed[leg][1] = length_y / length * move_speed * speed_multiple;
  temp_speed[leg][2] = length_z / length * move_speed * speed_multiple;

  if (x != KEEP)
    site_expect[leg][0] = x;
  if (y != KEEP)
    site_expect[leg][1] = y;
  if (z != KEEP)
    site_expect[leg][2] = z;
}

/*
  - wait one of end points move to expect site
  - blocking function
   ---------------------------------------------------------------------------*/
void wait_reach(int leg)
{
  while (1)
    if (site_now[leg][0] == site_expect[leg][0])
      if (site_now[leg][1] == site_expect[leg][1])
        if (site_now[leg][2] == site_expect[leg][2])
          break;
}

/*
  - wait all of end points move to expect site
  - blocking function
   ---------------------------------------------------------------------------*/
void wait_all_reach(void)
{
  for (int i = 0; i < 4; i++)
    wait_reach(i);
}

/*
  - trans site from cartesian to polar
  - mathematical model 2/2
   ---------------------------------------------------------------------------*/
void cartesian_to_polar(volatile float &alpha, volatile float &beta, volatile float &gamma, volatile float x, volatile float y, volatile float z)
{
  //calculate w-z degree
  float v, w;
  w = (x >= 0 ? 1 : -1) * (sqrt(pow(x, 2) + pow(y, 2)));
  v = w - length_c;
  alpha = atan2(z, v) + acos((pow(length_a, 2) - pow(length_b, 2) + pow(v, 2) + pow(z, 2)) / 2 / length_a / sqrt(pow(v, 2) + pow(z, 2)));
  beta = acos((pow(length_a, 2) + pow(length_b, 2) - pow(v, 2) - pow(z, 2)) / 2 / length_a / length_b);
  //calculate x-y-z degree
  gamma = (w >= 0) ? atan2(y, x) : atan2(-y, -x);
  //trans degree pi->180
  alpha = alpha / pi * 180;
  beta = beta / pi * 180;
  gamma = gamma / pi * 180;
}

/*
  - trans site from polar to microservos
  - mathematical model map to fact
  - the errors saved in eeprom will be add
   ---------------------------------------------------------------------------*/
void polar_to_servo(int leg, float alpha, float beta, float gamma)
{
  if (leg == 0)
  {
    alpha = 90 - alpha;
    beta = beta;
    gamma += 90;
  }
  else if (leg == 1)
  {
    alpha += 90;
    beta = 180 - beta;
    gamma = 90 - gamma;
  }
  else if (leg == 2)
  {
    alpha += 90;
    beta = 180 - beta;
    gamma = 90 - gamma;
  }
  else if (leg == 3)
  {
    alpha = 90 - alpha;
    beta = beta;
    gamma += 90;
  }

  servo[leg][0].write(alpha);
  servo[leg][1].write(beta);
  servo[leg][2].write(gamma);
}
