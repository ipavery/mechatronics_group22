/*
 * File:   newmainXC16.c
 * Author: ipa28
 *
 * Created on December 1, 2026, 4:11 PM
 */


#include "xc.h"
#define SERVO_PERIOD 4999 // OC1RS for servo - always stays at this value. change duty cycle to change angle

#pragma config FNOSC = LPFRC
#pragma config OSCIOFNC = OFF

int timer1_flag = 0;

void __attribute__((__interrupt__, __shadow__)) _T1Interrupt(void)
{
    /* Interrupt Service Routine code goes here */
    timer1_flag = 1;
    IFS0bits.T1IF = 0; //Reset Timer1 interrupt flag and Return from ISR
}

void wait(int ms) {
    T1CON = 0x00; //Stops the Timer1 and reset control reg.
    TMR1 = 0x00; //Clear contents of the timer register
    T1CONbits.TCKPS = 0b10; //set prescaler
    PR1 = ms; //Load the Period register with the value 0xFFFF
    IPC0bits.T1IP = 0x01; //Setup Timer1 interrupt for desired priority level
    // (This example assigns level 1 priority)
    
    timer1_flag = 0;
    T1CONbits.TON = 1; //Start Timer1 with prescaler settings at 1:1 and
    //clock source set to the internal instruction cycle
    while(!timer1_flag);
    timer1_flag = 0;
}


int main(void) {
    _RCDIV = 0;
    
    OC1CON2bits.SYNCSEL = 0x1F;
    OC1CON1bits.OCTSEL = 0b111;
    OC1CON1bits.OCM = 0b110; //start with servo pwm turned on
    OC1CON2bits.OCTRIG = 0;
    
    ANSA = 0;
    ANSB = 0;
    TRISA = 0;
    TRISB = 0;
    LATA = 0;
    LATB = 0;
    
    IFS0bits.T1IF = 0; //Clear the Timer1 interrupt status flag
    IEC0bits.T1IE = 1; //Enable Timer1 interrupts
  
    OC1RS = SERVO_PERIOD;
    while (1) {
    OC1R = 500;                                                                                                                                                                                                                                                                                   50;
    wait(3000);
    OC1R = 650;
    wait(3000);
    }
    return 0;
}
