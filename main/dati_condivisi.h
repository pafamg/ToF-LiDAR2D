#ifndef DATI_CONDIVISI_H
#define DATI_CONDIVISI_H

#include <vector> 
#include <cmath> 
#include <cstdint> 
#include <Arduino.h>
#include <mutex> // per blocco trasferimento dati
#include <Wire.h>


struct Punto {
    float x;
    float y;
};

extern std::vector<Punto> punti;
extern bool datiPronti;
extern bool isScanning;
extern bool longRange;
extern bool eseguiMedia;
extern String IpAddress;
extern std::mutex puntiMutex;

#endif