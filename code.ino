#include <WiFi.h>
#include <WebServer.h>

const char* AP_SSID = "lane-dodge";
const char* AP_PASS = "12345678";

int PIN_LEFT  = 4;
int PIN_RIGHT = 5;

unsigned int DEBOUNCE_MS = 100;

unsigned int lastLeftMs  = 0;
unsigned int lastRightMs = 0;

int prevLeftState  = HIGH;
int prevRightState = HIGH;

volatile char pendingInput = 0; // 'L', 'R', or 0

WebServer server(80);

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="en"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1.0"><title>Lane Dodge</title><style>body{margin:0;background:#111;color:#eee;font-family:monospace;display:flex;flex-direction:column;align-items:center;justify-content:center;height:100vh;user-select:none}canvas{background:#222;border:3px solid #555;max-height:82vh;width:auto}.controls{margin-top:14px;display:flex;gap:20px}button{font-family:monospace;font-size:18px;padding:12px 32px;background:#333;color:#fff;border:1px solid #666;cursor:pointer}button:active{background:#555}</style></head><body><canvas id="game" width="360" height="600"></canvas><div class="controls"><button id="btnLeft">&lt; LEFT</button><button id="btnRight">RIGHT &gt;</button></div><script>const canvas=document.getElementById('game'),ctx=canvas.getContext('2d'),W=canvas.width,H=canvas.height,LANES=3,LANE_W=W/LANES,CAR_W=64,CAR_H=96,PLAYER_Y=H-CAR_H-24,BASE_SPEED=2.8,MAX_SPEED=7.5,SPEED_STEP=0.08,MIN_GAP=CAR_H*2.1;let playerLane=1,enemies=[],score=0,speed=BASE_SPEED,gameOver=false;function moveLeft(){if(gameOver){reset();return}if(playerLane>0)playerLane--}function moveRight(){if(gameOver){reset();return}if(playerLane<LANES-1)playerLane++}window.addEventListener('keydown',e=>{if(e.key==='ArrowLeft'||e.key==='a'||e.key==='A')moveLeft();if(e.key==='ArrowRight'||e.key==='d'||e.key==='D')moveRight();if(e.key===' '&&gameOver)reset()});document.getElementById('btnLeft').addEventListener('pointerdown',moveLeft);document.getElementById('btnRight').addEventListener('pointerdown',moveRight);setInterval(async()=>{try{const r=await fetch('/input',{cache:'no-store'});const t=(await r.text()).trim();if(t==='L')moveLeft();if(t==='R')moveRight()}catch{}},40);function reset(){playerLane=1;enemies=[];score=0;speed=BASE_SPEED;gameOver=false}function laneX(l){return l*LANE_W+(LANE_W-CAR_W)/2}function maybeSpawnEnemy(){const last=enemies[enemies.length-1];if(!last||last.y>MIN_GAP){enemies.push({lane:Math.floor(Math.random()*LANES),y:-CAR_H})}}function update(){if(gameOver)return;maybeSpawnEnemy();for(let i=enemies.length-1;i>=0;i--){const e=enemies[i];e.y+=speed;if(e.lane===playerLane&&e.y+CAR_H>PLAYER_Y&&e.y<PLAYER_Y+CAR_H)gameOver=true;if(e.y>H){enemies.splice(i,1);score++;speed=Math.min(MAX_SPEED,speed+SPEED_STEP)}}}function draw(){ctx.fillStyle='#222';ctx.fillRect(0,0,W,H);ctx.fillStyle='#444';for(let i=1;i<LANES;i++)ctx.fillRect(i*LANE_W-2,0,4,H);ctx.fillStyle='#e53935';for(const e of enemies)ctx.fillRect(laneX(e.lane),Math.floor(e.y),CAR_W,CAR_H);ctx.fillStyle='#4caf50';ctx.fillRect(laneX(playerLane),PLAYER_Y,CAR_W,CAR_H);ctx.fillStyle='#fff';ctx.font='22px monospace';ctx.fillText('S:'+score,12,30);ctx.fillText('V:'+speed.toFixed(1),W-88,30);if(gameOver){ctx.fillStyle='rgba(0,0,0,0.75)';ctx.fillRect(0,H/2-54,W,108);ctx.fillStyle='#fff';ctx.textAlign='center';ctx.font='32px monospace';ctx.fillText('CRASH',W/2,H/2-8);ctx.font='20px monospace';ctx.fillText('Press L / R to restart',W/2,H/2+28);ctx.textAlign='left'}}function loop(){update();draw();requestAnimationFrame(loop)}loop()</script></body></html>)rawliteral";

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LEFT, INPUT_PULLUP);
  pinMode(PIN_RIGHT, INPUT_PULLUP);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("AP IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", INDEX_HTML);
  });

  server.on("/input", HTTP_GET, []() {
    char cmd = pendingInput;
    pendingInput = 0;
    if (cmd == 'L') server.send(200, "text/plain", "L");
    else if (cmd == 'R') server.send(200, "text/plain", "R");
    else server.send(200, "text/plain", "");
  });

  server.begin();
}

void loop() {
  server.handleClient();

  unsigned int now = millis();

  int leftState = digitalRead(PIN_LEFT);
  if (prevLeftState == HIGH && leftState == LOW && (now - lastLeftMs) > DEBOUNCE_MS) {
    lastLeftMs = now;
    pendingInput = 'L';
  }
  prevLeftState = leftState;

  int rightState = digitalRead(PIN_RIGHT);
  if (prevRightState == HIGH && rightState == LOW && (now - lastRightMs) > DEBOUNCE_MS) {
    lastRightMs = now;
    pendingInput = 'R';
  }
  prevRightState = rightState;
}
