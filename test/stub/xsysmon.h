/* Stand-in for the PYNQ BSP header, for host_test.sh */
#pragma once
typedef struct{unsigned BaseAddress;}XSysMon_Config;typedef struct{int x;}XSysMon;
#ifndef XST_SUCCESS
#define XST_SUCCESS 0
#endif
#define XSM_SR_EOS_MASK 1
#define XSM_CH_AUX_MIN 16
XSysMon_Config*XSysMon_LookupConfig(int);int XSysMon_CfgInitialize(XSysMon*,XSysMon_Config*,unsigned);unsigned XSysMon_GetStatus(XSysMon*);unsigned short XSysMon_GetAdcData(XSysMon*,int);
