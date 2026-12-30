#pragma once
#include <8052.h>
__sfr __at(0x9a) S2CON;
__sfr __at(0x9b) S2BUF;
__sfr __at(0x8e) AUXR;
__sfr __at(0xd6) T2H;
__sfr __at(0xd7) T2L;
__sfr __at(0xc0) P4;
__sbit __at(0xc2) COL2;
__sbit __at(0xc4) COL1;
#define COL3 P3_5
#define DQ P1_4
#define CE P1_3
#define IO P2_3
#define CLK P1_7
#define SDA P2_1
#define SCL P2_0
#define TX P2_2
#define RX P2_4
