#pragma once
#include "Arduino.h"
inline std::string FAULT;
enum{HTTP_GET,HTTP_POST};
#define HTTP_MAX_DATA_WAIT 5000
enum HTTPClientStatus{HC_NONE,HC_WAIT_READ,HC_WAIT_CLOSE};
struct WebServer{ std::map<std::string,std::function<void()>>h; std::map<std::string,std::string>q; std::string body,hdr,out; bool x=false;
 HTTPClientStatus _currentStatus=HC_NONE;unsigned long _statusChange=0;virtual ~WebServer(){}
 WebServer(int){} void on(const char*p,int m,std::function<void()>f){h[(m==HTTP_POST?"POST ":"GET ")+std::string(p)]=f;} void collectHeaders(const char**,int){}
 bool hasHeader(const char*){return x;} String arg(const char*k){return String(std::string(k)=="plain"?body:q[k]);}
 void sendHeader(const char*a,const char*b){hdr+=std::string(a)+": "+b+"\r\n";}
 void send(int c,const char*t,const std::string&s){out="HTTP/1.1 "+std::to_string(c)+" X\r\nContent-Type: "+t+"\r\n"+hdr+"Connection: close\r\nContent-Length: "+std::to_string(s.size())+"\r\n\r\n"+s;}
 void send_P(int c,const char*t,const char*s){send(c,t,s);}
 void begin(){}
 // like the library: one client at a time, and up to 5 s of waiting for one that has connected but says nothing (/world/silent)
 virtual void handleClient(){if(_currentStatus==HC_WAIT_READ){if(millis()-_statusChange<=HTTP_MAX_DATA_WAIT)return;_currentStatus=HC_NONE;}
  static char rb[60000];int n=ecall(2,(long)rb,sizeof rb);if(n<=0)return;std::string r(rb,n);if(r=="SILENT"){_currentStatus=HC_WAIT_READ;_statusChange=millis();return;}size_t e=r.find("\r\n\r\n");std::string lo=r.substr(0,e);for(auto&k:lo)k=tolower(k);
  x=lo.find("\r\nx-v2:")!=std::string::npos;body=r.substr(e+4);size_t s1=r.find(' '),s2=r.find(' ',s1+1);std::string u=r.substr(s1+1,s2-s1-1),m=r.substr(0,s1);q.clear();size_t qm=u.find('?');if(qm!=std::string::npos){std::string s=u.substr(qm+1);u=u.substr(0,qm);size_t eq=s.find('=');if(eq!=std::string::npos)q[s.substr(0,eq)]=s.substr(eq+1);}
  hdr="";out="HTTP/1.1 404 X\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
  if(u=="/sim"){char t[300];snprintf(t,300,"{\"ms\":%u,\"maxstep\":%.2f,\"writes\":%d,\"on\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]}",(unsigned)millis(),MAXSTEP,WRITES,ATT[16],ATT[17],ATT[18],ATT[19],ATT[21],ATT[22],ATT[25],ATT[26],ATT[27],ATT[13]);send(200,"application/json",t);}
  else if(u=="/trace"){send(200,"text/plain",TRACE);TRACE="";} else if(u=="/ser"){Serial.in+=body;hdr+="Access-Control-Allow-Origin: *\r\n";send(200,"text/plain","ok");} else if(u=="/serout"){hdr+="Access-Control-Allow-Origin: *\r\n";send(200,"text/plain",Serial.out);Serial.out="";} else if(u=="/fault"){FAULT=q["v"];send(200,"text/plain","ok");} else if(u=="/sense"){SENSE=q["v"]=="1";send(200,"text/plain","ok");}
  else if(h.count(m+" "+u))h[m+" "+u]();
  ecall(3,(long)out.data(),out.size());}
};
