/*
  Project: ESP32 Multi-Game Console
  Games Included:
  - Dino Game
  - White Block Game
  - Snake Game
  - Ping-Pong Game

  Created by: ProtoSam IoT
  GitHub: https://github.com/ProtoSamIoT
  YouTube: https://www.youtube.com/@protosamiot

  Mini gaming console using ESP32, Joystick module, and OLED display.
  Star ⭐ the repo and subscribe for more ESP32 & IoT projects.
*/
#include <Arduino.h>
#include <U8g2lib.h>

/* ---------- OLED ---------- */
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);

/* ---------- JOYSTICK ---------- */
#define JOY_X 34
#define JOY_Y 35
#define JOY_SW 32

/* ---------- BUZZER ---------- */
#define BUZZER 25

/* ---------- STATES ---------- */
#define STATE_WELCOME 0
#define STATE_AUTHOR  1
#define STATE_MENU    2
#define STATE_GAME_DINO 3
#define STATE_GAME_BLOCKS 4
#define STATE_GAME_PONG 5
#define STATE_GAME_SNAKE 6

int state = STATE_WELCOME;

/* ---------- MENU ---------- */
const char* menuItems[4] = {"Dino Game", "Avoid Blocks", "Ping Pong", "Snake"};
int menuIndex = 0;

/* ---------- COMMON VARS ---------- */
bool btnPressed = false;
unsigned long lastMillis = 0;

/* ---------- --- DINO GAME VARIABLES --- */
int dinoY = 0;
int jumping = 0;
int cloudX = 128;
int obstacles[2] = {1, 4};
int obstX[2] = {128, 200};
bool scored[2] = {false, false};
int dinoScore = 0;
int jumpSpeed = 4;
int speed = 3;

/* ---------- --- AVOID BLOCKS VARIABLES --- */
struct ObstacleB { int x, y; };
#define MAX_OBS 3
ObstacleB obstaclesB[MAX_OBS];
int playerX = 60;
int playerWidth = 10;
int playerHeight = 6;
int moveSpeed = 3;
int blockScore = 0;

/* ---------- --- PONG VARIABLES --- */
int paddleY = 24;
int paddleHeight = 16;
int ballX = 64;
int ballY = 32;
int ballDirX = 1;
int ballDirY = 1;
int ballSpeed = 2;
int pongScore = 0;
bool pongGameOver = false;

/* ---------- --- SNAKE VARIABLES --- */
#define MAX_LEN 64
struct Point { int x, y; };
Point snake[MAX_LEN];
int snakeLen = 3;
int dirX = 1, dirY = 0;
Point apple;
unsigned long lastMove;
int moveDelay = 200;
int snakeScore = 0;

/* ---------- BITMAPS FOR DINO & OBSTACLES ---------- */
static const unsigned char dinoJump[] PROGMEM = {
  0x00,0xFC,0x07,0x00,0xFE,0x07,0x00,0xEE,0x0F,0x00,0xFE,0x0F,
  0x00,0xFE,0x0F,0x00,0xFE,0x0F,0x00,0xFE,0x07,0x06,0xFF,0x03,
  0xC3,0xFF,0x00,0xE7,0xFF,0x00,0xFF,0xFF,0x00,0xFF,0xFF,0x00,
  0xFF,0x3F,0x00,0xFE,0x3F,0x00,0xFC,0x1F,0x00,0xF8,0x1F,0x00,
  0xF0,0x1F,0x00,0xF0,0x0E,0x00,0x60,0x0E,0x00,0xE0,0x0E,0x00,
  0xE0,0x1E,0x00,
};
static const unsigned char dinoRight[] PROGMEM = {
  0x00,0xFC,0x07,0x00,0xEE,0x07,0x00,0xE6,0x0F,0x00,0xFE,0x0F,
  0x00,0xFE,0x0F,0x00,0xFE,0x0F,0x00,0x7C,0x00,0x06,0xFF,0x03,
  0xC3,0xFF,0x00,0xE7,0xFF,0x00,0xFF,0xFF,0x00,0xFF,0xFF,0x00,
  0xFF,0x3F,0x00,0xFE,0x3F,0x00,0xFC,0x1F,0x00,0xF8,0x1F,0x00,
  0xF0,0x1F,0x00,0xF0,0x0F,0x00,0xE0,0x0E,0x00,0x00,0x0E,0x00,
  0x00,0x1E,0x00,
};
static const unsigned char dinoBlah[] PROGMEM = {
  0x00,0xFC,0x07,0x00,0xFE,0x07,0x00,0xC6,0x0F,0x00,0xC6,0x0F,
  0x00,0xCE,0x0F,0x00,0xFE,0x0F,0x06,0xFF,0x03,
  0x87,0x7F,0x00,0xE7,0xFF,0x00,0xFF,0xFF,0x00,0xFF,0xFF,0x00,
  0xFF,0x3F,0x00,0xFE,0x3F,0x00,0xFC,0x1F,0x00,0xF8,0x1F,0x00,
  0xF0,0x1F,0x00,0xF0,0x0E,0x00,0x60,0x0E,0x00,0x60,0x0E,0x00,
  0xE0,0x1E,0x00,
};
static const unsigned char cloud[] PROGMEM = {
  0x00,0x00,0xC0,0x00,0x00,0x00,0x00,0xBE,0x03,0x00,0x00,0x00,
  0x03,0x06,0x00,0x00,0x80,0x01,0x04,0x00,0x00,0x40,0x00,0x1C,
  0x00,0x00,0x40,0x00,0xE4,0x03,0x00,0x18,0x00,0x00,0x02,0xE0,
  0x0F,0x00,0x00,0x0E,0x30,0x00,0x00,0x00,0x10,0x10,0x00,0x00,
  0x00,0x20,0x12,0x00,0x00,0x00,0x40,0x03,0xFF,0xFF,0xFF,0x7F,
};
static const unsigned char oneCactus[] PROGMEM = {
  0x30,0x00,0x78,0x00,0x78,0x00,0x78,0x00,0x78,0x01,0xFB,0x03,
  0xFF,0x03,0xFF,0x03,0xFF,0x03,0xFF,0x03,0xFF,0x03,0xFF,0x01,
  0xFE,0x00,0x78,0x00,0x78,0x00,0x78,0x00,0x78,0x00,0x78,0x00,
  0x78,0x00,0x00,0x00,
};

/* ---------- SETUP ---------- */
void setup() {
  pinMode(JOY_SW, INPUT_PULLUP);
  pinMode(BUZZER, OUTPUT);

  oled.begin();
  oled.setFont(u8g2_font_6x10_tf);

  randomSeed(analogRead(0));
  lastMillis = millis();
}

/* ---------- LOOP ---------- */
void loop() {
  unsigned long now = millis();
  int joyX = analogRead(JOY_X);
  int joyY = analogRead(JOY_Y);
  bool btn = digitalRead(JOY_SW) == LOW;

  /* --- STATE MACHINE --- */
  switch(state) {
    case STATE_WELCOME:
      oled.clearBuffer();
      oled.drawStr(10, 30, "WELCOME!");
      oled.sendBuffer();
      if (now - lastMillis > 2000) {
        lastMillis = now;
        state = STATE_AUTHOR;
      }
      break;

    case STATE_AUTHOR:
      oled.clearBuffer();
      oled.drawStr(5, 30, "By Protosamiot");
      oled.sendBuffer();
      if (now - lastMillis > 2000) {
        lastMillis = now;
        state = STATE_MENU;
      }
      break;

    case STATE_MENU:
      drawMenu(joyY, btn);
      break;

    case STATE_GAME_DINO: playDino(joyY, btn); break;
    case STATE_GAME_BLOCKS: playBlocks(joyX, btn); break;
    case STATE_GAME_PONG: playPong(joyY, btn); break;
    case STATE_GAME_SNAKE: playSnake(joyX, joyY, btn); break;
  }

  delay(30);
}

/* ---------- MENU FUNCTIONS ---------- */
void drawMenu(int joyY, bool btn) {
  static int lastMove = 0;
  if (millis() - lastMove > 150) { // simple debounce
    if (joyY < 1200) menuIndex--;
    if (joyY > 3000) menuIndex++;
    if (menuIndex < 0) menuIndex = 3;
    if (menuIndex > 3) menuIndex = 0;
    lastMove = millis();
  }

  oled.clearBuffer();
  oled.drawStr(20, 0, "Select Game:");
  for (int i = 0; i < 4; i++) {
    if (i == menuIndex) oled.drawStr(0, 15 + i*12, ">");
    oled.drawStr(10, 15 + i*12, menuItems[i]);
  }
  oled.sendBuffer();

  if (btn) {
    switch(menuIndex) {
      case 0: resetDino(); state = STATE_GAME_DINO; break;
      case 1: resetBlocks(); state = STATE_GAME_BLOCKS; break;
      case 2: resetPong(); state = STATE_GAME_PONG; break;
      case 3: resetSnake(); state = STATE_GAME_SNAKE; break;
    }
  }
}

/* ---------- --- DINO GAME --- */
void playDino(int joyY, bool btn) {
  // Jump logic
  if (joyY < 1200 && jumping == 0) {
    jumping = 1;
    tone(BUZZER, 700, 100);
  }
  // Move dino
  if (jumping == 1) { dinoY += jumpSpeed; if (dinoY > 28) jumping = 2; }
  else if (jumping == 2) { dinoY -= jumpSpeed; if (dinoY <=0){ jumping = 0; dinoY=0; } }
  // Move cloud
  cloudX--; if (cloudX < -39) cloudX = 128;
  // Move obstacles
  for (int i =0;i<2;i++){
    obstX[i]-=speed;
    if(obstX[i]<-20){ obstX[i]=128+random(30,100); obstacles[i]=1; scored[i]=false;}
    if(!scored[i] && obstX[i]<6 && dinoY>=12){ scored[i]=true; dinoScore++; tone(BUZZER,1000,50);}
    // Collision
    if(obstX[i]<18 && obstX[i]>6 && dinoY<12){ state=STATE_MENU; tone(BUZZER,125,100); delay(200);}
  }
  // Draw
  oled.clearBuffer();
  if(jumping) oled.drawXBMP(0,43-dinoY,20,21,dinoJump);
  else oled.drawXBMP(0,43,20,21,dinoRight);
  oled.drawXBMP(cloudX,5,39,12,cloud);
  for(int i=0;i<2;i++) oled.drawXBMP(obstX[i],52,6,12,oneCactus);
  oled.setCursor(90,10); oled.print("S:"); oled.print(dinoScore);
  oled.sendBuffer();
}
void resetDino(){ dinoY=0; jumping=0; cloudX=128; obstX[0]=128; obstX[1]=200; obstacles[0]=1; obstacles[1]=4; scored[0]=false; scored[1]=false; dinoScore=0; }

/* ---------- --- AVOID BLOCKS GAME --- */
void playBlocks(int joyX, bool btn){
  // Move player
  if(joyX<1200) playerX-=moveSpeed;
  else if(joyX>3000) playerX+=moveSpeed;
  if(playerX<0)playerX=0; if(playerX>128-playerWidth)playerX=128-playerWidth;
  // Move obstacles
  for(int i=0;i<MAX_OBS;i++){
    obstaclesB[i].y+=3;
    if(obstaclesB[i].y>64){
      obstaclesB[i].y=0;
      obstaclesB[i].x=random(0,128-10);
      blockScore++;
      tone(BUZZER,700,50);
    }
    // Collision
    if(obstaclesB[i].y+6>=58 && obstaclesB[i].y<=58+playerHeight &&
       obstaclesB[i].x+10>=playerX && obstaclesB[i].x<=playerX+playerWidth){
      state=STATE_MENU;
      tone(BUZZER,125,200); delay(150); tone(BUZZER,125,200);
    }
  }
  // Draw
  oled.clearBuffer();
  oled.drawBox(playerX,58,playerWidth,playerHeight);
  for(int i=0;i<MAX_OBS;i++) oled.drawBox(obstaclesB[i].x,obstaclesB[i].y,10,6);
  oled.setCursor(90,10); oled.print("S:"); oled.print(blockScore);
  oled.sendBuffer();
}
void resetBlocks(){ playerX=60; blockScore=0; for(int i=0;i<MAX_OBS;i++){ obstaclesB[i].x=random(0,118); obstaclesB[i].y=random(-50,0);} }

/* ---------- --- PONG GAME --- */
void playPong(int joyY, bool btn){
  if(joyY<1200)paddleY-=3; if(joyY>3000)paddleY+=3;
  if(paddleY<0)paddleY=0; if(paddleY>64-paddleHeight)paddleY=64-paddleHeight;
  ballX+=ballDirX*ballSpeed; ballY+=ballDirY*ballSpeed;
  if(ballY<=0 || ballY>=64) ballDirY=-ballDirY;
  if(ballX<=10){
    if(ballY>=paddleY && ballY<=paddleY+paddleHeight){ ballDirX=-ballDirX; pongScore++; tone(BUZZER,800,50);}
    else{ state=STATE_MENU; tone(BUZZER,125,100); delay(200);}
  }
  if(ballX>=128) ballDirX=-ballDirX;
  oled.clearBuffer();
  oled.drawBox(0,paddleY,10,paddleHeight);
  oled.drawBox(ballX,ballY,4,4);
  oled.setCursor(100,10); oled.print("S:"); oled.print(pongScore);
  oled.sendBuffer();
}
void resetPong(){ paddleY=24; ballX=64; ballY=32; ballDirX=1; ballDirY=1; pongScore=0; }

/* ---------- --- SNAKE GAME --- */
void playSnake(int joyX,int joyY,bool btn){
  if(joyX<1200 && dirX!=1){dirX=-1;dirY=0;} else if(joyX>3000 && dirX!=-1){dirX=1;dirY=0;}
  else if(joyY<1200 && dirY!=1){dirX=0;dirY=-1;} else if(joyY>3000 && dirY!=-1){dirX=0;dirY=1;}
  if(millis()-lastMove>moveDelay){
    for(int i=snakeLen-1;i>0;i--) snake[i]=snake[i-1];
    snake[0].x+=dirX*4; snake[0].y+=dirY*4;
    // Collision walls
    if(snake[0].x<0 || snake[0].x>=128 || snake[0].y<0 || snake[0].y>=64){ state=STATE_MENU; tone(BUZZER,300,300);}
    // Collision self
    for(int i=1;i<snakeLen;i++){ if(snake[0].x==snake[i].x && snake[0].y==snake[i].y){ state=STATE_MENU; tone(BUZZER,300,300); } }
    // Apple
    if(snake[0].x==apple.x && snake[0].y==apple.y){ if(snakeLen<MAX_LEN) snakeLen++; snakeScore++; tone(BUZZER,1000,50); spawnApple();}
    lastMove=millis();
  }
  oled.clearBuffer();
  for(int i=0;i<snakeLen;i++) oled.drawBox(snake[i].x,snake[i].y,4,4);
  oled.drawBox(apple.x,apple.y,4,4);
  oled.setCursor(90,10); oled.print("S:"); oled.print(snakeScore);
  oled.sendBuffer();
}
void resetSnake(){ snakeLen=3; snake[0]={32,32}; snake[1]={28,32}; snake[2]={24,32}; dirX=1;dirY=0; snakeScore=0; spawnApple();}
void spawnApple(){ apple.x=(random(0,32))*4; apple.y=(random(0,16))*4; }