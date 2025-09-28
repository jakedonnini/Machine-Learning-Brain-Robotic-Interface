#include <avr/io.h>
#include <util/delay.h> 
#include <avr/interrupt.h>
#include <string.h>
#include <stdio.h>
#include "uart.h"

// Define CPU frequency and baud rate
#define F_CPU 16000000UL // 16 MHz clock frequency
#define BAUD 9600
#define BAUD_PRESCALER (((F_CPU / (BAUD * 16UL))) - 1)

volatile uint16_t rightWheelCounter = 0; // Counter for PD5 interrupt: r Wheel
volatile uint16_t leftWheelCounter = 0; // Counter for PD6 interrupt: l wheel

// Previous state of the pins (to detect transitions)
volatile uint8_t prevPinState = 0;

// UART buffer for displaying results
char uartBuffer[50];

void Initialize() {
    // Configure PD5 and PD6 as input with pull-up resistors enabled
    DDRD &= ~(1 << DDD5); // PD5 as input
    DDRD &= ~(1 << DDD6); // PD6 as input
    PORTD |= (1 << PORTD5); // Enable pull-up resistor on PD5
    PORTD |= (1 << PORTD6); // Enable pull-up resistor on PD6

    // Enable Pin Change Interrupts for PCINT16-23
    PCICR |= (1 << PCIE2);

    // Enable interrupts for PD5 and PD6 (PCINT21 and PCINT22)
    PCMSK2 |= (1 << PCINT21); // Enable interrupt for PD5
    PCMSK2 |= (1 << PCINT22); // Enable interrupt for PD6

    // Initialize previous pin state
    prevPinState = PIND & ((1 << PIND5) | (1 << PIND6));
    
    // Enable global interrupts
    sei();
}


int main(void) {
    // Initialize UART with the prescaler defined above
    UART_init(BAUD_PRESCALER);
    
    Initialize();

    while (1) {
        // Receive a character from the UART RX pin
        if (UCSR0A & (1 << RXC0)) {
            unsigned char receivedChar = UDR0; // Read received data from the buffer

            // Echo the received character back to the serial monitor
//            UART_send(receivedChar);
        }
        
        // Convert the uint16_t value to a string
        
        // print encoder val 
        sprintf(uartBuffer, "Right Wheel: %u, Left Wheel: %u\r\n", rightWheelCounter, leftWheelCounter);
        UART_putstring(uartBuffer);
        
        _delay_ms(50);
    }

    return 0;
}

ISR(PCINT2_vect) {
    // Read the current state of PD5 and PD6
    uint8_t currentPinState = PIND & ((1 << PIND5) | (1 << PIND6));

    // Check for changes on PD5 (right wheel)
    if ((currentPinState & (1 << PIND5)) != (prevPinState & (1 << PIND5))) {
        rightWheelCounter++; // Increment right wheel counter
    }

    // Check for changes on PD6 (left wheel)
    if ((currentPinState & (1 << PIND6)) != (prevPinState & (1 << PIND6))) {
        leftWheelCounter++; // Increment left wheel counter
    }

    // Update the previous pin state
    prevPinState = currentPinState;
}