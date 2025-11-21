#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define I2C_SDA 8
#define I2C_SCL 9
#define BTN_LEFT 3   // GPIO tombol kiri
#define BTN_RIGHT 4  // GPIO tombol kanan

// Bola
int ballX = 64;
int ballY = 30;
float ballDX = 1;   // gunakan float agar lebih halus
float ballDY = 1;

// Paddle
int paddleX = 50;
int paddleW = 30;
int paddleY = SCREEN_HEIGHT - 5;

// Brick
const int brickRows = 2;
const int brickCols = 8;
int brickW = 14;
int brickH = 6;
bool bricks[brickRows][brickCols];

// Skor
int score = 0;

bool gameOver = false;

void setup() {
  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for(;;); // berhenti jika OLED gagal
  }
  resetGame();
}

void resetGame() {
  ballX = 64; ballY = 30;
  ballDX = 1; ballDY = 1;
  paddleX = 50;
  score = 0;
  gameOver = false;

  // Inisialisasi brick
  for(int r=0; r<brickRows; r++) {
    for(int c=0; c<brickCols; c++) {
      bricks[r][c] = true;
    }
  }
}

void loop() {
  if(gameOver) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    // Teks Game Over di tengah
    display.setTextSize(1);
    display.setCursor((SCREEN_WIDTH-12*5)/2, SCREEN_HEIGHT/2 - 15);
    display.print("GAME OVER");

    // Teks restart lebih kecil
    display.setTextSize(0.5);
    display.setCursor((SCREEN_WIDTH-65)/2, SCREEN_HEIGHT/2 + 10);
    display.print("Mulai Lagi");
    display.display();

    // Restart jika tombol ditekan
    if(digitalRead(BTN_LEFT) == LOW || digitalRead(BTN_RIGHT) == LOW) {
      resetGame();
    }
    delay(100);
    return;
  }

  // Gerak bola
  ballX += ballDX;
  ballY += ballDY;

  // Pantulan batas atas
  if(ballY <= 0) ballDY = fabs(ballDY);

  // Pantulan batas kiri/kanan
  if(ballX <= 0 || ballX >= SCREEN_WIDTH) ballDX = -ballDX;

  // Kontrol paddle
  if(digitalRead(BTN_LEFT) == LOW) paddleX -= 2;
  if(digitalRead(BTN_RIGHT) == LOW) paddleX += 2;

  // Batas paddle
  if(paddleX < 0) paddleX = 0;
  if(paddleX + paddleW > SCREEN_WIDTH) paddleX = SCREEN_WIDTH - paddleW;

  // Cek tabrakan bola dengan paddle (fisika sederhana)
  if(ballY >= paddleY-2 && ballX >= paddleX && ballX <= paddleX + paddleW) {
    ballDY = -fabs(ballDY); // memantul ke atas
    // arah horizontal tergantung posisi benturan
    float hitPos = (ballX - paddleX) - paddleW/2;
    ballDX = hitPos * 0.1; // semakin ke pinggir, semakin miring
  }

  // Cek tabrakan bola dengan brick
  for(int r=0; r<brickRows; r++) {
    for(int c=0; c<brickCols; c++) {
      if(bricks[r][c]) {
        int bx = c*brickW;
        int by = r*brickH;
        if(ballX >= bx && ballX <= bx+brickW && ballY >= by && ballY <= by+brickH) {
          bricks[r][c] = false;
          ballDY = -ballDY; // pantul
          score += 5;       // skor hanya dari brick
        }
      }
    }
  }

  // Cek jatuh ke bawah → Game Over
  if(ballY >= SCREEN_HEIGHT) {
    gameOver = true;
  }

  // Gambar ke OLED
  display.clearDisplay();

  // Bola
  display.fillCircle(ballX, ballY, 2, SSD1306_WHITE);

  // Paddle
  display.fillRect(paddleX, paddleY, paddleW, 2, SSD1306_WHITE);

  // Brick
  for(int r=0; r<brickRows; r++) {
    for(int c=0; c<brickCols; c++) {
      if(bricks[r][c]) {
        int bx = c*brickW;
        int by = r*brickH;
        display.fillRect(bx, by, brickW-2, brickH-2, SSD1306_WHITE);
      }
    }
  }

  // Skor kecil di sudut kiri atas
  display.setTextSize(1);
  display.setCursor(115,0);
  // display.print("");
  display.print(score);

  display.display();
  delay(30);
}