#define F_CPU 16000000UL  // Assuming a 16MHz crystal oscillator
#include <avr/io.h>
#include <util/delay.h>
#include <stdio.h>

// LCD Pin Configurations on PORTC
#define LCD_DIR  DDRC
#define LCD_PORT PORTC
#define RS       PC0
#define EN       PC1

// Global variables for Timer1 Capture
volatile uint16_t rising_edge = 0;
volatile uint16_t falling_edge = 0;
volatile uint8_t edge_count = 0;

// Function Prototypes
void disable_jtag(void);
void lcd_cmd(unsigned char cmd);
void lcd_data(unsigned char data);
void lcd_init(void);
void lcd_print(char *str);
void lcd_set_cursor(char row, char col);
void system_init(void);

// 1. Double-write sequence required by AVR architecture to shut down JTAG 
void disable_jtag(void) {
    MCUCSR |= (1 << JTD);
    MCUCSR |= (1 << JTD);
}

// 2. LCD Functions (4-Bit Mode tailored for PC4-PC7 Data Nibble)
void lcd_cmd(unsigned char cmd) {
    // Send High Nibble
    LCD_PORT = (LCD_PORT & 0x0F) | (cmd & 0xF0);
    LCD_PORT &= ~(1 << RS); // RS = 0 for Instruction
    LCD_PORT |= (1 << EN);  // EN High-to-Low Pulse
    _delay_us(1);
    LCD_PORT &= ~(1 << EN);
    
    _delay_us(200); // Small delay for SimulIDE stabilization

    // Send Low Nibble
    LCD_PORT = (LCD_PORT & 0x0F) | ((cmd << 4) & 0xF0);
    LCD_PORT |= (1 << EN);
    _delay_us(1);
    LCD_PORT &= ~(1 << EN);
    
    _delay_ms(2); // Wait for command to process
}

void lcd_data(unsigned char data) {
    // Send High Nibble
    LCD_PORT = (LCD_PORT & 0x0F) | (data & 0xF0);
    LCD_PORT |= (1 << RS); // RS = 1 for Data
    LCD_PORT |= (1 << EN);
    _delay_us(1);
    LCD_PORT &= ~(1 << EN);
    
    _delay_us(200);

    // Send Low Nibble
    LCD_PORT = (LCD_PORT & 0x0F) | ((data << 4) & 0xF0);
    LCD_PORT |= (1 << EN);
    _delay_us(1);
    LCD_PORT &= ~(1 << EN);
    
    _delay_ms(2);
}

void lcd_init(void) {
    LCD_DIR |= 0xF3; // Set PC0, PC1, PC4, PC5, PC6, PC7 as Outputs
    _delay_ms(20);   // LCD Power-on delay
    
    // Initialize to 4-bit mode sequence
    lcd_cmd(0x02); // Return Home
    lcd_cmd(0x28); // 2 lines, 5x7 matrix in 4-bit mode
    lcd_cmd(0x0C); // Display ON, Cursor OFF
    lcd_cmd(0x06); // Increment Cursor
    lcd_cmd(0x01); // Clear Display
    _delay_ms(2);
}

void lcd_print(char *str) {
    while(*str) {
        lcd_data(*str++);
    }
}

void lcd_set_cursor(char row, char col) {
    char pos[] = {0x80, 0xC0};
    lcd_cmd(pos[row - 1] + (col - 1));
}

// 3. Peripheral Initialization
void system_init(void) {
    disable_jtag();
    lcd_init();

    // Hardware Direction Registers 
    DDRB |= (1 << PB0) | (1 << PB1) | (1 << PB2) | (1 << PB3) | (1 << PB4); // Outputs: Trig, LEDs, Buzzer
    DDRD &= ~(1 << PD6);  // Input: Echo (ICP1)
    DDRA &= ~(1 << PA0);  // Input: Reset Button
    PORTA |= (1 << PA0);  // Enable Internal Pull-up resistor for button

    // Clear Outputs Initially
    PORTB &= ~((1 << PB1) | (1 << PB2) | (1 << PB3) | (1 << PB4)); 

    // Timer1 setup for Input Capture 
    TCCR1A = 0; // Normal Mode
}

int main(void) {
    uint32_t counts = 0;
    uint16_t distance = 0;
    char buffer[16];

    system_init();
    
    lcd_set_cursor(1, 1);
    lcd_print("SYSTEM ACTIVE");
    _delay_ms(1500);
    lcd_cmd(0x01);

    while(1) {
        // Check if Manual Reset button (PA0) is pressed (Active LOW)
        if (!(PINA & (1 << PA0))) {
            PORTB &= ~((1 << PB1) | (1 << PB2) | (1 << PB3) | (1 << PB4)); // Clear indicators
            lcd_cmd(0x01);
            lcd_set_cursor(1, 1);
            lcd_print("RESETTING...");
            _delay_ms(1000);
            lcd_cmd(0x01);
            continue; // Skip rest of loop execution to restart
        }

        // 1. Generate 10 microsecond Trigger Pulse 
        PORTB |= (1 << PB0);
        _delay_us(10);
        PORTB &= ~(1 << PB0);

        // 2. Measure Echo Pulse Width (Polled Approach for SimulIDE stability)
        TCNT1 = 0;    // Clear Timer counter
        TCCR1B = 0x41; // Input Capture Noise Canceler, Rising Edge, No Prescaler 
        TIFR |= (1 << ICF1); // Clear Input Capture Flag

        // Wait for Rising Edge with manual timeout loop to prevent simulation freeze 
        uint32_t timeout = 0;
        while (!(TIFR & (1 << ICF1))) {
            timeout++;
            if (timeout > 60000) break; 
        }

        if (timeout > 60000) { // Out of Range/Timeout handling 
            lcd_cmd(0x01);
            lcd_set_cursor(1, 1);
            lcd_print("OUT OF RANGE");
            PORTB &= ~((1 << PB1) | (1 << PB2) | (1 << PB3) | (1 << PB4)); // All off 
            _delay_ms(300);
            continue;
        }

        rising_edge = ICR1;   // Capture Rising Timestamp
        TIFR |= (1 << ICF1);  // Clear Flag again
        TCCR1B = 0x01;        // Switch Input Capture to Falling Edge

        // Wait for Falling Edge
        timeout = 0;
        while (!(TIFR & (1 << ICF1))) {
            timeout++;
            if (timeout > 60000) break;
        }

        falling_edge = ICR1;  // Capture Falling Timestamp

        // 3. Compute Distance
        if (falling_edge > rising_edge) {
            counts = falling_edge - rising_edge;
            // Formula optimized for 16MHz clock speed: 
            // Distance = (Counts * Sound Speed) / (2 * Clock Speed)
            distance = counts / 933;
        } else {
            distance = 999; // Error safe fallback
        }

        // 4. Update Screen and Output Alert Logic 
        lcd_set_cursor(1, 1);
        sprintf(buffer, "Dist: %u cm   ", distance);
        lcd_print(buffer);

        lcd_set_cursor(2, 1);
        
        // Threshold Logic Comparisons 
        if (distance > 50) { 
            // Safe Condition
            lcd_print("Status: Safe   ");
            PORTB |= (1 << PB1);                                    // Green LED ON
            PORTB &= ~((1 << PB2) | (1 << PB3) | (1 << PB4));       // Others OFF 
        } 
        else if (distance >= 20 && distance <= 50) { 
            // Warning Condition
            lcd_print("Status: Warning");
            PORTB |= (1 << PB2);                                    // Yellow LED ON
            PORTB &= ~((1 << PB1) | (1 << PB3) | (1 << PB4));       // Others OFF 
        } 
        else if (distance < 20) { 
            // Danger / Proximity Alert
            lcd_print("Status: Danger ");
            PORTB |= (1 << PB3) | (1 << PB4);                       // Red LED & Buzzer ON
            PORTB &= ~((1 << PB1) | (1 << PB2));                    // Others OFF 
        }

        _delay_ms(250); // Refresh pacing for human readability in SimulIDE
    }
    return 0;
}