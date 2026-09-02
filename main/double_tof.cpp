#include "double_tof.h"

#define LOX1_ADDRESS 0x30
#define LOX2_ADDRESS 0x31

// Pin XSHUT
#define SHT_LOX1 18
#define SHT_LOX2 19

static Adafruit_VL53L0X lox1 = Adafruit_VL53L0X();
static Adafruit_VL53L0X lox2 = Adafruit_VL53L0X();

bool eseguiMedia = false;
bool longRange = false;

void setID() {
  digitalWrite(SHT_LOX1, LOW);
  digitalWrite(SHT_LOX2, LOW);
  delay(10);

  digitalWrite(SHT_LOX1, HIGH);
  digitalWrite(SHT_LOX2, LOW);
  delay(10);

  if (!lox1.begin(LOX1_ADDRESS, false, &Wire, Adafruit_VL53L0X::VL53L0X_SENSE_HIGH_ACCURACY)) {
    Serial.println(F("Errore: sensore 1 non trovato!"));
    while (1);
  }
  delay(10);

  digitalWrite(SHT_LOX2, HIGH);
  delay(10);

  if (!lox2.begin(LOX2_ADDRESS, false, &Wire, Adafruit_VL53L0X::VL53L0X_SENSE_HIGH_ACCURACY)) {
    Serial.println(F("Errore: sensore 2 non trovato!"));
    while (1);
  }

  Serial.println("setup sensori tof completato");
}

void tof_setup() {
  pinMode(SHT_LOX1, OUTPUT);
  pinMode(SHT_LOX2, OUTPUT);

  setID();
}

int16_t mediaMisura(Adafruit_VL53L0X &sensor) {
  const int numeroMisure = 10;
  int32_t somma = 0;
  int count = 0;
  
  for (int i = 0; i < numeroMisure; i++) {
    VL53L0X_RangingMeasurementData_t misura;
    sensor.rangingTest(&misura, false);
    
    if (misura.RangeStatus == 0) {
      somma += misura.RangeMilliMeter;
      count++;
    }
  }
  
  if (count == 0) return 0; 
  return (int16_t)(somma / count);
}

int16_t misuraSingola(Adafruit_VL53L0X &sensor){
  VL53L0X_RangingMeasurementData_t misura;
  sensor.rangingTest(&misura, false);
  if(misura.RangeStatus == 0){
    return misura.RangeMilliMeter;
  }
  return 0;
}

int16_t tof_measure_1() {
  if(eseguiMedia){
    return mediaMisura(lox1);
  }
  return misuraSingola(lox1);
}

int16_t tof_measure_2() {
  if(eseguiMedia){
    return mediaMisura(lox2);
  }
  return misuraSingola(lox2);
}

void changeScanningMode(){
  if(!longRange){
    lox1.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_HIGH_ACCURACY);
    lox2.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_HIGH_ACCURACY);
  }
  lox1.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_LONG_RANGE);
  lox2.configSensor(Adafruit_VL53L0X::VL53L0X_SENSE_LONG_RANGE);
}



