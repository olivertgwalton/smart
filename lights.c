#pragma config OSC    = HS          // External High Speed crystal selected */
#pragma config WDT    = OFF         // Watch-Dog Timer off                  */
#pragma config PBADEN = OFF         // Analog I/O port B dissabled          */
#pragma config MCLRE  = ON          // Master Clear enabled                 */
#pragma config LVP  = OFF	        // Low Voltage Programming disabled     */
//================= INCLUDED LIBRARIES =====================================*/
#include<p18f4520.h>                // Include definitions for the processor*/
#include <adc.h>                    // C18 ADC library included             */
#include <stdlib.h>                 // Standard C libraries used            */
#include <delays.h>                 // C18 Delays library included          */
#include<usart.h>                   // C18 EUSART library and functions     */
//================= FUNCTION DECLARATIONS ==================================*/

#define buzzer  LATBbits.LATB7
#define led_red  LATBbits.LATB6
#define led_yellow LATBbits.LATB5
#define led_green LATBbits.LATB4
//================= FUNCTION DECLARATIONS ==================================*/
void chk_isr(void);		            // ISR handler                          */
void temp_sensor_ISR(void);             // Define function for ADC data         */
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

    
                                    // determine what caused the interrupt  */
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
    TRISB = 0x00;                   // Configure Port B as 8-bit output     */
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
           buzzer = 0;
        }
        if(ReadADC() < 41){
            led_yellow = 0;
            led_red = 0;
            led_green = 1;
            buzzer = 1;
        }
        if(ReadADC() > 52){
            led_red = 1;
            led_green = 0;
            led_yellow = 0;
            buzzer = 1;
        }
        Delay10KTCYx(250);          // Sampling delay (if needed)           */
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

		LATD = (dig1 << 4) | dig2;
    }                      // Loop as long as system is powered on */
}
//==========================================================================*/
void temp_sensor_ISR(void) {
//    INTCONbits.PEIE = 1;            // Enable peripheral interrupts         */
//    INTCONbits.GIEH = 0;            // Enable all interrupts                */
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
    //CloseADC();
//    INTCONbits.GIE = 1;
    PIE1bits.RCIE = 1;
    PIR1bits.RCIF = 0;
}
