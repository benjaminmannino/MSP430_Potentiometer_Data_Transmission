#include <msp430.h>

unsigned int data[285] = {0};

int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;        // stop watchdog timer

    //-- Configure ADC
    ADCCTL0 &= ~ADCSHT;       // clear default sample and hold time
    ADCCTL0 |= ADCSHT_2;      // set sample-and-hold time to 16 clock cycles (b10)
    ADCCTL0 |= ADCON;         // set ADC to on

    ADCCTL1 |= ADCSSEL_1;     // set ADC clock source to ACLK = 32,768 Hz (b01)
    ADCCTL1 |= ADCDIV_0;      // set ADC clock divider to 1 (b000) default
    ADCCTL1 |= ADCSHP;        // set ADC to pulse sample mode

    ADCCTL2 &= ~ADCRES;       // clear default resolution
    ADCCTL2 |= ADCRES_0;      // set ADC resolution to 8-bit (b00), 10 clock-cycle conversion time
    ADCCTL2 |= ADCPDIV_2;     // set ADC clock pre-divider to 64 (b10)

    ADCMCTL0 |= ADCINCH_2;    // set ADC input to A2 (P1.2)

    // sample rate = ADCCLK / (t_sync + t_sample + t_convert)
    // ADCCLK = ADC_Source / (predivider * divider)
    // put eUSCI_A1 into SW (software) reset for UART
    UCA1CTLW0 |= UCSWRST;            // set bit 0 in control word register 0; see p357

    // configure eUSCI_A1 registers for UART Baud of 115200
    // (control word register 0 default bits are for UART asynchronous mode, 8-bit, LSB 1st,
    //  no parity, no address, no extra stop bit; p357)
    UCA1CTLW0 |= UCSSEL__SMCLK;      // set control word register 0 bits 6 & 7 to SMCLK=1MHz for BRCLK (see p357)
    UCA1BRW = 8;                     // set baud rate control word register prescalar to 8
                                     // (from N=1M/115200=8.68; low freq baud rate mode); see p358
    UCA1MCTLW = 0xD600;              // set eUSCI_A1 modulation control word register (from table; see p358 & p360)

    // configure port P4.3 for eUSCI w/ port function select registers (P4SEL1.3:P4SEL0.3) see p361
    P4SEL1 &= ~BIT3;                 // clear bit - Sets function as UART TX for P4.3
    P4SEL0 |= BIT3;                  // set bit
    P1DIR |= BIT0;                   // set LED1 bit
    P6DIR |= BIT6;                   // set LED2 bit
    P1SEL1 |= BIT2;                  // Configure P1.2 Pin for A2
    P1SEL0 |= BIT2;
    P1OUT &= ~BIT0;
    // configure ports for SW
    P4DIR &= ~BIT1;                  // Config P4.1 as input (SW1)
    P4REN |= BIT1;                   // Enable resistor
    P4OUT |= BIT1;                   // Sets resistor to pull up
    P4IES |= BIT1;                   // Sets IRQ transition sensitivity high to low
    P1OUT |= BIT1;

    P2DIR &= ~BIT3;                  // Config P2.3 as input (SW2)
    P2REN |= BIT3;                   // Enable resistor
    P2OUT |= BIT3;                   // Sets resistor to pull up
    P2IES |= BIT3;                   // Sets IRQ transition sensitivity high to low
    P2IFG &= ~BIT3;                  // Clear P2.3 IRQ Flag (SW2)
    P2IE  |= BIT3;                   // Enable P2.3 IRQ (local)

    PM5CTL0 &= ~LOCKLPM5;            // enable digital IO

    // take eUSCI_A1 out of SW reset for UART
    UCA1CTLW0 &= ~UCSWRST;           // clear bit 0 in control word register 0

    //-- setup IRQ ---------------------------------------------------------------//
    P4IFG &= ~BIT1;               // Clear P4.1 IRQ flag (SW1)
    P4IE  |= BIT1;                // Enable P4.1 IRQ (local)

    __enable_interrupt();         // Enable maskable IRQs (global) with built-in function

    //-- main loop ---------------------------------------------------------------//
    while (1){}                     // Loop forever


    return 0;
}

//-- Interrupt service routine -----------------------------------------------//
#pragma vector = PORT4_VECTOR              // Specify IRQ vector we are initializing
__interrupt void ISR_Port4_S1(void)        // For SW1
{
    P1OUT |= BIT0;                          // Turn On LED1
    int i;                                  // Data send variable
    int j;                                  // Delay variable
    ADCCTL0 |= ADCENC | ADCSC;              // Enable and Start conversion
    for(i=0; i<285; i++)                    // Incrementing 286 times - size of loop
    {
        ADCCTL0 |= ADCENC | ADCSC;          // Enable and Start conversion

        while((ADCIFG & ADCIFG0) == 0);     // Wait until ADC is done writing to ADCMEM0
        ADCCTL0 |= ADCENC | ADCSC;          // Enable and Start conversion
        data[i] = ADCMEM0;                  // set i of data to current pot reading
        ADCIFG &= ~ADCIFG0;                 // clear ADC interrupt flag
        for(j=0; j<1000; j++){}             // delay between frames
    }
    P1OUT &= ~BIT0;                         // Turn Off LED1
    P4IFG &= ~BIT1;                         // Clear P4.1 IRQ flag
}

#pragma vector = PORT2_VECTOR              // Specify IRQ vector we are initializing
__interrupt void ISR_Port2_S3(void)        // For SW2
{

    P6OUT |= BIT6;                          // Turn On LED2
    int i;                                  // Data send variable
    int j;                                  // Delay variable
    for(i=0; i<285; i++)
    {
        UCA1TXBUF = data[i];              // send data out over UART A1 using eUSCI_A1 transmit buffer register
        for(j=0; j<1000; j++){}          // delay between frames
    }
    P6OUT &= ~BIT6;                        // Turn Off LED1
    P2IFG &= ~BIT3;                        // Clear P2.3 IRQ flag
}
