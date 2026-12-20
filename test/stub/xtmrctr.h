/* Stand-in for the PYNQ BSP header, for host_test.sh */
#pragma once
typedef struct{int x;}XTmrCtr;
#ifndef XST_SUCCESS
#define XST_SUCCESS 0
#endif
#define XTC_AUTO_RELOAD_OPTION 1
int XTmrCtr_Initialize(XTmrCtr*,int);void XTmrCtr_SetOptions(XTmrCtr*,int,int);void XTmrCtr_Start(XTmrCtr*,int);unsigned XTmrCtr_GetTimerCounterReg(unsigned,int);
