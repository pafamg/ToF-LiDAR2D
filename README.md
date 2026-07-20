# LiDAR 2D artigianale con risoluzione adattiva e visualizzazione web

Il progetto consiste nella realizzazione di un LiDAR (Light Detection and Ranging) 2D artigianale per la mappatura planimetrica di un ambiente chiuso.
Il sistema utilizza un servomotore Miuzei MZ996 per far ruotare una torretta di scansione su cui sono ospitati due sensori Time-of-Flight VL53L0X, montati in opposizione. In questo modo, per ogni posizione angolare del servo vengono rilevate due distanze in direzioni opposte.

La scansione è gestita da un microcontrollore ESP32, che funge anche da server web e host di un'interfaccia utente per visualizzare in tempo reale la mappa generata. Il frontend effettua un polling dell'endpoint /api/points ogni 3 secondi per aggiornare la mappa con i punti via via acquisiti.

Risoluzione adattiva: la scansione procede a passi ampi nelle zone uniformi, ma riduce il passo quando rileva variazioni repentine di distanza, aumentando la densità di campionamento in corrispondenza di ostacoli e pareti.

La visualizzazione della scansione avviene in tempo reale su browser, con controllo scalabile (px/mm), con accumulo progressivo dei punti.


### Componenti hardware
| Componente | Modello / Specifiche | Quantità |
|------------|----------------------|----------|
| Microcontrollore | ESP32 | 1 |
| Servomotore | Miuzei MZ996 | 1 |
| Sensori ToF | ST VL53L0X (I²C) | 2 |
| Schermo | 0.96inch OLED| 1
| Alimentazione | Powerbank 20.000mAh | 1 

### Collegamenti elettrici

| Componente | Pin ESP32 | Note |
|------------|-----------|------|
| Servomotore (PWM) | GPIO 4 | \ |
| Alimentazione servo | 3.3V, GND | \ |
| Sensore ToF #1 (VL53L0X) | SDA → GPIO 21<br>SCL → GPIO 22 <br> XSHUT → GPIO 18| Indirizzo I²C: 0x30 |
| Sensore ToF #2 (VL53L0X) | SDA → GPIO 21<br>SCL → GPIO 22 <br> XSHUT → GPIO 19 | Indirizzo I²C: 0x31 |
| Alimentazione sensori | 3.3V, GND | \ |
| Display OLED | SDA → GPIO 21<br>SCL → GPIO 22 | Indirizzo I²C: 0x3C |
| Powerbank | collegato a porta usb della ESP32 | \ 

### Architettura software

Il codice è organizzato in moduli:

    - main.ino: esegue il setup di tutti i componenti ed esegue un ciclo che esegue le misurazioni e la loro conversione da coordinate polari (distanza, angolo) in coordinate cartesiane, infine muove il servo in base alla distanza precedente;

    - servo.cpp: controllo del servomotore, utilizzo della funzione millis() per non bloccare durante il movimento;

    - double_tof.cpp: gestione dei due sensori VL53L0X, con metodi di cambio modalità ed esecuzione media;

    - server.h / server.cpp: server asincrono, definisce gli endpoint REST e serve la pagina HTML;

    - dati_condivisi.h: variabili globali condivise;

    - display.h / display.cpp: gestione di un display OLED per debug per visualizzazione indirizzo IP della board sulla rete locale;

### Endpoint principali
| Endpoint | Metodo | Descrizione |
|----------|--------|-------------|
| `/` | GET | Serve la pagina HTML |
| `/api/points` | GET | Restituisce i punti accumulati e **svuota** il vettore sull’ESP32 |
| `/reset` | POST | Resetta la scansione (svuota punti, angolo settato a 0, ferma il servo in attesa del nuovo avvio) |
| `/stopCurrent` | POST | Ferma la scansione (sospende il loop) |
| `/restartCurrent` | POST | Riprende la scansione |
| `/mediaPunti` | POST | Attiva/disattiva la media dei punti (modalità opzionale) |
| `/cambioModalita` | POST | Alterna tra modalità *Long Range* (fino a 2 m) e *High Accuracy* sui sensori |
| `/api/status` | GET | Restituisce lo stato corrente (modalità, media attiva) |

    Nota: l’endpoint /api/points è protetto da un oggetto mutex (puntiMutex) per evitare race condition tra il loop di aggiunta e la lettura del vettore.

### Librerie

    - WiFi.h : permette la connessione della board al WiFi

    - Wire.h: per la comunicazione I²C

    - ESPAsyncWebServer (https://github.com/me-no-dev/ESPAsyncWebServer): permette la creazione di server asincrono

    - AsyncTCP (https://github.com/me-no-dev/AsyncTCP): necessaria a ESPAsyncWebServer per un corretto funzionamento

    - ArduinoJson (https://arduinojson.org/): permette la serializzazione e deserializzazione di dati in formato JSON

    - ESP32Servo (https://github.com/madhephaestus/ESP32Servo): libreria per controllo servo motore

    - VL53L0X (https://github.com/adafruit/Adafruit_VL53L0X): libreria per controllo sensori TOF
    
    - per il display OLED:
        - Adafruit-GFX-Library (https://github.com/adafruit/Adafruit-GFX-Library)
        - Adafruit_SSD1306 (https://github.com/adafruit/Adafruit_SSD1306)

    - librerie c++ per gestione dati e calcoli:
        <vector>, <cmath> , <mutex>

### Configurazione WiFi

 Una volta inserite le credenziali nel file `server.cpp` in alto:

```cpp
const char* ssid = "ssid";
const char* password = "password";
```

Una volta acceso il Lidar, il led mostrerà l'indirizzo ip della board sulla rete locale. 

### Server web

La pagina che si presenta all'indirizzo IP offre diverse funzionalità:

    - Nuova scansione: pulisce il grafico e imposta l'angolo del motore a zero
    - Ferma scansione: interrompe la scansione corrente
    - riprendi scansione: riprende la scansione corrente, oppure avvia una nuova scansione dopo aver premuto 'Nuova scansione'
    - Esegui media: cambia la modalità operativa dei sensori, facendo fare ad ogni sensore la media aritmetica su 10 misurazioni (rallenta notevolmente la scansione, a fronte di punti più precisi)
    - cambia modalità di scansione: permette di cambiare la modalità di scansione dei sensori, passando dalla modalità HIGH_ACCURACY  alla modalità LONG_RANGE e viceversa

### Licenza:
    vedi sezione Licenza.


### Immagini e Video
    Sono presenti immagini e video di dimostrazione del funzionamento del sistema. Le prove sono eseguite in diverse modalità e diversi ambienti: la modalità long range dei sensori TOF arriva fino a 2 metri. Dai video dimostrativi si vede che un lato della stanza non viene rilevato, negli esempi all'interno della scatola in modalità high accuracy, specialmente se si esegue la media, aumenta la precisione. 