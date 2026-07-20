#ifndef SERVER_H
#define SERVER_H

#include "dati_condivisi.h"
#include "servo.h"
#include "double_tof.h"
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h> 

void web_setup();

#endif