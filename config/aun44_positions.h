/*
 * 左右・行（T M B H）・内側からの列。 RX は配列で場所が変わる 1 キー。
 *
 *   LT5 LT4 LT3 LT2 LT1 LT0     RT0 RT1 RT2 RT3 RT4 RT5
 *   LM5 LM4 LM3 LM2 LM1 LM0     RM0 RM1 RM2 RM3 RM4 RM5
 *   LB5 LB4 LB3 LB2 LB1 LB0 RX  RB0 RB1 RB2 RB3 RB4 RB5
 *           LH4 LH3 LH2 LH1 LH0 RH0 RH1
 */

#pragma once

#define LT5 0
#define LT4 1
#define LT3 2
#define LT2 3
#define LT1 4
#define LT0 5
#define RT0 6
#define RT1 7
#define RT2 8
#define RT3 9
#define RT4 10
#define RT5 11

#define LM5 12
#define LM4 13
#define LM3 14
#define LM2 15
#define LM1 16
#define LM0 17
#define RM0 18
#define RM1 19
#define RM2 20
#define RM3 21
#define RM4 22
#define RM5 23

#define LB5 24
#define LB4 25
#define LB3 26
#define LB2 27
#define LB1 28
#define LB0 29
#define RX 30
#define RB0 31
#define RB1 32
#define RB2 33
#define RB3 34
#define RB4 35
#define RB5 36

#define LH4 37
#define LH3 38
#define LH2 39
#define LH1 40
#define LH0 41
#define RH0 42
#define RH1 43
