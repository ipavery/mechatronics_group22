#include "xc.h"

#pragma config FNOSC = LPFRC
#pragma config OSCIOFNC = OFF
#pragma config SOSCSRC = DIG

int OC3_steps = 0;
int OC2_steps = 0;
int timer1_flag = 0;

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
    _SMPI = 2;    // AD1CON2<6:2> -- Each conversion sent to 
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
    _CSS11 = 1;
    _CSS10 = 1;
    _CSS9 = 1;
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
    // sets pin 10 as digital input 
    _TRISA4 = 1;
    // pin 11 as analog input
    _TRISB7 = 1; 
    _ANSB7 = 1; 
    // pin 12 as digital output
    _TRISB8 = 0;
    _ANSB8 = 0;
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
    _ANSB15 = 1;

} 
void config_oc_timer(void){
    OC1CON2bits.SYNCSEL = 0x1F;
    OC1CON1bits.OCTSEL = 0b111;
    OC1CON1bits.OCM = 0b000;
    OC1CON2bits.OCTRIG = 0;

    OC2CON2bits.SYNCSEL = 0x1F;
    OC2CON1bits.OCTSEL = 0b111;
    OC2CON1bits.OCM = 0b110;
    OC2CON2bits.OCTRIG = 0;

    _OC2IF = 0;
    _OC2IP = 4;
    _OC2IE = 1;
    
    OC3CON2bits.SYNCSEL = 0x1F;
    OC3CON1bits.OCTSEL = 0b111;
    OC3CON1bits.OCM = 0b110;
    OC3CON2bits.OCTRIG = 0;
    
    _OC3IF = 0;
    _OC3IP = 5;
    _OC3IE = 1;

    IFS0bits.T1IF = 0; //Clear the Timer1 interrupt status flag
    IEC0bits.T1IE = 1; //Enable Timer1 interrupts
}
void define(void){
  #define CL _RB2 // center line qrd
  #define LL _RA2 // left line qrd 
  #define RL _RA3 // right line qrd
  #define FL _RA4 // far line qrd
  #define WF ADC1BUF9 // wall front
  #define WL ADC1BUF10 // wall left
  #define WR ADC1BUF11 // wall right
  #define BALL_COLLECTION ADC1BUF12 // ir sensor for ball collection
  #define LASER_SENSOR ADC1BUF7 // ir sensor for laser milestone
  #define BLACK_BALL _RB9 // qrd for ball, black = 1, white = 0
  #define LASER _RB8

  // line following - milestone 7
  #define CONSTANT 1000
  #define SLOW 500 // for slow turn
  #define HARD 500 // for hard turn
  #define TURNING 1500

  #define SPEED_MED 1500
  #define SPEED_HIGH 1000
  #define STEPS_90DEG 510 // number of steps to turn 90 deg // might be 470 (different milestone) 

  #define THRESHOLD 600 // wall
  #define FRONT_THRESHOLD 600 // front wall
  #define IR_THRESHOLD 500

  #define SERVO_PERIOD 4999 // OC1RS for servo - always stays at this value. change duty cycle to change angle
  #define HOLDING_BALL 450 // duty cycle for servo angle to hold ball
  #define RELEASE_BALL 700 // duty cycle for servo to release ball
  #define INITIAL 500 // initial angle for laser
}

enum {FWD, L, R, HL, HR} line;

  // line following - milestone 7
  #define CONSTANT 1000
  #define SLOW 500 // for slow turn
  #define HARD 400 // for hard turn
  #define TURNING 1500

int main(void) {

    _RCDIV = 0;
    line = FWD;
    
    // ! = seeing line, less than

    while(1){
        switch (line){
            case FWD:
                OC2RS = CONSTANT;
                OC2R = OC2RS / 2;
                OC3RS = CONSTANT;
                OC3R = OC3RS / 2;
                if (!CL && !LL && RL ){
                    line = L;
                }
                if (!CL && LL && !RL){
                    line = R;
                }
                if (CL && !LL ){
                    line = HL;
                }
                if (CL && !RL){
                    line = HR;
                }
                break;
            case L:
                OC2RS = TURNING;
                OC2R = OC2RS / 2;
                OC3RS = SLOW;
                OC3R = OC3RS / 2;
                if (!CL  && LL  && RL){
                    line = FWD;
                }
                if (!CL  && !LL  && !RL){
                    line = FWD;
                }
                break;
            case R:
                OC2RS = SLOW;
                OC2R = OC2RS / 2;
                OC3RS = TURNING;
                OC3R = OC3RS / 2;
                if (!CL && LL && RL){
                    line = FWD;
                }
                if (!CL  && !LL  && !RL){
                    line = FWD;
                }
                break;
            case HL:
                OC2RS = TURNING;
                OC2R = OC2RS / 2;
                OC3RS = HARD;
                OC3R = OC3RS / 2;
                if (!CL && LL && RL ){
                  line = FWD;
                }
                if (!CL  && !LL  && !RL){
                    line = FWD;
                }
                if (!CL && !LL && RL){
                  line = L;
                }
                break;
            case HR:
                OC2RS = HARD;
                OC2R = OC2RS / 2;
                OC3RS = TURNING;
                OC3R = OC3RS / 2;
                if (!CL && LL && RL){
                  line = FWD;
                }
                if (!CL  && !LL  && !RL){
                    line = FWD;
                }
                if (CL < THRESHOLD && LL >= THRESHOLD && RL < THRESHOLD){
                  line = R;
                }
                break;
        } // end switch state

    } // end while loop
    return 0;
} // end main loop
    
        
