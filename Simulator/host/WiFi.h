#pragma once
#include "Arduino.h"
enum{WIFI_AP};struct IP{String toString(){return "127.0.0.1:8092";}};struct WF{void persistent(bool){}void mode(int){}bool softAP(const char*,const String&,int,int,int){return true;}IP softAPIP(){return{};}};inline WF WiFi;
