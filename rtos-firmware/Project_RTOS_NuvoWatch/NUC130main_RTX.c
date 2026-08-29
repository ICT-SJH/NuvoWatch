#define TIME 77777 // 21:36:17
#define ALARM 23400 // 06:30:00
#define TIMER 60 // 00:01:00
#define BUZ_SEC 1

#include "AER.h"
#include "FWBSerialTextLCD.H"

struct ring{   
	volatile unsigned long		wp;
	volatile unsigned long 		rp;
	volatile unsigned char		buffer[QSIZE];
}; 
struct ring q0;
struct ring q1;					// for ring buffer for UART1

//Thread ID
osThreadId main_ID, process_ID1, process_ID2;

//timer ID
osTimerId timer_ID1, timer_ID2, timer_ID3;

// for UART
unsigned char get_char1;
unsigned char get_char0, get_char1, get_char2;
unsigned char swtich_uart0, swtich_uart1;

volatile unsigned long uart_timeout;
unsigned char protocol_cm, protocol_h, protocol_m, protocol_s;
void uart0_queue_processor(void);
unsigned char check_pop1(void);
unsigned char check_pop0(void);

// Running Processor
unsigned char switch_index;
unsigned char ucrand_value;
char lcd_text[17];
unsigned char count_in5button;
unsigned char load_first, set_access, mode_access;
unsigned char alert;
unsigned char refresh, refresh_time;
unsigned char current_index, alarm_on, timer_on, timer_ready, stopwatch_on, stopwatch_ready, worldtime;

unsigned char direction;

unsigned char analog_set_on;

int analog_set;

int time_sub, time_sub_h, time_sub_m, time_sub_s;

volatile unsigned long timer_uart0, timer_uart1, timer_uart2; // UART Time out Check

// Value
int time;
int alarm_time, timer_time, timer_end, timer_reset, stopwatch_time, stopwatch_start, second_time;
char *lcd_string16;

// General Value
long double ulpass;
unsigned short uspass;
unsigned char ucpass;
unsigned long runflag; 

// timer
volatile unsigned long timer1tick, timer2tick, timer3tick; // Timer Value.

void setup(void);	

//timer
void Timer1_Callback (void const *argument);
osTimerDef (Timer1, Timer1_Callback);
void Timer2_Callback (void const *argument);
osTimerDef (Timer2, Timer2_Callback);
void Timer3_Callback (void const *argument);
osTimerDef (Timer3, Timer3_Callback);

//thread
void BT_thread1 (void const *argument);
osThreadDef(BT_thread1, osPriorityNormal, 1, 0);
void BT_thread2 (void const *argument);
osThreadDef(BT_thread2, osPriorityNormal, 1, 0);

// uart
unsigned char check_pop1(void);
void ring_ini1(void);
void putstring1(unsigned char *pui8Buffer);

// Utility
unsigned long isflag(unsigned long flag);
void setflag(unsigned long flag);
void clrflag(unsigned long flag);
void togflag(unsigned long flag);

unsigned char Bcd2Bin(unsigned char bcd){
    return ( ( (bcd&0xF0) >> 4 ) * 10 + (bcd&0x0F) ); 
}

unsigned char Bin2Bcd(unsigned char bin){
    return ( ( (bin/10) << 4 ) + bin%10 );
}

// Function
char *i2s(int i) {
	static char s[4] = {' ', ' ', ' ', ' '};
	int i100 = 0;
	int i10 = 0;
	int i1 = 0;
	
	if(abs(i) >= 100){
		i100 = (abs(i) - abs(i) % 10) / 100;
		i10 = ((abs(i) - i100 * 100) - (abs(i) - i100 * 100) % 10) / 10;
		i1 = abs(i) % 10;
		
		if(i < 0) s[0] = '-';
		else s[0] = ' ';
	}
	else if(abs(i) >= 10 && abs(i) < 100){
		i10 = (abs(i) - abs(i) % 10) / 10;
		i1 = abs(i) % 10;
		
		if(i < 0){
			s[0] = ' ';
			s[1] = '-';
		}
		else{
			s[0] = ' ';
			s[1] = ' ';
		}
	}
	else if(abs(i) >= 0 && abs(i) < 10){
		i1 = abs(i) % 10;
		
		if(i < 0){
			s[0] = ' ';
			s[1] = ' ';
			s[2] = '-';
		}
		else{
			s[0] = ' ';
			s[0] = ' ';
			s[2] = ' ';
		}
	}
	if(i100 > 0){
		switch(i100){
			case 1: s[1] = '1'; break;
			case 2: s[1] = '2'; break;
			case 3: s[1] = '3'; break;
			case 4: s[1] = '4'; break;
			case 5: s[1] = '5'; break;
			case 6: s[1] = '6'; break;
			case 7: s[1] = '7'; break;
			case 8: s[1] = '8'; break;
			case 9: s[1] = '9'; break;
		}
	}
	if(i10 > 0){
		switch(i10){
			case 1: s[2] = '1'; break;
			case 2: s[2] = '2'; break;
			case 3: s[2] = '3'; break;
			case 4: s[2] = '4'; break;
			case 5: s[2] = '5'; break;
			case 6: s[2] = '6'; break;
			case 7: s[2] = '7'; break;
			case 8: s[2] = '8'; break;
			case 9: s[2] = '9'; break;
		}
	} else if(i100 > 0 && i10 == 0) s[2] = '0';
	if(i1 >= 0){
		switch(i1){
			case 0: s[3] = '0'; break;
			case 1: s[3] = '1'; break;
			case 2: s[3] = '2'; break;
			case 3: s[3] = '3'; break;
			case 4: s[3] = '4'; break;
			case 5: s[3] = '5'; break;
			case 6: s[3] = '6'; break;
			case 7: s[3] = '7'; break;
			case 8: s[3] = '8'; break;
			case 9: s[3] = '9'; break;
		}
	}
	
	return s;
}

char *t2str(int i) {
	int ir = i % 86400;
	static char s[2] = {' ', ' '};
	int i10 = 0;
	int i1 = 0;
	
	if(ir >= 10){
		i10 = (ir - ir % 10) / 10;
		i1 = ir % 10;
	}
	else if(ir >= 0 && ir < 10){
		i1 = ir % 10;
	}
	if(i10 > 0){
		switch(i10){
			case 1: s[0] = '1'; break;
			case 2: s[0] = '2'; break;
			case 3: s[0] = '3'; break;
			case 4: s[0] = '4'; break;
			case 5: s[0] = '5'; break;
			case 6: s[0] = '6'; break;
			case 7: s[0] = '7'; break;
			case 8: s[0] = '8'; break;
			case 9: s[0] = '9'; break;
		}
	} else s[0] = '0';
	if(i1 > 0){
		switch(i1){
			case 1: s[1] = '1'; break;
			case 2: s[1] = '2'; break;
			case 3: s[1] = '3'; break;
			case 4: s[1] = '4'; break;
			case 5: s[1] = '5'; break;
			case 6: s[1] = '6'; break;
			case 7: s[1] = '7'; break;
			case 8: s[1] = '8'; break;
			case 9: s[1] = '9'; break;
		}
	} else s[1] = '0';
	
	return s;
}

char *timezone(int i){
	static char *s;
	
	switch(i){
		case 0: s = "-12:00"; break;
		case 1: s = "-11:00"; break;
		case 2: s = "-10:00"; break;
		case 3: s = "-09:00"; break;
		case 4: s = "-08:00"; break;
		case 5: s = "-07:00"; break;
		case 6: s = "-06:00"; break;
		case 7: s = "-05:00"; break;
		case 8: s = "-04:00"; break;
		case 9: s = "-03:00"; break;
		case 10: s = "-02:00"; break;
		case 11: s = "-01:00"; break;
		case 12: s = "+00:00"; break;
		case 13: s = "+01:00"; break;
		case 14: s = "+02:00"; break;
		case 15: s = "+03:00"; break;
		case 16: s = "+04:00"; break;
		case 17: s = "+05:00"; break;
		case 18: s = "+06:00"; break;
		case 19: s = "+07:00"; break;
		case 20: s = "+08:00"; break;
		case 21: s = "+09:00"; break;
		case 22: s = "+10:00"; break;
		case 23: s = "+11:00"; break;
	}
	
	return s;
}

int hms2t(int h, int m, int s){
	int t = 0;
	t = h * 3600 + m * 60 + s;
	return t;
}

int t2h(int t){
	int h;
	h = (t - t % 3600) / 3600;
	return h;
}

int t2m(int t){
	int m;
	m = (t % 3600 - t % 3600 % 60) / 60;
	return m;
}

int t2s(int t){
	int s;
	s = t % 3600 % 60;
	return s;
}

// Project, Running
int main (void) {
	setup();
	osKernelInitialize ();
	
	UART_Open(UART0, 9600); // 	
	UART_Open(UART1, 9600); // 	
	ring_ini1();
	
	timer1tick = 0;
	timer2tick = 0;
	timer3tick = 0;
	
	runflag = 0; // flag initial
	swtich_uart0 = 1;
	switch_index = -1;
	load_first = 0;
	alert = 0;
	set_access = 0;
	mode_access = 0;
	refresh = 0;
	refresh_time = 10;
	current_index = 0;
	alarm_on = 0;
	timer_on = 0;
	timer_ready = 1;
	stopwatch_on = 0;
	stopwatch_ready = 1;
	worldtime = 12;
	
	direction = 0;
	analog_set_on = 0;
	analog_set = 0;
	time_sub = 0;
	
	time_sub_h = 0;
	time_sub_m = 0;
	time_sub_s = 0;
	
	time = TIME;
	alarm_time = ALARM;
	timer_time = 0;
	timer_end = 0;
	timer_reset = TIMER;
	stopwatch_time = 0;
	stopwatch_start = 0;
	second_time = 0;
	
	SMOT_Sleep(0); // motor off
	SMOT_RESET(1);// A4988 Running
	SMOT_DIR(1); // CCW == 1, CW == 0
	SMOT_Sleep(1); // motor on
	
	ulpass = 10; // == 1 RPM
	
	PWM_ConfigOutputChannel(PWMA, PWM_CH3, ulpass, 50);
	
	osDelay(TM_500mS); osDelay(TM_500mS);
	uart_LCDsend(LCD_FIRST);// 0xFB head Char send
	uart_LCDsend(LCD_Clear);
	Module_LCD_goto_xy(0, 1);
	textLCD_string("WELCOME");
	osDelay(TM_500mS);
	
	process_ID1 = osThreadCreate(osThread(BT_thread1), NULL);
	process_ID2 = osThreadCreate(osThread(BT_thread2), NULL);
	
	timer_ID1 = osTimerCreate (osTimer(Timer1), osTimerPeriodic, NULL);
	timer_ID2 = osTimerCreate (osTimer(Timer2), osTimerPeriodic, NULL);
	timer_ID3 = osTimerCreate (osTimer(Timer3), osTimerPeriodic, NULL);
	
	osTimerStart(timer_ID1,1000); //1000ms == 1s
	osTimerStart(timer_ID2,1000); //10ms
	osTimerStart(timer_ID3,100);
	
	osKernelStart ();
}

void setup(void){	
	SYS_UnlockReg();
    CLK_EnableXtalRC(CLK_PWRCON_OSC22M_EN_Msk);	
	CLK_WaitClockReady( CLK_CLKSTATUS_IRC22M_STB_Msk);
	CLK_SetHCLK(CLK_CLKSEL0_HCLK_S_HIRC,CLK_CLKDIV_HCLK(1));// 
	
	// Enable IP clock
	CLK_EnableModuleClock(UART1_MODULE);		
	CLK_SetModuleClock(UART1_MODULE, CLK_CLKSEL1_UART_S_HIRC, CLK_CLKDIV_UART(1));
	
	CLK_EnableModuleClock(TMR0_MODULE);
	CLK_EnableModuleClock(TMR1_MODULE);
	CLK_EnableModuleClock(TMR2_MODULE);
	CLK_EnableModuleClock(PWM23_MODULE);
	CLK_EnableModuleClock(UART0_MODULE);
	CLK_EnableModuleClock(UART1_MODULE);
	
	CLK_SetModuleClock(TMR0_MODULE, CLK_CLKSEL1_TMR0_S_HIRC, 0);
	CLK_SetModuleClock(TMR1_MODULE, CLK_CLKSEL1_TMR1_S_HIRC, 0);
	CLK_SetModuleClock(TMR2_MODULE, CLK_CLKSEL1_TMR2_S_HIRC, 0);
	CLK_SetModuleClock(PWM23_MODULE, CLK_CLKSEL1_PWM23_S_HIRC, 0);
	CLK_SetModuleClock(UART0_MODULE, CLK_CLKSEL1_UART_S_HIRC, CLK_CLKDIV_UART(1));
	CLK_SetModuleClock(UART1_MODULE, CLK_CLKSEL1_UART_S_HIRC, CLK_CLKDIV_UART(1));
	
    SystemCoreClockUpdate(); 
    SYS_LockReg();

    SYS->ALT_MFP = 0x00000000;
    SYS->ALT_MFP1 = 0x00000000;
    SYS->ALT_MFP2 = 0x00000000;
	
	// Port A
	SYS->GPA_MFP = SYS_GPA_MFP_PA15_PWM3;
	
	// Port B
	SYS->GPB_MFP = SYS_GPB_MFP_PB15_INT1 | SYS_GPB_MFP_PB0_UART0_RXD | SYS_GPB_MFP_PB1_UART0_TXD | SYS_GPB_MFP_PB4_UART1_RXD | SYS_GPB_MFP_PB5_UART1_TXD;
	
	// Port C
	SYS->GPC_MFP = 0;
	
	// Port D
	SYS->GPD_MFP = SYS_GPD_MFP_PD14_UART2_RXD | SYS_GPD_MFP_PD15_UART2_TXD;
	
	// LED Red, Green
	GPIO_SetMode(PA, BIT6 | BIT7, GPIO_PMD_OUTPUT);
	
	// Buttons
	GPIO_SetMode(PB, BIT15 | BIT8, GPIO_PMD_QUASI);
		
	// Buzzer
	GPIO_SetMode(PA, BIT5, GPIO_PMD_OUTPUT);
	
	GPIO_SetMode(PB, BIT12, GPIO_PMD_OUTPUT);
	
	// 12V Step Motor A4988
	GPIO_SetMode(PC, BIT6, GPIO_PMD_OUTPUT); // SMOT_RESET
	GPIO_SetMode(PB, BIT3 | BIT2, GPIO_PMD_OUTPUT); // SMOT_Sleep, SMOT_DIR
	GPIO_SetMode(PA, BIT15, GPIO_PMD_OUTPUT); // SMOT_STEP_PWM
	
	ulpass = 0;// Hz
	PWM_ConfigOutputChannel(PWMA, PWM_CH3, ulpass, 50);
	PWM_EnableOutput(PWMA, 0x08); 
    PWM_Start(PWMA, 0x08);
	
	// UART 0, 1
	UART_EnableInt(UART0,(UART_IER_RDA_IEN_Msk | UART_IER_TOUT_IEN_Msk));
	NVIC_EnableIRQ(UART02_IRQn);
	
	UART_ENABLE_INT(UART1,(UART_IER_RDA_IEN_Msk | UART_IER_TOUT_IEN_Msk));
	NVIC_EnableIRQ(UART1_IRQn);	
	
	GPIO_SetMode(PB, BIT15, GPIO_PMD_QUASI); // IN15
	GPIO_EnableInt(PB, 15, GPIO_INT_FALLING); // BIT15 is INT1
	NVIC_EnableIRQ(EINT1_IRQn);	// 	
}

// INT1 Interrupt Processor
void EINT1_IRQHandler(void){  
	if(GPIO_GET_INT_FLAG(PB, BIT15)) { // IN15 Check
        GPIO_CLR_INT_FLAG(PB, BIT15);
		setflag(F_IN15_INT);
	}
}

void BT_thread1 (void const *argument) {
	while(1){
		if(load_first == 0 || set_access == 1 || mode_access == 1 || refresh == refresh_time){
			if(load_first == 0){
				mode_access = 1;
				load_first++;
			}
			
			if(mode_access == 1){
				switch_index++;
			}
			
			switch(switch_index % 5){
				case 0:
					if(set_access == 1){
						current_index++;
						
						switch(current_index % 2){
						case 0:
							SMOT_Sleep(1);
						break;
						
						case 1:
							SMOT_Sleep(0);
						break;
					}
						set_access = 0;
					}
					
					if(refresh == refresh_time){
						refresh = 0;
					}
					
					if(mode_access == 1){
						Module_LCD_goto_xy(0, 1);
						textLCD_string("CURRENT TIME    ");
						Module_LCD_goto_xy(0, 2);
						textLCD_string("          ");
						
						mode_access = 0;
					}
					
					Module_LCD_goto_xy(8, 2);
					lcd_string16 = t2str(t2h(time));
					textLCD_string(lcd_string16);
					Module_LCD_goto_xy(10, 2);
					textLCD_string(":");
					Module_LCD_goto_xy(11, 2);
					lcd_string16 = t2str(t2m(time));
					textLCD_string(lcd_string16);
					Module_LCD_goto_xy(13, 2);
					textLCD_string(":");
					Module_LCD_goto_xy(14, 2);
					lcd_string16 = t2str(t2s(time));
					textLCD_string(lcd_string16);
				break;
				
				
				case 1:
					if(set_access == 1){
						alarm_on++;
						set_access = 0;
					}
					
					if(refresh == refresh_time){
						refresh = 0;
					}
					
					if(mode_access == 1){
						Module_LCD_goto_xy(0, 1);
						textLCD_string("ALARM        ");
						Module_LCD_goto_xy(0, 2);
						textLCD_string("        ");
						
						mode_access = 0;
					}
					
					switch(alarm_on % 2){
						case 0:
							Module_LCD_goto_xy(13, 1);
							textLCD_string("OFF");
							
							timer_time = timer_reset;
						break;
						
						case 1:
							Module_LCD_goto_xy(13, 1);
							textLCD_string(" ON");
						break;
					}
					
					Module_LCD_goto_xy(8, 2);
					lcd_string16 = t2str(t2h(alarm_time));
					textLCD_string(lcd_string16);
					Module_LCD_goto_xy(10, 2);
					textLCD_string(":");
					Module_LCD_goto_xy(11, 2);
					lcd_string16 = t2str(t2m(alarm_time));
					textLCD_string(lcd_string16);
					Module_LCD_goto_xy(13, 2);
					textLCD_string(":");
					Module_LCD_goto_xy(14, 2);
					lcd_string16 = t2str(t2s(alarm_time));
					textLCD_string(lcd_string16);
				break;
				
				
				case 2:
					if(set_access == 1){
						timer_on++;
						set_access = 0;
					}
					
					if(refresh == refresh_time){
						refresh = 0;
					}
					
					if(mode_access == 1){
						Module_LCD_goto_xy(0, 1);
						textLCD_string("TIMER        ");
						Module_LCD_goto_xy(0, 2);
						textLCD_string("        ");
						
						mode_access = 0;
					}
					
					switch(timer_on % 2){
						case 0:
							Module_LCD_goto_xy(13, 1);
							textLCD_string("OFF");
							
							timer_time = timer_reset % 86400;
							timer_ready = 1;
						break;
						
						case 1:
							Module_LCD_goto_xy(13, 1);
							textLCD_string(" ON");
							
							if(timer_ready == 1){
								timer_end = time + timer_reset;
								timer_ready = 0;
							}
							timer_time = (timer_end - time) % 86400;
						break;
					}
					
					Module_LCD_goto_xy(8, 2);
					lcd_string16 = t2str(t2h(timer_time));
					textLCD_string(lcd_string16);
					Module_LCD_goto_xy(10, 2);
					textLCD_string(":");
					Module_LCD_goto_xy(11, 2);
					lcd_string16 = t2str(t2m(timer_time));
					textLCD_string(lcd_string16);
					Module_LCD_goto_xy(13, 2);
					textLCD_string(":");
					Module_LCD_goto_xy(14, 2);
					lcd_string16 = t2str(t2s(timer_time));
					textLCD_string(lcd_string16);
				break;
				
				
				case 3:
					if(set_access == 1){
						stopwatch_on++;
						set_access = 0;
					}
					
					if(refresh == refresh_time){
						refresh = 0;
					}
					
					if(mode_access == 1){
						Module_LCD_goto_xy(0, 1);
						textLCD_string("STOPWATCH    ");
						Module_LCD_goto_xy(0, 2);
						textLCD_string("        ");
						
						mode_access = 0;
					}
					
					switch(stopwatch_on % 2){
						case 0:
							Module_LCD_goto_xy(13, 1);
							textLCD_string("OFF");
							
							stopwatch_time = 0;
							stopwatch_ready = 1;
						break;
						
						case 1:
							Module_LCD_goto_xy(13, 1);
							textLCD_string(" ON");
							
							if(stopwatch_ready == 1){
								stopwatch_start = time;
								stopwatch_ready = 0;
							}
							stopwatch_time = (time - stopwatch_start) % 86400;
						break;
					}
					
					Module_LCD_goto_xy(8, 2);
					lcd_string16 = t2str(t2h(stopwatch_time));
					textLCD_string(lcd_string16);
					Module_LCD_goto_xy(10, 2);
					textLCD_string(":");
					Module_LCD_goto_xy(11, 2);
					lcd_string16 = t2str(t2m(stopwatch_time));
					textLCD_string(lcd_string16);
					Module_LCD_goto_xy(13, 2);
					textLCD_string(":");
					Module_LCD_goto_xy(14, 2);
					lcd_string16 = t2str(t2s(stopwatch_time));
					textLCD_string(lcd_string16);
				break;
				
				
				case 4:
					if(refresh == refresh_time){
						refresh = 0;
					}
					
					if(mode_access == 1){
						Module_LCD_goto_xy(0, 1);
						textLCD_string("WORLDTIME ");
						Module_LCD_goto_xy(0, 2);
						textLCD_string("        ");
						
						lcd_string16 = timezone(worldtime % 24);
						Module_LCD_goto_xy(10, 1);
						textLCD_string(lcd_string16);
						
						mode_access = 0;
					}
					
					if(set_access == 1){
						worldtime++;
						
						lcd_string16 = timezone(worldtime % 24);
						Module_LCD_goto_xy(10, 1);
						textLCD_string(lcd_string16);
						
						set_access = 0;
					}
					
					second_time = ((time + 86400) - (21 - (worldtime % 24)) * 3600) % 86400;
					
					Module_LCD_goto_xy(8, 2);
					lcd_string16 = t2str(t2h(second_time));
					textLCD_string(lcd_string16);
					Module_LCD_goto_xy(10, 2);
					textLCD_string(":");
					Module_LCD_goto_xy(11, 2);
					lcd_string16 = t2str(t2m(second_time));
					textLCD_string(lcd_string16);
					Module_LCD_goto_xy(13, 2);
					textLCD_string(":");
					Module_LCD_goto_xy(14, 2);
					lcd_string16 = t2str(t2s(second_time));
					textLCD_string(lcd_string16);
				break;
			}
		}
		osThreadYield();
	}
}

void BT_thread2 (void const *argument) {
	while(1){
		if(IN8 == 0){
			set_access = 1;
			osDelay(500);
		}
		if(IN15 == 0){
			mode_access = 1;
			osDelay(500);
		}
		
		uart0_queue_processor();
		if(isflag(F_OK_PROTOCOL)){
			clrflag(F_OK_PROTOCOL);
				if(protocol_cm == 0x01){
					alarm_on++;
					switch_index = 1 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x02){
					timer_on++;
					switch_index = 2 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x03){
					stopwatch_on++;
					switch_index = 3 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x04){
					worldtime--;
					switch_index = 4 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x05){
					switch_index = 4 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x06){
					worldtime++;
					switch_index = 4 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x07){
					set_access = 1;
				}
				else if(protocol_cm == 0x08){
					mode_access = 1;
				}
				else if(protocol_cm == 0x10){ // CURRENT TIME
					time = hms2t(protocol_h, protocol_m, protocol_s);
					switch_index = 5 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x20){ // ALARM
					alarm_time = hms2t(protocol_h, protocol_m, protocol_s);
					switch_index = 1 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x30){ // TIMER
					timer_reset = hms2t(protocol_h, protocol_m, protocol_s);
					switch_index = 2 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x40){ // ANALOG - DIGITAL
					analog_set = hms2t(protocol_h, protocol_m, protocol_s);
					time_sub = abs((analog_set % 43200) - (time % 43200));
					
					if((analog_set % 43200) > (time % 43200)) direction = 0;
					else direction = 1;
					
					time_sub_h = time_sub / 240;
					time_sub_m = (time_sub % 240) / 60;
					time_sub_m += time_sub_h * 4;
					time_sub_s = (time_sub % 240) % 60;
					
					analog_set_on = 1;
					switch_index = 5 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x50){ // ANALOG SUB
					analog_set = hms2t(protocol_h, protocol_m, protocol_s);
					time_sub = abs(analog_set % 43200);
					
					direction = 0;
					
					time_sub_h = time_sub / 240;
					time_sub_m = (time_sub % 240) / 60;
					time_sub_m += time_sub_h * 4;
					time_sub_s = (time_sub % 240) % 60;
					
					analog_set_on = 1;
					switch_index = 5 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x60){ // ANALOG ADD
					analog_set = hms2t(protocol_h, protocol_m, protocol_s);
					time_sub = abs(analog_set % 43200);
					
					direction = 1;
					
					time_sub_h = time_sub / 240;
					time_sub_m = (time_sub % 240) / 60;
					time_sub_m += time_sub_h * 4;
					time_sub_s = (time_sub % 240) % 60;
					
					analog_set_on = 1;
					switch_index = 5 - 1;
					mode_access = 1;
				}
				else if(protocol_cm == 0x70){ // DIGITAL
					time = hms2t(protocol_h, protocol_m, protocol_s);
					switch_index = 5 - 1;
					mode_access = 1;
				}
			}
		osThreadYield();
	}
}

void Timer1_Callback (void const *argument){ //1000ms == 1s
	time++;
	
	if((alarm_on % 2 == 1) && ((alarm_time % 86400) == (time % 86400))) {
		switch_index = 1 - 1;
		mode_access = 1;
		alert = BUZ_SEC + 1;
	}
	if((timer_on % 2 == 1) && ((timer_end - time) % 86400 == 0)){
		switch_index = 2 - 1;
		mode_access = 1;
		alert = BUZ_SEC + 1;
	}
	if(alert > 0){
		if(alert > 1) BUZF(1);
		else BUZF(0);
		alert--;
	}
	if(isflag(F_TIME_UART0)){
		uart_timeout++;
		if(timer_uart0 > TM_3SEC){ 
			uart_timeout = 0;
			swtich_uart0 = 1; 
			clrflag(F_TIME_UART0);
		}	
	}
	
	timer1tick++;
}

void Timer2_Callback (void const *argument){
	if(analog_set_on == 1){
		SMOT_DIR(direction);
		if(direction == 1){
			if(time_sub_m > 4){
				if(ulpass < 1210){
					ulpass = 1210;
					time_sub_m -= 2;
				}
				else if(ulpass < 1810) {
					ulpass = 1810;
					time_sub_m -= 3;
				}
				else{
					ulpass = 2410;
					time_sub_m -= 4;
				}
			}
			else if(time_sub_m > 0){
				ulpass = 610;
				time_sub_m--;
			}
			else if(time_sub_s > 0){
				ulpass = time_sub_s * 10 + 10;
				time_sub_s = 0;
			}
			else{
				ulpass = 10;
				analog_set_on = 0;
			}
		}
		else{
			if(time_sub_m > 4){
				if(ulpass < 1190){
					ulpass = 1190;
					time_sub_m -= 2;
				}
				else if(ulpass < 1790) {
					ulpass = 1790;
					time_sub_m -= 3;
				}
				else{
					ulpass = 2390;
					time_sub_m -= 4;
				}
			}
			else if(time_sub_m > 0){
				ulpass = 590;
				time_sub_m--;
			}
			else if(time_sub_s > 0){
				ulpass = time_sub_s * 10 - 10;
				time_sub_s = 0;
			}
			else{
				ulpass = 10;
				SMOT_DIR(1);
				analog_set_on = 0;
			}
		}
		
	PWM_ConfigOutputChannel(PWMA, PWM_CH3, ulpass, 50);
	}

	timer2tick++;
}

void Timer3_Callback (void const *argument){
	refresh++;
	
	timer3tick++;
}

// Bluetooth Code
void uart0_queue_processor(void){
	if(check_pop0()){
		setflag(F_TIME_UART0);
		uart_timeout=0;
		switch(swtich_uart0){
				case 1:
					if(get_char0 == 0x5F){
						swtich_uart0 = 3; // next
					}
					else{
						swtich_uart0 = 1; // home
						clrflag(F_TIME_UART0); // disable
					}
				break;
					
				case 3:
					if(get_char0 == 0x5D){
						swtich_uart0 = 5; // next
					}
					else{
						swtich_uart0 = 1; // home
						clrflag(F_TIME_UART0); // disable
					}
				break;
					
				case 5:
					if(get_char0 == 0x10){
						protocol_cm = 0x10;
						swtich_uart0 = 11;
					}
					else if(get_char0 == 0x20){
						protocol_cm = 0x20;
						swtich_uart0 = 21;
					}
					else if(get_char0 == 0x30){
						protocol_cm = 0x30;
						swtich_uart0 = 31;
					}
					else if(get_char0 == 0x40){
						protocol_cm = 0x40;
						swtich_uart0 = 41;
					}
					else if(get_char0 == 0x50){
						protocol_cm = 0x50;
						swtich_uart0 = 51;
					}
					else if(get_char0 == 0x60){
						protocol_cm = 0x60;
						swtich_uart0 = 61;
					}
					else if(get_char0 == 0x70){
						protocol_cm = 0x70;
						swtich_uart0 = 71;
					}
					else{
						protocol_cm = get_char0; // protocol command
						swtich_uart0 = 7; // next
					}
				break;
					
				case 7:
					if(get_char0 == 0x0D){
						swtich_uart0 = 9; // next
					}
					else{
						swtich_uart0 = 1; // home
						clrflag(F_TIME_UART0); // disable
					}
				break;
					
				case 9:
					if(get_char0 == 0x0A){
						setflag(F_OK_PROTOCOL);
					}
					clrflag(F_TIME_UART0); // disable
					swtich_uart0 = 1; // home
				break;
					
					
				case 11:
					protocol_h = get_char0;
					swtich_uart0 = 13; // next
				break;
					
				case 13:
					protocol_m = get_char0;
					swtich_uart0 = 15; // next
				break;
					
				case 15:
					protocol_s = get_char0;
					swtich_uart0 = 7; // next
				break;
					
					
				case 21:
					protocol_h = get_char0;
					swtich_uart0 = 23; // next
				break;
					
				case 23:
					protocol_m = get_char0;
					swtich_uart0 = 25; // next
				break;
					
				case 25:
					protocol_s = get_char0;
					swtich_uart0 = 7; // next
				break;
					
					
				case 31:
					protocol_h = get_char0;
					swtich_uart0 = 33; // next
				break;
					
				case 33:
					protocol_m = get_char0;
					swtich_uart0 = 35; // next
				break;
					
				case 35:
					protocol_s = get_char0;
					swtich_uart0 = 7; // next
				break;
				
				
				case 41:
					protocol_h = get_char0;
					swtich_uart0 = 43; // next
				break;
					
				case 43:
					protocol_m = get_char0;
					swtich_uart0 = 45; // next
				break;
					
				case 45:
					protocol_s = get_char0;
					swtich_uart0 = 7; // next
				break;
				
				
				case 51:
					protocol_h = get_char0;
					swtich_uart0 = 53; // next
				break;
					
				case 53:
					protocol_m = get_char0;
					swtich_uart0 = 55; // next
				break;
					
				case 55:
					protocol_s = get_char0;
					swtich_uart0 = 7; // next
				break;
				
				
				case 61:
					protocol_h = get_char0;
					swtich_uart0 = 63; // next
				break;
					
				case 63:
					protocol_m = get_char0;
					swtich_uart0 = 65; // next
				break;
					
				case 65:
					protocol_s = get_char0;
					swtich_uart0 = 7; // next
				break;
				
				
				case 71:
					protocol_h = get_char0;
					swtich_uart0 = 73; // next
				break;
					
				case 73:
					protocol_m = get_char0;
					swtich_uart0 = 75; // next
				break;
					
				case 75:
					protocol_s = get_char0;
					swtich_uart0 = 7; // next
				break;
		}
	}
}
// CommunicationUtility
unsigned char check_pop0(void){ // BT
	if(q0.wp != q0.rp){
		get_char0=(q0.buffer[q0.rp]);	
		q0.rp++;						
		if(q0.rp> QSIZE)	q0.rp=0;	
		return 1;		
	}  //end if                      
	return 0;
} //end check_pop
unsigned char check_pop1(void){
	if(q1.wp != q1.rp){
		get_char1=(q1.buffer[q1.rp]);	
		q1.rp++;						
		if(q1.rp> QSIZE)	q1.rp=0;	
		return 1;		
	}  //end if                      
	return 0;
} //end check_pop

void ring_ini1(void){
	q1.rp=0;
	q1.wp=0;
}	

// uart
void UART02_IRQHandler(uint32_t param){ 
	uint32_t u32IntSts0 = UART0->ISR;
	
		if(u32IntSts0 & UART_ISR_RDA_INT_Msk) {
		while(!UART_GET_RX_EMPTY(UART0)){
			q0.buffer[q0.wp]= UART_READ(UART0);
			q0.wp++;
			if(q0.wp>QSIZE) q0.wp=0;
		}	
	}
} 
void UART1_IRQHandler(uint32_t param){ // UART1_IRQHandler
	
	uint32_t u32IntSts= UART1->ISR;
	
		if(u32IntSts & UART_ISR_RDA_INT_Msk) {
		while(!UART_GET_RX_EMPTY(UART1)){
			q1.buffer[q1.wp]= UART_READ(UART1);
			q1.wp++;
			if(q1.wp>QSIZE) q1.wp=0;
		}	
	}
}

void putstring1(unsigned char *pui8Buffer){     // 
unsigned short rcountx;

	for(rcountx=0; pui8Buffer[rcountx]!='\0'; rcountx++){
		if(pui8Buffer[rcountx]=='\n'){
		}
		else {
			UART_WRITE(UART1, pui8Buffer[rcountx]);			
		}
	}	
}	

void putstring0(unsigned char *pui8Buffer){      
unsigned short rcountx;

	for(rcountx=0; pui8Buffer[rcountx]!='\0'; rcountx++){
		if(pui8Buffer[rcountx]=='\n'){
		}
		else {
			UART_WRITE(UART0, pui8Buffer[rcountx]);			
		}
	}	
}	
// Utility
unsigned long isflag(unsigned long flag){
	return (runflag & flag);
}

void setflag(unsigned long flag){
	 runflag |= flag;
}

void clrflag(unsigned long flag){
	runflag &= ~flag;
}

void togflag(unsigned long flag){
	runflag ^= flag;
}
