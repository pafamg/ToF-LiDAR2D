#include "server.h"

const char* ssid = "";
const char* password = "";

String IpAddress = "";

AsyncWebServer server(80);

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Mappa della stanza</title>
  <style>
    body {
      display: flex;
      flex-direction: column;
      align-items: center;
      justify-content: center;
      margin: 20px;
      font-family: sans-serif;
    }
    h1, .status, div, canvas, .legend {
      text-align: center;
    }
    .status {
      margin: 8px 0;
    }
    canvas {
      display: block;
      margin: 10px auto;
    }
    .legend {
      margin-top: 8px;
    }
    button {
      margin: 6px;
      padding: 8px 16px;
      font-size: 16px;
    }
    input[type="number"] {
      width: 80px;
    }
  </style>
</head>
<body>
  <h1>Pianta della stanza</h1>
  <div class="status">
    <span id="statusText">Caricamento dati...</span>
  </div>
  <div>
    <button id="resetBtn" style="margin: 10px; padding: 8px 16px; font-size: 16px;">
      Nuova scansione
    </button>
    <button id="stopBtn" style="margin: 10px; padding: 8px 16px; font-size: 16px;">
      Ferma scansione in corso
    </button>
    <button id="restartBtn" style="margin: 10px; padding: 8px 16px; font-size: 16px;">
      Riprendi scansione
    </button>
    <button id="eseguiMedia" style="margin: 10px; padding: 8px 16px; font-size: 16px;">
      esegui Media delle misurazioni
    </button>
    <button id="scanningMode" style="margin: 10px; padding: 8px 16px; font-size: 16px;">
      Cambio Modalità Scansione
    </button>
  </div>
  <div>
    <label for="scaleInput">Scala (px/mm):</label>
    <input type="number" id="scaleInput" value="0.5" step="0.05" min="0.01" max="2" style="width:80px;">
  </div>
  <div>
    <p>
      Modalità scansione: <span id="longRangeStatus">?</span> &nbsp;|&nbsp;
      Media punti: <span id="mediaStatus">?</span>
    </p>
  </div>
  <canvas id="mapCanvas" width="600" height="600"></canvas>
  <div class="legend">
    <span style="color:#e74c3c;">●</span> Ostacoli rilevati &nbsp;|&nbsp;
    Scala: <span id="scaleLabel">0.5</span> px/mm &nbsp;|&nbsp;
    Centro = sensore
  </div>

  <script>
    (function() {

      
      const canvas = document.getElementById('mapCanvas');
      const ctx = canvas.getContext('2d');
      const statusText = document.getElementById('statusText');
      const scaleLabel = document.getElementById('scaleLabel');

      let scale = 0.5;
      const CENTER_X = canvas.width / 2;
      const CENTER_Y = canvas.height / 2;

      const mediaStatus = document.getElementById('mediaStatus');
      const longRangeStatus = document.getElementById('longRangeStatus');


      let points = [];

      // funzione di disegno
      function draw() {
        ctx.clearRect(0, 0, canvas.width, canvas.height);

        ctx.save();
        ctx.strokeStyle = '#ccc';
        ctx.lineWidth = 1;
        ctx.beginPath();
        ctx.moveTo(0, CENTER_Y);
        ctx.lineTo(canvas.width, CENTER_Y);
        ctx.moveTo(CENTER_X, 0);
        ctx.lineTo(CENTER_X, canvas.height);
        ctx.stroke();

        ctx.fillStyle = '#999';
        ctx.font = '10px sans-serif';
        ctx.textAlign = 'center';
        ctx.textBaseline = 'top';
        for (let d = -3000; d <= 3000; d += 50) {
          if (d === 0) continue;
          const px = CENTER_X + d * scale;
          if (px >= 0 && px <= canvas.width) {
            ctx.beginPath();
            ctx.moveTo(px, CENTER_Y - 5);
            ctx.lineTo(px, CENTER_Y + 5);
            ctx.stroke();
            ctx.fillText(d + 'mm', px, CENTER_Y + 8);
          }
          const py = CENTER_Y - d * scale;
          if (py >= 0 && py <= canvas.height) {
            ctx.beginPath();
            ctx.moveTo(CENTER_X - 5, py);
            ctx.lineTo(CENTER_X + 5, py);
            ctx.stroke();
            ctx.fillText(d + 'mm', CENTER_X + 10, py - 5);
          }
        }
        ctx.restore();

        if (points.length === 0) {
          ctx.fillStyle = '#888';
          ctx.font = '16px sans-serif';
          ctx.textAlign = 'center';
          ctx.textBaseline = 'middle';
          ctx.fillText('In attesa dei dati...', CENTER_X, CENTER_Y);
          return;
        }

        ctx.save();
        ctx.fillStyle = '#e74c3c';
        ctx.shadowColor = 'rgba(0,0,0,0.2)';
        ctx.shadowBlur = 4;
        for (let p of points) {
          const px = CENTER_X + p.x * scale;
          const py = CENTER_Y - p.y * scale;
          if (px >= 0 && px <= canvas.width && py >= 0 && py <= canvas.height) {
            ctx.beginPath();
            ctx.arc(px, py, 3, 0, 2 * Math.PI);
            ctx.fill();
          }
        }
        ctx.restore();

        scaleLabel.textContent = scale.toFixed(2);
        statusText.textContent = `Punti: ${points.length} (aggiornato)`;
      }

      async function fetchPoints() {
        try {
          const response = await fetch('/api/points');
          if (!response.ok) throw new Error('HTTP error ' + response.status);
          const data = await response.json();
          if (Array.isArray(data)) {
            const newPoints = data.filter(p => typeof p.x === 'number' && typeof p.y === 'number');
            for (let p of newPoints) points.push(p);
            draw();
            statusText.textContent = `Punti: ${points.length} (ultimo aggiornamento)`;
          } else {
            console.warn('Formato dati non valido:', data);
          }
        } catch (err) {
          statusText.textContent = 'Errore nel recupero dati';
          console.error('Fetch error:', err);
        }
      }

      document.getElementById('resetBtn').addEventListener('click', async function() {
      try {
        const response = await fetch('/reset', { method: 'POST' });
        if (response.ok) {
          points = [];
          draw();
          statusText.textContent = '';
        } else {
          console.warn('Reset fallito');
        }
      } catch (err) {
        console.error('Errore reset:', err);
      }});

      document.getElementById('stopBtn').addEventListener('click', async function() {
      try {
        const response = await fetch('/stopCurrent', { method: 'POST' });
        if (response.ok) {
          statusText.textContent = 'Scansione stoppata';
        } else {
          console.warn('Stop fallito');
        }
      } catch (err) {
        console.error('Errore reset:', err);
      }});

      document.getElementById('restartBtn').addEventListener('click', async function() {
      try {
        const response = await fetch('/restartCurrent', { method: 'POST' });
        if (response.ok) {
          statusText.textContent = 'Scansione ripresa';
        } else {
          console.warn('Restart fallito');
        }
      } catch (err) {
        console.error('Errore restart:', err);
      }});

      document.getElementById('eseguiMedia').addEventListener('click', async function() {
      try {
        const response = await fetch('/mediaPunti', { method: 'POST' });
        if (response.ok) {
          await fetchStatus();
        } else {
          console.warn('Cambio Media fallito');
        }
      } catch (err) {
        console.error('Errore Media:', err);
      }});

      document.getElementById('scanningMode').addEventListener('click', async function() {
      try {
        const response = await fetch('/cambioModalita', { method: 'POST' });
        if (response.ok) {
          await fetchStatus();
        } else {
          console.warn('Cambio Modalità fallito');
        }
      } catch (err) {
        console.error('Errore Modalità:', err);
      }});

      document.getElementById('scaleInput').addEventListener('input', function() {
        const val = parseFloat(this.value);
        if (isNaN(val) || val < 0 || val > 2) {
          scale = 1;
          draw();
        }else{
          scale = val;
          draw();
        }
      });

      async function fetchStatus() {
        try {
          const response = await fetch('/api/status');
          if (!response.ok) throw new Error('Status error');
          const data = await response.json();
          mediaStatus.textContent = data.eseguiMedia ? 'Sì' : 'No';
          longRangeStatus.textContent = data.longRange ? 'Long Range (fino a 2 metri)' : 'High Accuracy';
        } catch (err) {
          console.error('Status fetch error:', err);
          mediaStatus.textContent = '?';
          longRangeStatus.textContent = '?';
        }
      }

      
      fetchPoints();
      fetchStatus();
      setInterval(fetchPoints, 3000);

      draw();
    })();

    
  </script>
</body>
</html>
)rawliteral";


void web_setup() {
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnesso!");
  Serial.print("IP address: ");


  //Serial.println(WiFi.localIP());
  IpAddress = WiFi.localIP().toString();

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", index_html);
  });

  server.on("/api/points", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();

    std::vector<Punto> copia;
    {
        std::lock_guard<std::mutex> lock(puntiMutex);
        copia = std::move(punti);
    }


    for (const auto& p : copia) {
      JsonObject obj = arr.createNestedObject();
      obj["x"] = p.x;
      obj["y"] = p.y;
    }

    AsyncResponseStream *response = request->beginResponseStream("application/json");
    serializeJson(doc, *response);
    request->send(response);
  });

  server.on("/reset", HTTP_POST, [](AsyncWebServerRequest *request){
    {
      std::lock_guard<std::mutex> lock(puntiMutex);
      punti.clear();
    }
    
    set_angle(0.0);

    isScanning = false;

    delay(1000);
    
    request->send(200, "text/plain", "Reset effettuato");
  });

  server.on("/stopCurrent", HTTP_POST, [](AsyncWebServerRequest *request){
    
    isScanning = false;

    delay(1000);
    
    request->send(200, "text/plain", "Scansione stoppata");
  });

  server.on("/restartCurrent", HTTP_POST, [](AsyncWebServerRequest *request){
    
    isScanning = true;

    delay(1000);
    
    request->send(200, "text/plain", "Scansione avviata");
  });

  server.on("/mediaPunti", HTTP_POST, [](AsyncWebServerRequest *request){
    
    eseguiMedia = !eseguiMedia;

    delay(1000);
    
    request->send(200, "text/plain", "Esegui Media cambiato");
  });

  server.on("/cambioModalita", HTTP_POST, [](AsyncWebServerRequest *request){
    
    longRange = !longRange;

    changeScanningMode();

    delay(1000);
    
    request->send(200, "text/plain", "Modalità scansione cambiata");
  });

  server.on("/api/status", HTTP_GET, [](AsyncWebServerRequest *request){
    JsonDocument doc;
    doc["eseguiMedia"] = eseguiMedia;
    doc["longRange"] = longRange;
    String response;
    serializeJson(doc, response);
    request->send(200, "application/json", response);
  });

  server.begin();
}
