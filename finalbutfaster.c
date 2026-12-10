#include "xc.h"

#pragma config FNOSC = LPFRC
#pragma config OSCIOFNC = OFF
#pragma config SOSCSRC = DIG
//#pragma config ICS = PGx3 //enable for debugging, but make sure not to use pin 9 and 10 while debugging

//global variables
int OC3_steps = 0;
int OC2_steps = 0;
int timer1_flag = 0;
int ball_collected = 0;
int ball_dropped_off = 0;

// configure everything
void config_ad(void){
    _ADON = 0;    // AD1CON1<15> -- Turn off A/D during config
    // AD1CON1 register
    _ADSIDL = 0;  // AD1CON1<13> -- A/D continues in idle mode
    _MODE12 = 1;  // AD1CON1<10> -- 12-bit A/D operation
    _FORM = 0;    // AD1CON1<9:8> -- Unsigned integer output
    _SSRC = 7;    // AD1CON1<7:4> -- Auto conversion (internal counter)
    _ASAM = 1;    // AD1CON1<2> -- Auto sampling
    // AD1CON2 register
    _PVCFG = 0;   // AD1CON2<15:14> -- Use VDD as positive
                  // ref voltage
    _NVCFG = 0;   // AD1CON2<13> -- Use VSS as negative
                  // ref voltage
    _BUFREGEN = 1;// AD1CON2<11> -- Result appears in buffer
                  // location corresponding to channel
    _CSCNA = 1;   // AD1CON2<10> -- Does not scan inputs
                  // specified in AD1CSSx registers (instead
                  // uses channels specified by CH0SA bits in
                  // AD1CHS register) -- Selecting '0' here
                  // probably makes writing to the AD1CSSL
                  // register unnecessary.
    _SMPI = 4;    // AD1CON2<6:2> -- Each conversion sent to 
                  // buffer
    _ALTS = 0;    // AD1CON2<0> -- Sample MUXA only
    // AD1CON3 register
    _ADRC = 0;    // AD1CON3<15> -- Use system clock
    _SAMC = 1;    // AD1CON3<12:8> -- Auto sample every A/D
                  // period TAD
    _ADCS = 0b00000011;    // AD1CON3<7:0> -- TAD needs to be at least 600 ns. Thus, _ADCS = 0b00000010 will give us the fastest AD clock given a 4 MHz system clock. 0b00000011 is slower than we could go, but still fast enough for our needs.
    // AD1CHS register
    //    _CH0NA = 0;   // AD1CHS<7:5> -- Use Vss as negative input
    //    _CH0SA = 0b00000; // AD1CHS<4:0> -- Use AN0 as positive input (pin 2)
    // AD1CSSL register
    AD1CSSL = 0;  // AD1CSSL<15:0> -- Skip all channels on 
                  // input scan -- see the CSCNA bits in
                  // AD1CON2
    
    // set pins 16, 17, and 18 to be scanned (these are the SHARPS)
    _CSS11 = 1;
    _CSS10 = 1;
    _CSS9 = 1;
    
    _CSS15 = 1; // scan pin 9 (laser photodiode)
    _CSS12 = 1; // set pin 15 as analog input
    _ADON = 1;    // AD1CON1<15> -- Turn on A/D
} 
void config_pins(void){
    ANSA = 0;
    ANSB = 0;
    TRISA = 0;
    TRISB = 0;
    LATA = 0;
    LATB = 0;
    // set pin 2, 3 as the direction pins
    _ANSA0 = 0;
    _ANSA1 = 0;
    // set pins 6,7,8 as digital inputs 
    _TRISB2 = 1; 
    _ANSB2 = 0;  
    _TRISA2 = 1;
    _ANSA2 = 0;
    _TRISA3 = 1;
    _ANSA3 = 0;
    // sets pin 10 as digital output. MOSFET for laser turn on. DON'T USE AS INPUT IT DOESN'T WORK
    _TRISA4 = 0;
    
    _TRISB4 = 1; // pin 9 is analog input for laser photodiode
    _ANSB4 = 1; // enable analog input on pin 9
    
    // pin 11 as analog input (this is set as laser photodiode input. pin 11 doesn't actually have analog input, problem?)
    // if ball collection photodiode can use digital input, we can switch laser photodiode to pin 15 because pin 15 has analog
    // now we're not using pin 11 i think
    //_TRISB7 = 1; 
    //_ANSB7 = 1; 
    // pin 12 as digital input. Far Left QRD 
    _TRISB8 = 1;
    //_ANSB8 = 0;
    // set pin 13 as digital input
    _TRISB9 = 1;
    // pin 15 as analog input
    _TRISB12 = 1; 
    _ANSB12 = 1; 
    // set pins 16,17,18 as analog inputs
    _TRISB13 = 1; 
    _ANSB13 = 1;  
    _TRISB14 = 1;
    _ANSB14 = 1;
    _TRISB15 = 1;
    _ANSB15 = 1; // set pin 10 as analog input

} 
void config_oc_timer(void){
    OC1CON2bits.SYNCSEL = 0x1F;
    OC1CON1bits.OCTSEL = 0b111;
    OC1CON1bits.OCM = 0b110;
    OC1CON2bits.OCTRIG = 0;    

    OC2CON2bits.SYNCSEL = 0x1F;
    OC2CON1bits.OCTSEL = 0b111;
    OC2CON1bits.OCM = 0b000;
    OC2CON2bits.OCTRIG = 0;

    _OC2IF = 0;
    _OC2IP = 4;
    _OC2IE = 1;
    
    OC3CON2bits.SYNCSEL = 0x1F;
    OC3CON1bits.OCTSEL = 0b111;
    OC3CON1bits.OCM = 0b000;
    OC3CON2bits.OCTRIG = 0;
    
    _OC3IF = 0;
    _OC3IP = 4;
    _OC3IE = 1;

    IFS0bits.T1IF = 0; //Clear the Timer1 interrupt status flag
    IEC0bits.T1IE = 1; //Enable Timer1 interrupts
}
void define(void){
  #define CL _RB2 // center line qrd
  #define LL _RA2 // left line qrd 
  #define RL _RA3 // right line qrd
  #define FL _RB8 // far line qrd
  #define WF ADC1BUF9 // wall front
  #define WL ADC1BUF10 // wall left
  #define WR ADC1BUF11 // wall right
  #define BALL_COLLECTION_PHOTODIODE ADC1BUF12 // ir sensor for ball collection (pin 15)
  #define LASER_SENSOR ADC1BUF15 // ir sensor for laser milestone on (should be pin 9)
  #define BLACK_BALL _RB9 // qrd for ball, black = 1, white = 0
  #define LASER_PIN _RA4

  // line following 
  #define LINE_FOLLOWING_MED_SPEED 400 //500
  #define LINE_FOLLOWING_SLOW_SPEED 2000 // for hard turn - NOT USED
  #define LINE_FOLLOWING_SLOWISH_SPEED 1100 // for soft turn - 1200
  #define LINE_FOLLOWING_FAST_SPEED 400 //400

  #define SPEED_MED 440 //500
  #define SPEED_HIGH 440 //500
  #define STEPS_90DEG 470 // number of steps to turn 90 deg // might be 470 (different milestone) 
  #define STEPS_90DEG_IN_PLACE 240 // number of steps to turn 90 deg // might be 470 (different milestone) 230 was too much in the cyn. so we are trying 210 - sam

  #define WALL_LR_THRESHOLD 550 // left-right wall
  #define FRONT_THRESHOLD 450 // front wall
  #define IR_THRESHOLD 1750 // for photodiode sensing ball collection

  #define SERVO_PERIOD 4999 // OC1RS for servo - always stays at this value. change duty cycle to change angle
  #define HOLDING_BALL 400 // duty cycle for servo angle to hold ball
  #define RELEASE_BALL 700 // duty cycle for servo to release ball
  #define INITIAL_BALL_SERVO_ANGLE 400 // initial angle for ball servo

  #define INITIAL_LASER_SERVO_ANGLE 500
  #define FINAL_LASER_SERVO_ANGLE 600
}
void __attribute__((interrupt, no_auto_psv)) _OC2Interrupt(void){
  _OC2IF = 0;
  OC2_steps++;
}
void __attribute__((interrupt, no_auto_psv)) _OC3Interrupt(void){
  _OC3IF = 0;
  OC3_steps++;
}
void __attribute__((__interrupt__, __shadow__)) _T1Interrupt(void){
    /* Interrupt Service Routine code goes here */
    timer1_flag = 1;
    IFS0bits.T1IF = 0; //Reset Timer1 interrupt flag and Return from ISR
}

// states
enum {LINE, CANYON, COLLECTION, DROPOFF, ENTER_LANDER_AND_LASER, STOP} task;
enum {FWD, L, R, HL, HR} line;

void check_all_states() {
  if (CL && LL && RL && (WR >= WALL_LR_THRESHOLD) && (WL >= WALL_LR_THRESHOLD)){
    task = CANYON;
  } else if ((BALL_COLLECTION_PHOTODIODE >= IR_THRESHOLD) && !ball_collected){
    task = COLLECTION;
  } else if (!CL && (WR >= WALL_LR_THRESHOLD) && (WL >= WALL_LR_THRESHOLD) && ball_collected & !ball_dropped_off){
    task = DROPOFF;
  } else if (!CL && !FL && ball_dropped_off){ //MAYBE IF THERE ARE PROBLEMS AND THE ROBOT TRYS TO ENTER TOO SOON, CHECK FLAGS BEFORE DOING THIS. 
    task = ENTER_LANDER_AND_LASER;
  } 
}

//turns until it sees the line. The direction indicated is if it needs to turn left (0) or right (1))
void turn_until_line(int direction){
    turn_off_motors();
    wait(100);
    _LATA0 = direction;
    _LATA1 = !direction;
    OC2RS = SPEED_HIGH;
    OC3RS = SPEED_HIGH;
    OC2R = OC2RS / 2;
    OC3R = OC3RS / 2;
    OC2CON1bits.OCM = 0b110;
    OC3CON1bits.OCM = 0b110;
    while (CL);
    //turn_off_motors();
    _LATA0 = 0; //set direction back to forwards to get ready for line following
    _LATA1 = 0;
}

void exit_lander(){
    OC2CON1bits.OCM = 0b110; //turn motor pwm on
    OC3CON1bits.OCM = 0b110;
    OC2RS = SPEED_HIGH;
    OC3RS = SPEED_HIGH;
    OC2R = OC2RS / 2;
    OC3R = OC3RS / 2;          
    _LATA0 = 0; //forwards!
    _LATA1 = 0;
    while (FL);
    turn_off_motors();
    drive_fwd(80);
    turn_until_line(0);
}

//line following functions:
void start_soft_left_turn() {
    OC2RS = LINE_FOLLOWING_SLOWISH_SPEED;
    OC2R = OC2RS / 2;
    OC3RS = LINE_FOLLOWING_MED_SPEED;
    OC3R = OC3RS / 2;
    start_motors();
}
void start_hard_left_turn() {
    OC2CON1bits.OCM = 0b000; // hard turns stop one motor to get really fast turn speed
    OC3RS = LINE_FOLLOWING_FAST_SPEED;
    OC3R = OC3RS / 2;
}
void start_soft_right_turn() {
    OC2RS = LINE_FOLLOWING_MED_SPEED;
    OC2R = OC2RS / 2;
    OC3RS = LINE_FOLLOWING_SLOWISH_SPEED;
    OC3R = OC3RS / 2;
    start_motors();
}
void start_hard_right_turn() {
    OC2RS = LINE_FOLLOWING_FAST_SPEED;
    OC2R = OC2RS / 2;
    OC3CON1bits.OCM = 0b000;
}
void start_fwd() {
    OC2RS = 450;
    OC2R = OC2RS / 2;
    OC3RS = 450;
    OC3R = OC3RS / 2;
    start_motors();
}
void start_motors() {
    OC2CON1bits.OCM = 0b110;
    OC3CON1bits.OCM = 0b110;
}
// end line following functions

// follow line is a state machine
void follow_line(){
    switch (line){
        // example: !CL is 1 when the middle QRD sees white
        // CL is 1 when middle QRD sees black
        case FWD:
            if (!CL && !LL && RL ){
                start_soft_left_turn();
                line = L;
            } else if (!CL && LL && !RL){ 
                start_soft_right_turn();
                line = R;
            }
            break;
        case L:
            if (!CL  && !RL){
                start_fwd();
                line = FWD;
            } else if (!CL  && !LL  && !RL){
                start_fwd();
                line = FWD;
            } else if (CL) {
                //transition to hard left if the center QRD leaves the line
                start_hard_left_turn();
                line = HL;
            }
            break;
        case R:
            if (!CL && !LL){
                start_fwd();
                line = FWD;
            } else if (!CL  && !LL  && !RL){
                start_fwd();
                line = FWD;
            } else if (CL) {
                //transition to hard right if the center QRD leaves the line
                start_hard_right_turn();
                line = HR;
            }
            break;
        case HL:
            // transition back to soft left turn if the center QRD comes back on
            if (!CL) {
                start_soft_left_turn();
                line = L;
            } else if (CL  && LL  && RL) {
                // just go forward if all lines are lost (helps entering the canyon)
                start_fwd();
                line = FWD;
            }
            break;
        case HR:
            // transition back to soft right turn if the center QRD comes back on
            if (!CL) {
                start_soft_right_turn();
                line = R;
            } else if (CL  && LL  && RL) {
                // just go forward if all lines are lost (helps entering the canyon)
                start_fwd();
                line = FWD;
            }
            break;
    } // end line switch state
} // end follow_line()

void do_collection() {
    // triggered from check_all_states in LINE state
    turn_off_motors();
    drive_backwards(150); //drive backwards to line up with the ball collection
    
    // turn right in place with wait functions so the steppers don't have to ramp up so fast
    wait(200);
    OC2_steps = 0;
    _LATA0 = 1;
    _LATA1 = 0;
    OC2RS = SPEED_MED;
    OC3RS = SPEED_MED;
    OC2R = OC2RS / 2;
    OC3R = OC3RS / 2;
    OC2CON1bits.OCM = 0b110;
    OC3CON1bits.OCM = 0b110;
    while (OC2_steps < 210); // fine tuned for collection
    // end right turn
    
    drive_fwd(550);
    wait(1000);

    //set motor directions to backwards and turn on pwm
    _LATA0 = 1;
    _LATA1 = 1;
    OC2CON1bits.OCM = 0b110;
    OC3CON1bits.OCM = 0b110;

    while (CL); // keep backing up until you hit the line

    drive_fwd(120);
    turn_until_line(0);

    ball_collected = 1; // set flag to indicate we have collected the ball
}

//new canyon code 
//compares left and right values, instead of using thresholds. -sam
void canyon2(){
    // this runs in a while until the center QRD senses the line again
    OC2RS = SPEED_HIGH;
    OC3RS = SPEED_HIGH;
    OC2R = OC2RS / 2;
    OC3R = OC3RS / 2;
    _LATA0 = 0; //go forward initially
    _LATA1 = 0;
    start_motors(); // make sure both motor pwms are on
    
    while(CL) {
        if ((WF >= FRONT_THRESHOLD) && (WL >= WR)){
            
           // turn right
            turn_right_90deg_in_place();
           
           start_motors();
           _LATA0 = 0; //go forward
           _LATA1 = 0;
           OC2RS = SPEED_HIGH;
            OC3RS = SPEED_HIGH;
        } else if ((WF >= FRONT_THRESHOLD) && (WR > WL)){
          
            // turn left
             turn_left_90deg_in_place();

              start_motors();
             _LATA0 = 0; //go forward
              _LATA1 = 0;
              OC2RS = SPEED_HIGH;
              OC3RS = SPEED_HIGH;
        } 
    } // end while loop
    drive_fwd(80); //100
    if (WL >= WR) {
        turn_until_line(1); // turn right if the wall is on the left
    } else if (WR >= WL) {
        turn_until_line(0); // turn left if the wall is on the left
    }
} 

// functions from ball drop off milestone
void turn_off_motors() {
    // DON'T CHANGE THIS PLZ -isaac
    OC2CON1bits.OCM = 0b000;
    OC3CON1bits.OCM = 0b000;
} 
void turn_right_90deg() {
    // turn right
    OC2_steps = 0;
    _LATA0 = 1; // could have them both going forward (both at 0) because one motor is turned off in this fn
    _LATA1 = 0;
    OC2RS = SPEED_MED; // speed is set in every drive function with global defines, but it could be better to have it as a function parameter
    OC3RS = SPEED_MED;
    OC2R = OC2RS / 2;
    OC3R = OC3RS / 2;
    OC2CON1bits.OCM = 0b110;
    OC3CON1bits.OCM = 0b000;
    while (OC2_steps < STEPS_90DEG);
    turn_off_motors(); //
} 
void turn_right_90deg_in_place() {
    // turn right in place with wait functions so the steppers don't have to ramp up so fast
    turn_off_motors();
    wait(100);
    OC2_steps = 0;
    _LATA0 = 1;
    _LATA1 = 0;
    OC2RS = SPEED_MED;
    OC3RS = SPEED_MED;
    OC2R = OC2RS / 2;
    OC3R = OC3RS / 2;
    OC3CON1bits.OCM = 0b110;
    OC2CON1bits.OCM = 0b110;
    while (OC2_steps < STEPS_90DEG_IN_PLACE);
    turn_off_motors();
    wait(100);
} 
void turn_left_90deg() {
    // turn left
    OC3_steps = 0;
    _LATA0 = 0;
    _LATA1 = 1;
    OC2RS = SPEED_MED;
    OC3RS = SPEED_MED;
    OC2R = 0;
    OC3R = OC3RS / 2;          
    OC2CON1bits.OCM = 0b110;
    OC3CON1bits.OCM = 0b110;
    while (OC3_steps < STEPS_90DEG);
    turn_off_motors();
} 
void turn_left_90deg_in_place() {
    // turn right in place with wait functions so the steppers don't have to ramp up so fast
    turn_off_motors();
    wait(100);
    OC3_steps = 0;
    _LATA0 = 0;
    _LATA1 = 1;
    OC2RS = SPEED_MED;
    OC3RS = SPEED_MED;
    OC2R = OC2RS / 2;
    OC3R = OC3RS / 2;
    OC2CON1bits.OCM = 0b110;
    OC3CON1bits.OCM = 0b110;
    while (OC3_steps < STEPS_90DEG_IN_PLACE);
    turn_off_motors();
    wait(100);
} 
void wait(int ms) {
    T1CON = 0x00; //Stops the Timer1 and reset control reg.
    TMR1 = 0x00; //Clear contents of the timer register
    T1CONbits.TCKPS = 0b10; //set prescaler
    PR1 = (ms/1000.0)*250000/64; //Load the Period register with the value 0xFFFF
    IPC0bits.T1IP = 5; //Setup Timer1 interrupt for desired priority level
    // (This example assigns level 1 priority)
    
    timer1_flag = 0;
    T1CONbits.TON = 1; //Start Timer1 with prescaler settings at 1:1 and
    //clock source set to the internal instruction cycle
    while(!timer1_flag);
    T1CONbits.TON = 0;
    timer1_flag = 0;
}
void drive_fwd(int steps) {
    // straight
    OC3_steps = 0;
    _LATA0 = 0;
    _LATA1 = 0;
    OC2RS = SPEED_HIGH;
    OC3RS = SPEED_HIGH;
    OC2R = OC2RS / 2;
    OC3R = OC3RS / 2;          
    OC2CON1bits.OCM = 0b110;
    OC3CON1bits.OCM = 0b110;
    while (OC3_steps < steps);
    turn_off_motors();
}
void drive_backwards(int steps) {
    // backwards
    OC3_steps = 0;
    _LATA0 = 1;
    _LATA1 = 1;
    OC2RS = SPEED_HIGH;
    OC3RS = SPEED_HIGH;
    OC2R = OC2RS / 2;
    OC3R = OC3RS / 2;          
    OC2CON1bits.OCM = 0b110;
    OC3CON1bits.OCM = 0b110;
    while (OC3_steps < steps);
    turn_off_motors();
}

void dropoff (){
  if (BLACK_BALL){
    turn_off_motors();
    wait(100);
    drive_backwards(150);
    turn_right_90deg_in_place();
    drive_fwd(250);
    // release ball
    OC1R = RELEASE_BALL;
    wait(250);
    drive_backwards(250);
    turn_until_line(0);
  } else if (!BLACK_BALL){
    turn_off_motors();
    wait(100);
    drive_backwards(150);
    turn_left_90deg_in_place();
    drive_fwd(250);
    // release ball
    OC1R = RELEASE_BALL;
    wait(250);
    drive_backwards(250);
    turn_until_line(1);
  }
  //ball_collected = 0;// now it has no ball again
  ball_dropped_off = 1;
}

void enter_the_lander(){
    drive_fwd(50);
    turn_left_90deg_in_place();
    drive_fwd(1000);
}

void laser_task(){
    turn_off_motors();
    _LATA4 = 0; // makes sure the laser starts off
    
    OC1R = INITIAL_LASER_SERVO_ANGLE;
    
        
    OC3_steps = 0;
    _LATA0 = 0;
    _LATA1 = 1;
    OC2RS = SPEED_MED;
    OC3RS = SPEED_MED;
    OC2R = OC2RS / 2;
    OC3R = OC3RS / 2;
    OC2CON1bits.OCM = 0b110;
    OC3CON1bits.OCM = 0b110;
    while (OC3_steps < 25);
    turn_off_motors();
    
    
    while(LASER_SENSOR < 1500 && OC1R < FINAL_LASER_SERVO_ANGLE){
        OC1R ++;
        wait(7);
    }
    _LATA4 = 1;
//  if (LASER_SENSOR <= IR_THRESHOLD){ // I don't know what the following five or so lines of code do, but this function seems to run without it. 
//    OC1R--;
//  }
//  if (LASER_SENSOR > IR_THRESHOLD){
//    _LATA4 = 1;
//  }
}
// Function to find maximum element
int findMaxIndex(int arr[], int array_size){
    
    int max = arr[0];
    int maxIndex = 0;

    // Compare array elements
    for (int i = 1; i < array_size; i++){
        if (arr[i] > max) {
            max = arr[i];
            maxIndex = i;
        }
    }

    return maxIndex;
}
void laser_task_array(){
    turn_off_motors();
    _LATA4 = 0; // move this to config pins. it makes sure the laser starts off
    
    int num_angles_to_test = FINAL_LASER_SERVO_ANGLE - INITIAL_LASER_SERVO_ANGLE; // servo will start at the initial angle and count up untill it arrives at the final angle. This number is the number of steps to take along the way..
    
    int ir_measurements[num_angles_to_test]; //array to store measurements
    
    OC1R = INITIAL_LASER_SERVO_ANGLE;
    for (int i = 0; i < num_angles_to_test; i++) {
        OC1R++;
        ir_measurements[i] = LASER_SENSOR;
        wait(10);
    }
    OC1R = findMaxIndex(ir_measurements, num_angles_to_test) + INITIAL_LASER_SERVO_ANGLE - 5; // find the index in the array with maximum brightness and move the servo to it
    wait(200);
    _LATA4 = 1;
}

int main(void) {
    _RCDIV = 0;
    config_oc_timer();
    config_pins();
    config_ad();
    define();
    
    OC1RS = SERVO_PERIOD;
    OC1R = HOLDING_BALL;
    OC2RS = LINE_FOLLOWING_MED_SPEED;
    OC3RS = LINE_FOLLOWING_MED_SPEED;
    OC2R = OC2RS / 2;
    OC3R = OC3RS / 2;
    
    wait(100);
    // get out of lander and turn left (all in the below function)
    exit_lander(); // be sure to comment this back in
    task = LINE; // start in line following state after exiting lander MAKE SURE YOU CHANGE THIS BACK TO LINE!!!!!
    //ball_collected = 1; // don't use this, unless you want to skip ball collection. 
    while(1) {
        switch (task){
            case LINE:
                follow_line();
                check_all_states(); // this function changes the state to the different tasks
                break;
            case COLLECTION:
                do_collection();
                task = LINE; // after collection is complete, transition to line following again
                break;
            case CANYON:
                canyon2();
                task = LINE; // after canyon is complete, transition to line following again
                break;
            case DROPOFF:
                dropoff();
                task = LINE;
                break;
            case ENTER_LANDER_AND_LASER:
                enter_the_lander(); //COMMENT THIS BACK IN
                laser_task_array(); // laser_task or laser_task_array. LAser_task_array is more robust
                task = STOP;
                break;
            case STOP:
                turn_off_motors();
                while(1);
        } // end task switch state
    }// end while
} // end main
