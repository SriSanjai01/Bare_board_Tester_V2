#pragma once
#include "Arduino.h"
// I2C for the simulator: every transaction goes to the simulated machine (TCA9548A and four AS5600)
struct TwoWire{uint8_t a=0,tx[32],rx[32];int tn=0,rn=0,rp=0;
 bool begin(int,int,uint32_t){return true;}
 void beginTransmission(uint8_t ad){a=ad;tn=0;}
 size_t write(uint8_t v){if(tn<32)tx[tn++]=v;return 1;}
 uint8_t endTransmission(bool stop=true){return (uint8_t)ecall(17,a,(long)tx,tn);}
 uint8_t requestFrom(uint8_t ad,uint8_t n){rn=(int)ecall(18,ad,(long)rx,n);if(rn<0)rn=0;rp=0;return (uint8_t)rn;}
 int read(){return rp<rn?rx[rp++]:-1;}
};
inline TwoWire Wire;
