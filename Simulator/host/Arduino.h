#pragma once
#include <string>
#include <cstring>
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cmath>
#include <algorithm>
#include <functional>
#include <map>
using std::min; using std::max;
inline long max(long a,int b){return a>b?a:b;}
struct String:std::string{ using std::string::string; String(){} String(const std::string&s):std::string(s){} String(const char*s):std::string(s?s:""){} explicit String(int v):std::string(std::to_string(v)){} String(double v,int d){char b[32];snprintf(b,32,"%.*f",d,v);assign(b);}
 int indexOf(char c,int from=0)const{size_t r=find(c,from);return r==npos?-1:(int)r;} String substring(int a,int b=-1)const{return String(b<0?substr(a):substr(a,b-a));} void trim(){size_t a=find_first_not_of(" \r\n\t");if(a==npos){clear();return;}size_t b=find_last_not_of(" \r\n\t");*this=String(substr(a,b-a+1));}
 size_t write(uint8_t c){push_back(c);return 1;} size_t write(const uint8_t*p,size_t n){append((const char*)p,n);return n;}
 long toInt()const{return atol(c_str());} String&operator+=(char c){push_back(c);return*this;} String&operator+=(const std::string&o){append(o);return*this;} String&operator+=(const char*o){append(o);return*this;} };
inline String operator+(const String&a,int b){return String((const std::string&)a+std::to_string(b));}
#define PROGMEM
#define constrain(a,l,h) ((a)<(l)?(l):((a)>(h)?(h):(a)))
enum{LOW,HIGH,OUTPUT,INPUT_PULLDOWN,INPUT};
inline long ecall(long n,long a=0,long b=0,long c=0){register long a0 asm("a0")=a,a1 asm("a1")=b,a2 asm("a2")=c,a7 asm("a7")=n;asm volatile("ecall":"+r"(a0):"r"(a1),"r"(a2),"r"(a7):"memory");return a0;}
inline long ecall4(long n,long a,long b,long c,long d){register long a0 asm("a0")=a,a1 asm("a1")=b,a2 asm("a2")=c,a3 asm("a3")=d,a7 asm("a7")=n;asm volatile("ecall":"+r"(a0):"r"(a1),"r"(a2),"r"(a3),"r"(a7):"memory");return a0;}
inline uint32_t millis(){return ecall(1);} inline void delay(int ms){ecall(4,ms);}
// simulated outputs
inline double PW[40]; inline bool ATT[40]; inline double MAXSTEP=0; inline int WRITES=0; inline std::string TRACE; inline bool SENSE=true; inline int DRIVE=0;
inline bool ledcAttach(int p,int,int){ATT[p]=true;PW[p]=0;ecall(10,p);return true;} inline void ledcDetach(int p){ATT[p]=false;PW[p]=0;ecall(12,p);}
inline void ledcWrite(int p,uint32_t d){ecall(11,p,d);double u=d*20000.0/65536;if(PW[p]>0)MAXSTEP=std::max(MAXSTEP,fabs(u-PW[p]));PW[p]=u;WRITES++;if(p>=16&&p<=19&&PW[16]>0&&PW[17]>0&&PW[18]>0&&PW[19]>0&&p==19){char b[90];snprintf(b,90,"%.1f,%.1f,%.1f,%.1f,%.0f,%.0f\n",PW[16],PW[17],PW[18],PW[19],PW[21],PW[22]);TRACE+=b;}}
inline void pinMode(int,int){} inline void digitalWrite(int p,int v){ecall(13,p,v);if(p==32)DRIVE=v;} inline bool(*HOOK)()=0; inline int digitalRead(int p){long w=ecall(14,p);if(w>=0)return w;return DRIVE&&(HOOK?HOOK():SENSE);}
inline uint32_t esp_random(){return rand();}
struct Ser{std::string in,out; void begin(int){} void setRxBufferSize(int){} void setTxBufferSize(int){} int available(){return (int)in.size();} int read(){if(in.empty())return -1;char c=in[0];in.erase(0,1);return (unsigned char)c;}
 void println(){out+="\n";} void println(const char*s){out+=s;out+="\n";} void println(const std::string&s){out+=s;out+="\n";} void printf(const char*f,...){char b[2000];va_list a;va_start(a,f);vsnprintf(b,sizeof b,f,a);va_end(a);out+=b;}}; inline Ser Serial;
