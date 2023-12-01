#pragma config OSC    = HS          // External High Speed crystal selected */
#pragma config WDT    = OFF         // Watch-Dog Timer off                  */
#pragma config PBADEN = OFF         // Analog I/O port B dissabled          */
#pragma config MCLRE  = ON          // Master Clear enabled                 */
#pragma config LVP  = OFF	        // Low Voltage Programming disabled     */
//================= INCLUDED LIBRARIES =====================================*/
#include <p18f4520.h>                // Include definitions for the processor*/
#include <adc.h>                    // C18 ADC library included             */
#include <stdlib.h>                 // Standard C libraries used            */
#include <delays.h>                 // C18 Delays library included          */
#include <usart.h>                   // C18 EUSART library and functions     */
#include "lcd.h"
//================= FUNCTION DECLARATIONS ==================================*/
#define led_red  LATEbits.LATE2
#define led_yellow LATEbits.LATE1
#define led_green LATEbits.LATE0

#define bcd1 LATDbits.LATD4
#define bcd2 LATDbits.LATD5
//================= FUNCTION DECLARATIONS ==================================*/
void chk_isr(void);		            // ISR handler                          */
void temp_sensor_ISR(void);             // Define function for ADC data         */
void RB_ISR(void) ; //Prototype for the goto that follows
//================== GLOBAL VARIABLES ======================================*/
char dig1, dig2;
float result;
unsigned int int_extract;
unsigned char rx_char;
//=================== INTERRUPT SETUP ======================================*/
#pragma code IntVector = 0x08       // High Priority Interrupt vector       */
void hi_prior_int(void)		        // Interrupt handler function           */
{                                   //                                      */
    _asm                            //                                      */
    GOTO chk_isr		            // Branch to "chk_isr()"                */
    _endasm                         //                                      */
}                                   //                                      */
#pragma code                        //Allows linker to locate remaining code*/
#pragma interrupt chk_isr           //                                      */
void chk_isr(void) {                // Function definitions; here we can    */
    if(PIR1bits.RCIF == 1)	        // Was interrupt from USART receiver ?  */
    {	                            //                                      */
              //                                      */
//        if(PIR1bits.RCIF == 1)	    // Check receiver flag is high          */
//        {	                        // If true we have new data received    */
        temp_sensor_ISR();    
        }
//    }
}
//=================== MAIN FUNCTION ========================================*/
void main(void)                     //                                      */
{                                   //                                      */
    TRISD  = 0x00;                  // Configure PORTD as 8-bit output      */
    TRISB = 0xF0;;                   // Configure Port B as 8-bit output     */
    TRISE = 0x00;
    ADCON1 = 0x7F;                  // Make all ports Digital               */

    INTCONbits.PEIE = 1;            // Enable peripheral interrupts         */
    INTCONbits.GIE = 1;            // Enable all interrupts                */

    OpenUSART(USART_TX_INT_OFF &    // Initialize USART, Tx interrupt OFF   */
	       USART_RX_INT_ON &        // Receive interrupt ON                 */
	     USART_ASYNCH_MODE &        // Use USART in asynchronous mode       */
	       USART_EIGHT_BIT &        // Select 8-bit data mode               */
	         USART_CONT_RX &        // Enable continuous receiving          */
	    USART_BRGH_HIGH,129);       // Baud rate selection 9600 @ 20MHz     */
    while(BusyUSART());
    OpenADC(ADC_FOSC_32 &           // Fosc = 32 is selected for ADC clock  */
         ADC_RIGHT_JUST &           // Store ADC result with Right Justified*/
      ADC_0_TAD,ADC_CH0 &           // 0Tad Acquisition at Channel 0        */
            ADC_INT_OFF &           // ADC interrupts are disabled          */
       ADC_VREFPLUS_VDD &           // Vref+ for ADC is the system's VDD    */
       ADC_VREFMINUS_VSS,           // Vref- for ADC is the system's VSS    */
		 0b1011);

    putrsUSART("Welcome to temperature measurement program: \r\n");     // Send the string of characters
    while(BusyUSART());
    putrsUSART("\r\n");             // Move terminal cursor one line down (new line)
    while(BusyUSART());
    putrsUSART("Press '1' for first sensor.\r\n");      // Send the string of characters
    while(BusyUSART());
    putrsUSART("Press '2' for first sensor.\r\n");      // Send the string of characters
    while(BusyUSART());
    while(BusyADC());               // Wait for A-D conversion to complete  */
    while(1){  
        ConvertADC();		        // Start A/D conversion                 */
        while(BusyADC());           // Wait for A-D conversion to complete  */
        result = ReadADC();         // Read ADC works only for RIGHT (ADC_RIGHT_JUST)
        if(ReadADC() < 52 || ReadADC() > 41){
           led_yellow = 1;
           led_green = 0;
           led_red = 0;
        }
        if(ReadADC() < 41){
            led_yellow = 0;
            led_red = 0;
            led_green = 1;
        }
        if(ReadADC() > 52){
            led_red = 1;
            led_green = 0;
            led_yellow = 0;
        }
        Delay1KTCYx(2);          // Sampling delay (if needed)           */
        		/*
		  For LM35 sensor, every 0.01V change is equivalent to 1 Celsius degree change.
		  So if 5V is equivalent to 1023 ADC output,
		  then 0.01V change (i.e. 1 degree change) is equivalent to 2.046 ADC output change.
		  Therefore if ADC output is divided by 2.046, we will obtain the degree.
		*/
		result = result / 2.046;         // Convert Vin to degrees Celsius
		int_extract = result;            // conversion from float type into int type
	    dig1 = int_extract / 10;         // Extract the first digit of the temperature  - e.g. 23 / 10 = 2
	    dig2 = int_extract % 10;         // Extract the second digit of the temperature - e.g. 23 % 10 = 3
        
        bcd1 = 1;
        LATD = dig1;
        Delay1KTCYx(2);
        bcd1 = 0;
        bcd2 = 1;
        LATD = dig2;
        Delay1KTCYx(2);
        bcd2 = 0;
    }                      // Loop as long as system is powered on */
}
//==========================================================================*/
void temp_sensor_ISR(void) {
    PIE1bits.RCIE = 0;
    
    rx_char = ReadUSART();  // Store new data into "rx_char"        */
            if(rx_char == '1')      // If the received data is equal to '1' */
            {                       // Call "temp_sensor()", set chan to 0  */
                SetChanADC(ADC_CH0);
               putrsUSART("Channel 1 selected\r\n");      // Send the string of characters
               while(BusyUSART());
                
            }
            else if(rx_char == '2') // If the received data is equal to '2' */
            {                       // Call "temp_sensor()", set chan to 1  */
                SetChanADC(ADC_CH1);
               putrsUSART("Channel 2 selected\r\n");      // Send the string of characters
               while(BusyUSART());
            }
    PIE1bits.RCIE = 1;
    PIR1bits.RCIF = 0;
}
/* ----- Keyboard Interrupt routine RB_ISR follows bellow: ---- */
void RB_ISR (void) // This is the interrupt service routine
{
    INTCONbits.RBIE = 0; // Disable any further interrupts from Port B change input
    
        LATB = 0b11010000;          // Column 1 firstly set to zero         */
        Delay1KTCYx(2);             // De-bounce delay                      */
        if(PORTBbits.RB0 == 0)      // Check Row 1; Is Key 1 pressed?       */
			LATD = 0x01;            // If so display key 1                  */
        if(PORTBbits.RB1 == 0)      // Check Row 2; Is Key 4 pressed?       */
			LATD = 0x04;            // If so display key 4                  */
        if(PORTBbits.RB2 == 0)      // Check Row 3; Is Key 7 pressed?       */
			LATD = 0x07;            // If so display key 7                  */
        if(PORTBbits.RB3 == 0)      // Check Row 3; Is Key * pressed?       */
            LATD = 0x80;            // If so display key *                  */
                                    // Make column 2 zero and check for key */
	 LATB = 0b10110000;          // Column 2  set to zero                */
	 Delay1KTCYx(2);             // Debounce delay                       */
		if(PORTBbits.RB0 == 0)      // Check Row 1; Is Key 2 pressed?       */
			LATD = 0x02;            // If so display key 2                  */
        if(PORTBbits.RB1 == 0)      // Check Row 2; Is Key 5 pressed?       */
            LATD = 0x05;            // If so display key 5                  */
        if(PORTBbits.RB2 == 0)      // Check Row 3; Is Key 8 pressed?       */
            LATD = 0x08;            // If so display key 8                  */
        if(PORTBbits.RB3 == 0)      // Check Row 4; Is Key 0 pressed?       */
            LATD = 0x40;            // If so display key 0                  */
                                    // Make Column 3 zero & check for key   */
        PORTB = 0b01110000;         // Column 3 set to zero                 */
        Delay1KTCYx(2);             // Debounce delay                       */
        if(PORTBbits.RB0 == 0)      // Check Row 1; Is Key 3 pressed?       */
			LATD = 0x03;            // If so display key 3                  */
        if(PORTBbits.RB1 == 0)      // Check Row 2; Is Key 6 pressed?       */
            LATD = 0x06;            // If so display key 6                  */
        if(PORTBbits.RB2 == 0)      // Check Row 1; Is Key 9 pressed?       */
			LATD = 0x09;            // If so display key 9                  */
        if(PORTBbits.RB3 == 0)      // Check Row 1; Is Key # pressed?       */
			LATD = 0x20;            // If so display key #           

       
    INTCONbits.RBIE = 1; // Re-enable RB interrupts
    INTCONbits.RBIF = 0; // Clear IRBIF flag before returning to main program
}