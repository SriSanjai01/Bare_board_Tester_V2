#pragma once
#include "Arduino.h"
// kept by the emulator: survives a reboot or a power cut, like the ESP32's flash
struct Preferences{bool begin(const char*,bool){return true;}
 size_t putBytes(const char*k,const void*p,size_t n){ecall4(15,(long)k,(long)p,(long)n,0);return n;}
 size_t getBytesLength(const char*k){long n=ecall4(16,(long)k,0,0,0);return n<0?0:n;}
 size_t getBytes(const char*k,void*p,size_t n){long r=ecall4(16,(long)k,(long)p,(long)n,0);return r<0?0:r;}
 String getString(const char*k,const char*d){char b[200];long r=ecall4(16,(long)k,(long)b,199,0);if(r<0)return String(d);b[std::min(r,199L)]=0;return String(b);}
 size_t putString(const char*k,const String&s){ecall4(15,(long)k,(long)s.c_str(),(long)s.size(),0);return s.size();}};
