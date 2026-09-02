#include "servo.h"
#include "double_tof.h"
#include "server.h"
#include "dati_condivisi.h"
#include "display.h"

#define PI 3.14159265

bool isScanning = true;
std::vector<Punto> punti;
std::mutex puntiMutex;

int16_t previousDis1 = 0;
int16_t previousDis2 = 0;
const int8_t SOGLIA_VARIAZIONE = 150; // 15 cm
const float passo_fisso = 1.0;
float passo_variabile = 0.5;
int baseDelayTime = 100;

void setup() {
  Serial.begin(115200);
  Wire.begin();
  servo_setup();
  tof_setup();
  web_setup(); 
  screen_setup();
}

void loop() {

  if (!isScanning) {
    delay(baseDelayTime);
    return;
  }

  float angolo = get_angle();
  if (angolo >= 180.0) {
    isScanning = false;
    return;
  }

  int16_t dis1 = tof_measure_1() + 50; // offset del supporto
  int16_t dis2 = tof_measure_2() + 50;

  float x1 = dis1 * cos(angolo * PI / 180.0);
  float y1 = dis1 * sin(angolo * PI / 180.0);
  float x2 = dis2 * cos((angolo + 180.0) * PI / 180.0);
  float y2 = dis2 * sin((angolo + 180.0) * PI / 180.0);

    {
      std::lock_guard<std::mutex> lock(puntiMutex);
      punti.push_back({x1, y1});
      punti.push_back({x2, y2});
    }

  if (angolo > 0.0) {
    float delta1 = fabs(dis1 - previousDis1);
    float delta2 = fabs(dis2 - previousDis2);
    float maxDelta = (delta1 > delta2) ? delta1 : delta2;

    if (maxDelta > SOGLIA_VARIAZIONE) {
      set_step(passo_variabile);
    } else {
      set_step(passo_fisso);
    }
  }

  previousDis1 = dis1;
  previousDis2 = dis2;

  servo_update();
}
