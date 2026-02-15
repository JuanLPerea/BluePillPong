#include <SPI.h>
#include <EEPROM.h>

// --- PINES ---
#define TFT_CS PA4
#define TFT_RST PA2 
#define TFT_DC PA3
#define POT1 PA0  
#define POT2 PA1  
#define BTN_START PA8  
#define BUZZER PB0  

#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define YELLOW  0xFFE0
#define GREEN   0x07E0

const int WIDTH = 160, HEIGHT = 128, INTERVALO_FRAME = 15, V_INI = 10;

// --- MELODÍAS ---
#define NOTE_C5 523
#define NOTE_G4 392
#define NOTE_GS4 415
#define NOTE_F4 349
#define NOTE_C6 1047

int melTitulo[] = { NOTE_G4, NOTE_C5, NOTE_G4, NOTE_C5, NOTE_G4, NOTE_C5, NOTE_G4, 0, NOTE_GS4, NOTE_G4, NOTE_F4, NOTE_G4, 0 };
int durTitulo[] = { 150, 150, 150, 150, 150, 150, 150, 50, 150, 150, 150, 300, 100 };

// --- VARIABLES DE JUEGO ---
unsigned long tMusica = 0, tiempoPrevio = 0;
int notaActual = 0;
bool musicaSonada = false;
int bX = 800, bY = 640, vX = V_INI, vY = 0;
int p1Y = 50, p2Y = 50, oldP1Y = 50, oldP2Y = 50, oldBX = 80, oldBY = 64;
const int PALA_H = 26; 
int score1 = 0, score2 = 0, highScore = 0;
bool modoSolo = true;
enum Estado { TITULO, JUGANDO, PAUSA_GOL, GAME_OVER } estadoActual = TITULO;

// --- FUNCIONES GRÁFICAS (Mantenemos las tuyas) ---
void command(uint8_t c) { digitalWrite(TFT_DC, LOW); digitalWrite(TFT_CS, LOW); SPI.transfer(c); digitalWrite(TFT_CS, HIGH); }
void data(uint8_t d) { digitalWrite(TFT_DC, HIGH); digitalWrite(TFT_CS, LOW); SPI.transfer(d); digitalWrite(TFT_CS, HIGH); }
void setAddrWindow(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
  command(0x2A); data(0); data(x0); data(0); data(x1);
  command(0x2B); data(0); data(y0); data(0); data(y1);
  command(0x2C);
}
void fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
  if (x >= WIDTH || y >= HEIGHT) return;
  setAddrWindow(x, y, x + w - 1, y + h - 1);
  digitalWrite(TFT_DC, HIGH); digitalWrite(TFT_CS, LOW);
  for (uint32_t i = 0; i < (uint32_t)w * h; i++) { SPI.transfer(color >> 8); SPI.transfer(color & 0xFF); }
  digitalWrite(TFT_CS, HIGH);
}

// --- FUENTES ABECEDARIO COMPLETO (A-Z) ---
const uint8_t font[] = {
  0x7C, 0x12, 0x11, 0x12, 0x7C, // A
  0x7F, 0x49, 0x49, 0x49, 0x36, // B
  0x3E, 0x41, 0x41, 0x41, 0x22, // C
  0x7F, 0x41, 0x41, 0x22, 0x1C, // D
  0x7F, 0x49, 0x49, 0x49, 0x41, // E
  0x7F, 0x09, 0x09, 0x09, 0x01, // F
  0x3E, 0x41, 0x49, 0x49, 0x7A, // G
  0x7F, 0x08, 0x08, 0x08, 0x7F, // H
  0x00, 0x41, 0x7F, 0x41, 0x00, // I
  0x20, 0x40, 0x41, 0x3F, 0x01, // J
  0x7F, 0x08, 0x14, 0x22, 0x41, // K
  0x7F, 0x40, 0x40, 0x40, 0x40, // L
  0x7F, 0x02, 0x0C, 0x02, 0x7F, // M
  0x7F, 0x04, 0x08, 0x10, 0x7F, // N
  0x3E, 0x41, 0x41, 0x41, 0x3E, // O
  0x7F, 0x09, 0x09, 0x09, 0x06, // P
  0x3E, 0x41, 0x51, 0x21, 0x5E, // Q
  0x7F, 0x09, 0x19, 0x29, 0x46, // R
  0x46, 0x49, 0x49, 0x49, 0x31, // S
  0x01, 0x01, 0x7F, 0x01, 0x01, // T
  0x3F, 0x40, 0x40, 0x40, 0x3F, // U
  0x1F, 0x20, 0x40, 0x20, 0x1F, // V
  0x3F, 0x40, 0x38, 0x40, 0x3F, // W
  0x63, 0x14, 0x08, 0x14, 0x63, // X
  0x07, 0x08, 0x70, 0x08, 0x07, // Y
  0x61, 0x51, 0x49, 0x45, 0x43  // Z
};

void drawChar(int x, int y, char c, int sz, uint16_t col) {
  int idx = -1; const char l[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  for(int i=0; i<26; i++) if(l[i]==c) idx = i*5;
  if(idx < 0) return;
  for(int i=0; i<5; i++) for(int j=0; j<7; j++) if(font[idx+i] & (1<<j)) fillRect(x+i*sz, y+j*sz, sz, sz, col);
}
void drawNum(int x, int y, int n, uint16_t col) {
  static const uint8_t nums[10][5] = {{0x3E,0x41,0x41,0x41,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},{0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E}};
  for(int i=0; i<5; i++) for(int j=0; j<7; j++) if(nums[n][i] & (1<<j)) fillRect(x+i*2, y+j*2, 2, 2, col);
}
void drawScore(int x, int y, int s, uint16_t col) {
  if (s == 0) { drawNum(x, y, 0, col); return; }
  int d = 0, temp = s, digits[5];
  while(temp > 0) { digits[d++] = temp % 10; temp /= 10; }
  for(int i=0; i<d; i++) drawNum(x - (i*12), y, digits[i], col);
}

void beep(int freq, int dur) {
  if (freq <= 0) { delay(dur); return; }
  long dV = 500000 / freq;
  for (long i = 0; i < (long)freq * dur / 1000; i++) {
    digitalWrite(BUZZER, HIGH); delayMicroseconds(dV);
    digitalWrite(BUZZER, LOW);  delayMicroseconds(dV);
  }
}

void setup() {
  pinMode(TFT_CS, OUTPUT); pinMode(TFT_RST, OUTPUT); pinMode(TFT_DC, OUTPUT); pinMode(BUZZER, OUTPUT);
  pinMode(BTN_START, INPUT_PULLUP);
  SPI.begin();
  if (digitalRead(BTN_START) == LOW) { EEPROM.write(0, 0); beep(400, 500); }
  digitalWrite(TFT_RST, 0); delay(50); digitalWrite(TFT_RST, 1);
  command(0x01); delay(120); command(0x11); delay(120);
  command(0x3A); data(0x05); command(0x36); data(0xA0); command(0x29);
  highScore = EEPROM.read(0); if (highScore == 255) highScore = 0;
  fillRect(0, 0, WIDTH, HEIGHT, BLACK);
}

void loop() {
  unsigned long tActual = millis();
  bool btn = !digitalRead(BTN_START);

  switch (estadoActual) {
    case TITULO:
      if (!musicaSonada && (tActual - tMusica > (unsigned long)durTitulo[notaActual])) {
        tMusica = tActual;
        if (melTitulo[notaActual] > 0) beep(melTitulo[notaActual], durTitulo[notaActual]/1.1);
        notaActual++; if (notaActual >= 13) musicaSonada = true;
      }
      {
        bool sAnt = modoSolo; modoSolo = (analogRead(POT1) < 512);
        if (modoSolo != sAnt) { fillRect(24, 77, 48, 47, BLACK); fillRect(94, 77, 48, 47, BLACK); }
        drawChar(20, 25, 'P', 4, WHITE); drawChar(52, 25, 'O', 4, WHITE); drawChar(84, 25, 'N', 4, WHITE); drawChar(116, 25, 'G', 4, WHITE);
        drawChar(45, 62, 'H', 2, YELLOW); drawChar(57, 62, 'I', 2, YELLOW); drawScore(110, 62, highScore, YELLOW);
        drawNum(35, 90, 1, WHITE); drawChar(50, 90, 'P', 2, WHITE);
        drawNum(105, 90, 2, WHITE); drawChar(120, 90, 'P', 2, WHITE);
        if (modoSolo) { fillRect(24, 77, 46, 4, RED); fillRect(24, 77+41, 46, 4, RED); fillRect(24, 77, 4, 45, RED); fillRect(24+42, 77, 4, 45, RED); }
        else { fillRect(94, 77, 46, 4, RED); fillRect(94, 77+41, 46, 4, RED); fillRect(94, 77, 4, 45, RED); fillRect(94+42, 77, 4, 45, RED); }
        if (btn) { fillRect(0, 0, WIDTH, HEIGHT, BLACK); score1 = 0; score2 = 0; bX = 800; bY = 640; vX = V_INI; vY = 0; estadoActual = JUGANDO; delay(300); }
      }
      break;

   case JUGANDO:
      if (tActual - tiempoPrevio >= INTERVALO_FRAME) {
        tiempoPrevio = tActual;
        
        // Borrar bola anterior
        fillRect(oldBX/10, oldBY/10, 4, 4, BLACK);

        // Movimiento palas
        p1Y = (analogRead(POT1) * (HEIGHT - PALA_H)) / 1024;
// --- LÓGICA DE LA IA CON "CEGUERA" EVOLUTIVA ---
        if (!modoSolo) {
          p2Y = (analogRead(POT2) * (HEIGHT - PALA_H)) / 1024;
        } else {
          // Calculamos cuánto "ve" la IA. 
          // Empieza en 850 (mitad pantalla) y baja según tus puntos (score1).
          // Cada punto tuyo reduce su ceguera en 60 unidades.
          int umbralVision = 850 - (score1 * 30); 
          if (umbralVision < 100) umbralVision = 100; // Límite de visión máxima

          int velIA = 1 + (score1 / 10); // La IA también se vuelve un poco más rápida

          // La IA solo mueve su pala si la bola está en su campo de visión
          // Y además, solo si la bola se dirige hacia ella (vX > 0)
          if (vX > 0 && bX > umbralVision) { 
            if (bY/10 > p2Y + 13) p2Y += velIA; 
            else if (bY/10 < p2Y + 13) p2Y -= velIA; 
          }
          
          p2Y = constrain(p2Y, 0, HEIGHT - PALA_H);
        }

        // Actualizar posición
        bX += vX; bY += vY;

        // --- CORRECCIÓN DE REBOTES BORDES (FORZANDO POSICIÓN) ---
        if (bY <= 0) { 
          bY = 1;         // Empujamos la bola hacia abajo
          vY = abs(vY);   // Aseguramos que baje
          beep(800, 10); 
        } 
        else if (bY >= 1240) { 
          bY = 1239;      // Empujamos la bola hacia arriba
          vY = -abs(vY);  // Aseguramos que suba
          beep(800, 10); 
        }

        // --- CORRECCIÓN DE REBOTES PALAS (AÑADIDO bX FORZADO) ---
        // Rebote Jugador 1
        if (vX < 0 && bX <= 90 && bY/10+4 >= p1Y && bY/10 <= p1Y+PALA_H) { 
          bX = 91; 
          vX = abs(vX) + 1; 
  
          vY = ((bY/10) - (p1Y + 13)) * 2; 
          vY = constrain(vY, -35, 35); // <--- LIMITADOR: No más de 3.5 píxeles/frame en vertical
  
          beep(1000, 15); 
        }

        // Rebote Jugador 2 (Igual para la IA o el P2)
        if (vX > 0 && bX >= 1470 && bY/10+4 >= p2Y && bY/10 <= p2Y+PALA_H) { 
          bX = 1469; 
          vX = -(abs(vX) + 1); 
  
          vY = ((bY/10) - (p2Y + 13)) * 2; 
          vY = constrain(vY, -35, 35); // <--- LIMITADOR
  
          beep(1000, 15); 
        }

        // Dibujar palas
        if (p1Y != oldP1Y) { fillRect(5, oldP1Y, 4, PALA_H, BLACK); fillRect(5, p1Y, 4, PALA_H, WHITE); oldP1Y = p1Y; }
        if (p2Y != oldP2Y) { fillRect(WIDTH-9, oldP2Y, 4, PALA_H, BLACK); fillRect(WIDTH-9, p2Y, 4, PALA_H, WHITE); oldP2Y = p2Y; }

        // Dibujar bola y elementos fijos
        fillRect(bX/10, bY/10, 4, 4, WHITE); 
        oldBX = bX; oldBY = bY;
        
        for(int i=0; i<HEIGHT; i+=16) fillRect(79, i, 2, 8, WHITE);
        drawScore(50, 5, score1, WHITE); drawScore(112, 5, score2, WHITE);

        // Lógica de Goles
        if (bX < -50 || bX > 1650) {
          beep(200, 100); 
          if (bX < 0) score2++; else score1++;
          
          if ((modoSolo && (score2 >= 10)) || (!modoSolo && (score2 >= 10 || score1 >= 10))) { 
            musicaSonada = false;
            estadoActual = GAME_OVER; 
          } else { 
            estadoActual = PAUSA_GOL; 
          }
        }
      }
      break;

    case PAUSA_GOL:
      drawChar(45, 40, 'S', 2, GREEN); drawChar(60, 40, 'E', 2, GREEN); drawChar(75, 40, 'R', 2, GREEN); drawChar(90, 40, 'V', 2, GREEN); drawChar(105, 40, 'E', 2, GREEN);
      if (btn) { fillRect(0, 0, WIDTH, HEIGHT, BLACK); bX = 800; bY = 640; vX = (vX > 0) ? -V_INI : V_INI; vY = 0; oldP1Y = -1; oldP2Y = -1; estadoActual = JUGANDO; delay(300); }
      break;

    case GAME_OVER:
      drawChar(35, 30, 'G', 3, WHITE); drawChar(60, 30, 'A', 3, WHITE); drawChar(85, 30, 'M', 3, WHITE); drawChar(110, 30, 'E', 3, WHITE);
      drawChar(35, 60, 'O', 3, WHITE); drawChar(60, 60, 'V', 3, WHITE); drawChar(85, 60, 'E', 3, WHITE); drawChar(110, 60, 'R', 3, WHITE);
      
      if (modoSolo) {
        if (score1 > highScore) {
          highScore = score1; EEPROM.write(0, highScore);
          drawChar(10, 100, 'N', 2, WHITE); drawChar(25, 100, 'E', 2, WHITE); drawChar(40, 100, 'W', 2, WHITE);
          drawChar(70, 100, 'R', 2, WHITE); drawChar(85, 100, 'E', 2, WHITE); drawChar(100, 100, 'C', 2, WHITE); drawChar(115, 100, 'O', 2, WHITE); drawChar(130, 100, 'R', 2, WHITE); drawChar(145, 100, 'D', 2, WHITE);
        }
      } else {
        if (score1 >= 10) { drawChar(40, 100, 'P', 2, WHITE); drawNum(55, 100, 1, WHITE); }
        else { drawChar(40, 100, 'P', 2, WHITE); drawNum(55, 100, 2, WHITE); }
        drawChar(75, 100, 'W', 2, WHITE); drawChar(90, 100, 'I', 2, WHITE); drawChar(105, 100, 'N', 2, WHITE); drawChar(120, 100, 'S', 2, WHITE);
      }
      
      // Melodía de final
      if (!musicaSonada) {beep(NOTE_G4, 200); beep(NOTE_C5, 200); beep(NOTE_GS4, 200); beep(NOTE_G4, 400);}
      notaActual = 0; musicaSonada = true;
      if (btn) {
       estadoActual = TITULO; 
       musicaSonada = false;
      fillRect(0, 0, WIDTH, HEIGHT, BLACK);
      delay(300);
      }
      break;
  }
}