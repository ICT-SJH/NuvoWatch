/*	Purpose : AER(ARM Embedded RTOS) Project
	Target Name : Cortex-M0 NUC130 RTOS-T37
	Compiler : MDK-ARM Compiler V5
	CMSIS : NUC130_CMSIS302_LIBRARY
	Document : ARM_Embedded_RTOS_읽어두기.txt
	Information : https://cafe.naver.com/fws
	---------------------------------------------------------------
	Copyright by FirmwareBank Inc,. All Rights Reserved. */
	
#ifndef __AER_H__
#define __AER_H__

#include "cmsis_os.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "NUC100Series.h"

#ifndef true
#define true 1
#endif

#ifndef false
#define false 0
#endif	

#define QSIZE 120	

// runflag define
#define F_IN8_INT 		0x80000000
#define F_IN15_INT 		0x40000000

#define F_BUZ_ON 		0x08000000
#define F_LEDR_ON 		0x04000000
#define F_LEDG_ON 		0x02000000

#define F_GAME_ON 		0x00800000

#define F_I2C_CHECK 	0x00400000

#define TEMP_VOLT		0x0

// Running 
#define F_TIME_UART0	0x00008000
#define F_OK_PROTOCOL	0x00002000

// timer, RTOS에서는 스레드 타이머가 1ms 이므로 아래 사항 변경
#define TM_1SEC		1000
#define TM_2SEC		2000
#define TM_3SEC		3000	
#define TM_4SEC		4000
#define TM_5SEC		5000
#define TM_10SEC	10000
#define TM_20SEC	20000
#define TM_30SEC	30000
#define TM_40SEC	40000

#define TM_10mS		10
#define TM_20mS		20
#define TM_50mS		50
#define TM_100mS	100
#define TM_200mS	200	
#define TM_500mS	500

#define TM_1000mS	1000
#define TM_3000mS	3000

// Hardware, OUT
#define	SMOT_RESET(OOn)		(PC6 = (OOn)? 1 : 0)	
#define	SMOT_Sleep(OOn)		(PB3 = (OOn)? 1 : 0)	
#define	SMOT_STEP_PWM(OOn)	(PA15 = (OOn)? 1 : 0)	
#define	SMOT_DIR(OOn)		(PB2 = (OOn)? 1 : 0)	

#define LEDGF(bon)		(PA6 = (bon)? 0 : 1)	
#define LEDRF(bon)		(PA7 = (bon)? 0 : 1)	
#define	BUZF(OOn)		(PA5 = (OOn)? 0 : 1)	

#define LEDGP		(PA6)
#define LEDRP		(PA7)
#define BUZP		(PA5)

// Hardware, IN
#define IN8 	(PB8)	// 버튼 8 
#define IN15 	(PB15)	// 버튼 15 

#endif
