#include <Adafruit_NeoPixel.h>
#include<Wire.h>

//declare pins for the atmega these 6 send signal to the WS2812B for each face
#define LED_PIN 6
#define LED_PIN1 5
#define LED_PIN2 4
#define LED_PIN3 3
#define LED_PIN4 2
#define LED_PIN5 8

#define NUM_LEDS 64

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip2(NUM_LEDS, LED_PIN1, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip3(NUM_LEDS, LED_PIN2, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip4(NUM_LEDS, LED_PIN3, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip5(NUM_LEDS, LED_PIN4, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip6(NUM_LEDS, LED_PIN5, NEO_GRB + NEO_KHZ800);

//mpu address and axis
const int MPU=0x68; 
int16_t GyX,GyY,GyZ;

//pin for the coin vibration motor
const int motorPin = 9;


//position of the opponent and his stage/level
int faceOpponent = 0;
int sPXOpponent = 0;
int sPYOpponent = 0;
int stageOpponent = 0;


//this cubes position
int face = 0;
int sPX = 0;
int sPY = 4;


//counts up from goal reached to 3 when complete game stage has been initialized
int gameCompleteSequence = 0;

int stage = 0;

//Array for the maze
int maze1[8][8] = {
  {1,1,1,1,1,1,1,1},
  {1,0,0,0,1,0,0,1},
  {1,0,1,0,1,0,1,1},
  {1,0,1,0,0,0,1,1},
  {1,0,1,1,1,0,0,1},
  {1,0,0,0,1,1,1,1},
  {1,1,1,0,0,0,0,1},
  {1,1,1,1,1,1,1,1}
};

//when the player/opponent reaches the last stage we display the victory sequence - expanding square
int gameOverSequence1[8][8] = {
  {0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0},
  {0,0,0,1,1,0,0,0},
  {0,0,0,1,1,0,0,0},
  {0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0}
};


int gameOverSequence2[8][8] = {
  {0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0},
  {0,0,1,1,1,1,0,0},
  {0,0,1,0,0,1,0,0},
  {0,0,1,0,0,1,0,0},
  {0,0,1,1,1,1,0,0},
  {0,0,0,0,0,0,0,0},
  {0,0,0,0,0,0,0,0}
};

int gameOverSequence3[8][8] = {
  {0,0,0,0,0,0,0,0},
  {0,1,1,1,1,1,1,0},
  {0,1,0,0,0,0,1,0},
  {0,1,0,0,0,0,1,0},
  {0,1,0,0,0,0,1,0},
  {0,1,0,0,0,0,1,0},
  {0,1,1,1,1,1,1,0},
  {0,0,0,0,0,0,0,0}
};

int gameOverSequence4[8][8] = {
  {1,1,1,1,1,1,1,1},
  {1,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,1},
  {1,0,0,0,0,0,0,1},
  {1,1,1,1,1,1,1,1}
};

//setup comments are on individual methods
void setup() {
  Serial.begin(9600); 

  Wire.begin(10);
  Wire.onReceive(receiveEvent);
  Wire.onRequest(requestEvent);

  pinMode(motorPin, OUTPUT);

  beginAllStrips();
  clearAll();
  showAll(); 
}







void loop() {
  
  MPUSetup();
  //feedBack(50);
  //getGyroValues();
  selectFace();

  printSystemState();
  //testStrip2();
   //printPositionOfBall();
  //printPositionOfBallOpponent();
  delay(400);
}

//readings from the ESP8266 are used to update opponent position
void receiveEvent(int bytes) {
  if (bytes >= 4) {
    faceOpponent = Wire.read();
    sPXOpponent = Wire.read();
    sPYOpponent = Wire.read();
    stageOpponent = Wire.read();

    while (Wire.available()) {
      Wire.read(); // Clear any extra bytes
    }
  }
}

//when requested we pass on these values
void requestEvent() {
  Wire.write((uint8_t)face);
  Wire.write((uint8_t)sPX);
  Wire.write((uint8_t)sPY);
  Wire.write((uint8_t)stage);
}

//method to pass information to the ESP8266 linking to the Atemga328
void sendPositionToOpponent(){
  Wire.beginTransmission(9);
  Wire.write(face);
  Wire.write(sPX);
  Wire.write(sPY);
  Serial.println("send to opponent");
  Wire.endTransmission();
}


//begin all LED Matrixes 
void beginAllStrips(){
  strip.begin();
  strip2.begin();
  strip3.begin();
  strip4.begin();
  strip5.begin();
  strip6.begin();
}


//connect to the GY-521 MPU6050
void MPUSetup(){
  //Wire.begin();
  Wire.beginTransmission(MPU);
  Wire.write(0x6B);  
  Wire.write(0);    
  Wire.endTransmission(true);
}


//feedback strength from the coin vibration disc when called
void feedBack(int strength){
  analogWrite(motorPin, strength);
}

//for debugging we want to see all relevant information of position etc
void printSystemState(){
  Serial.print("face ");
  Serial.println(face);
  getGyroValues();
  printPositionOfBall();
  printPositionOfBallOpponent();
}


//display the maze from the maze array in an array
void createMaze(int maze[][8]){
  for(int i = 0; i<8; i++){
    for(int j = 0; j<8; j++){
      if(maze[j][i]==1){
        setPixelOn(face, 7-i, 7-j);
      }
    }
  }
}


//display the end game sequence - expanding square

void completeStageSequence(){
  if(stage == 3){
    clearAll();
    createMaze(gameOverSequence1);
    showAll();
    delay(500);
    clearAll();
    createMaze(gameOverSequence2);
    showAll();
    delay(500);
    clearAll();
    createMaze(gameOverSequence3);
    showAll();
    delay(500);
    clearAll();
    createMaze(gameOverSequence4);
    showAll();
    delay(500);
    stage = 0;
  }
}

//early test of maze walls to see if the pixel can travel - passed if it hits a wall
boolean canMoveToTile(int maze[][8], int x, int y){
  if(maze[7-y][7-x]==1){
    Serial.println("GOOO");
    return true;
  }
  if(x>7||x<0||y>7||y<0){
    return true;
    }else{
    Serial.println("STOP");
    return false;
  }
}

//we use this to display the moving player pixel - at lowest led settings to save power
void setPixelOn(int face, int x, int y){
  strip.setPixelColor((8*y)+x , strip.Color(1, 1, 1));
  switch(face){
    case 0:
    strip.setPixelColor((8*y)+x , strip.Color(1, 1, 1));
    break;
    case 1:
    strip2.setPixelColor((8*y)+x , strip.Color(1, 1, 1));
    break;
    case 2:
    strip3.setPixelColor((8*y)+x , strip.Color(1, 1, 1));
    break;
    case 3:
    strip4.setPixelColor((8*y)+x , strip.Color(1, 1, 1));
    break;
    case 4:
    strip5.setPixelColor((8*y)+x , strip.Color(1, 1, 1));
    break;
    case 5:
    strip6.setPixelColor((8*y)+x , strip.Color(1, 1, 1));
    break;
    default:
    break;
  }
}

// Start of accelerometer data only accelerometer - gyroscope was not used
void getGyroValues() {
  Wire.beginTransmission(MPU);
  Wire.write(0x3B);  
  Wire.endTransmission(false);

  uint8_t received = Wire.requestFrom(MPU, 6, true);

  if (received == 6) {
    GyX = (int16_t)((Wire.read() << 8) | Wire.read());
    GyY = (int16_t)((Wire.read() << 8) | Wire.read());
    GyZ = (int16_t)((Wire.read() << 8) | Wire.read());

    Serial.print("X = ");
    Serial.print(GyX);
    Serial.print(" | Y = ");
    Serial.print(GyY);
    Serial.print(" | Z = ");
    Serial.println(GyZ);
  } else {
    Serial.println("MPU6050 read error");
  }
}

//for debugging we need to know player position
void printPositionOfBall(){
 Serial.println();
 Serial.print(sPY);
 Serial.println(" Y pos");
 Serial.print(sPX);
 Serial.println(" X pos");
}

//for debugging we need to know the opponent position
void printPositionOfBallOpponent(){
 Serial.println();
 Serial.print(faceOpponent);
 Serial.println(" faceOpponent");
 Serial.print(sPYOpponent);
 Serial.println(" Y posOpponnet");
 Serial.print(sPXOpponent);
 Serial.println(" X posOpponent");
 Serial.print(stageOpponent);
 Serial.println(" stageOpponent");
}


//more testing to see if displaying works
void testStrip2(){
  strip5.clear();
  strip5.setPixelColor(35 , strip2.Color(10, 0, 0));
  strip5.show();
}

//this one displays the pixel of the goal
void setGoal(int x, int y){
  strip.setPixelColor((8*y)+x , strip.Color(10, 0, 0));
}

//we we reach goal pixel we increment the stage when stage reaches 3 --> display end game sequence - expanding square
void reachedGoal(int x, int y){
  strip.setPixelColor((8*y)+x , strip.Color(10, 10, 0));
   if(sPX == x && sPY == y){
  stage++;
  }
}

//following lines of code let us display a pixel on each page
void setPixelPoint(int x, int y){
  strip.setPixelColor((8*y)+x , strip.Color(10, 0, 0));
}

void setPixelPointOpponent(int x, int y){
  strip.setPixelColor((8*y)+x , strip.Color(0, 10, 0));
}

void setPixelPoint2(int x, int y){
  strip2.setPixelColor((8*y)+x , strip2.Color(10, 0, 0));
}

void setPixelPoint3(int x, int y){
  strip3.setPixelColor((8*y)+x , strip3.Color(10, 0, 0));
}

void setPixelPointSide(int x, int y){
  strip4.setPixelColor((8*y)+x , strip4.Color(10, 0, 0));
}

void setPixelPoint5(int x, int y){
  strip5.setPixelColor((8*y)+x , strip5.Color(10, 0, 0));
}

void setPixelPoint6(int x, int y){
  strip6.setPixelColor((8*y)+x , strip6.Color(10, 0, 0));
}

//this method brings alot of the previous methods together
//the player position speciallly the face dictates what we display
void selectFace(){
  feedBack(0);
  switch(face){
    //example for the landing face where everything starts
    case 0:
    //clear everything to display new content
    clearAll();
    //when stage == 3 then we show the win sequence
    completeStageSequence();
    //was the inital test maze display
    //createMaze(maze1);
    //the test goal at position 2/2
    reachedGoal(2,2);
    //here we display 
    setPixelPointOpponent(sPXOpponent, sPYOpponent);
    //display the player at position x , y and the face he is on
    setPixelPoint(sPX, sPY);
    //this is used to call the repositioning using accelerometer readings
    setLEDFace0();
    //completeStageSequence();
    showAll();
    break;
    case 1:
    clearAll();
    setPixelPoint2(sPX, sPY);
    setLEDFace1();
    showAll();
    break;
    case 2:
    clearAll();
    setPixelPoint3(sPX, sPY);
    setLEDFace2();
    showAll();
    break;
    case 3:
    clearAll();
    setPixelPointSide(sPX, sPY);
    setLEDFace3();
    showAll();
    break;
    case 4:
    clearAll();
    setPixelPoint5(sPX, sPY);
    setLEDFace4();
    showAll();
    break;
    case 5:
    clearAll();
    setPixelPoint6(sPX, sPY);
    setLEDFace5();
    showAll();
    break;
    default:
    break;
  }
}

//clear all the led
void clearAll(){
  strip.clear();
  strip2.clear();
  strip3.clear();
  strip4.clear();
  strip5.clear();
  strip6.clear();
}

//display the new state of the game
void showAll(){
  strip.show();
  strip2.show();
  strip3.show();
  strip4.show();
  strip5.show();
  strip6.show();
}


//here we use accelerometer readings to get information of the cube orientation
//these measurements are used to move the player by incrementing of decrementing their position on x y
//when a threshold is reached above 7 or lower than 0 --> transistion to face which borders the faces of the other cube
void setLEDFace0(){
  if(GyZ<-5000){sPY--;}
  if(GyZ>10000){sPY++;}

  if(sPY>7){
    clearAll();
    face = 1 ;
    sPY = 0;
    feedBack(255);
    showAll();
    }

    if(sPY<0){
    clearAll();
    face = 4;
    sPY = 7;
    feedBack(255);
    showAll();
    }
  
  if(GyX<-5000){sPX--;}
  if(GyX>5000){sPX++;}

  if(sPX<0){
    clearAll();
    face = 3;
    sPX = 7;
    feedBack(255);
    showAll();
  }

  if(sPX>7){
    clearAll();
    face = 5;
    sPX = 0;
    feedBack(255);
    showAll();
  }
}

void setLEDFace1(){
  if(GyY<-5000){sPY++;}
  if(GyY>5000){sPY--;}

   if(sPY<0){
    clearAll();
    face = 0 ;
    sPY = 7;
    feedBack(255);
    showAll();
    }
    if(sPY>7){
    clearAll();
    face = 2 ;
    sPY = 0;
    feedBack(255);
    showAll();
    }

  if(GyX<-5000){sPX--;}
  if(GyX>5000){sPX++;}

  if(sPX>7){
    clearAll();
    sPX = sPY;
    sPY = 7;
    face = 5;
    feedBack(255);
    showAll();
  }
  if(sPX<0){
    clearAll();
    sPX = 7 - sPY;
    sPY = 7;
    face = 3;
    feedBack(255);
    showAll();
  }
}

void setLEDFace2(){
  if(GyZ<-5000){sPY++;}
  if(GyZ>5000){sPY--;}

   if(sPY<0){
    clearAll();
    face = 1 ;
    sPY = 7;
    feedBack(255);
    showAll();
    }
    if(sPY>7){
    clearAll();
    face = 4;
    sPY = 0;
    feedBack(255);
    showAll();
    }

  if(GyX>5000){sPX++;}
  if(GyX<-5000){sPX--;}

  if(sPX<0){
    clearAll();
    face = 3;
    sPY = 7 - sPY;
    sPX = 0;
    feedBack(255);
    showAll();
  }
  if(sPX>7){
    clearAll();
    face = 5;
    sPY = 7 - sPY;
    sPX = 7;
    feedBack(255);
    showAll();
  }
}

void setLEDFace3(){
  if(GyZ>5000){sPY++;}
  if(GyZ<-5000){sPY--;}

   if(sPY>7){
    clearAll();
    face = 1 ;
    sPY = 7 - sPX;
    sPX = 0;
    feedBack(255);
    showAll();
  }

  if(sPY<0){
    clearAll();
    face = 4;
    sPY = sPX;
    sPX = 0;
    feedBack(255);
    showAll();
  }

  if(GyY>5000){sPX++;}
  if(GyY<-5000){sPX--;}

  if(sPX>7){
    clearAll();
    face = 0;
    sPX = 0;
    feedBack(255);
    showAll();
  }

  if(sPX<0){
    clearAll();
    face = 2;
    sPY = 7 - sPY;
    sPX = 0;
    feedBack(255);
    showAll();
  }
}

void setLEDFace4(){
  if(GyY> 5000){sPY++;}
  if(GyY<-5000){sPY--;}

  if(sPY>7){
    clearAll();
    face = 0;
    sPY = 0;
    feedBack(255);
    showAll();
    }

    if(sPY<0){
    clearAll();
    face = 2;
    sPY = 7;
    feedBack(255);
    showAll();
    }
  
  if(GyX<-5000){sPX--;}
  if(GyX>5000){sPX++;}

  if(sPX<0){
    clearAll();
    face = 3;
    sPX = sPY;
    sPY = 0;
    feedBack(255);
    showAll();
  }
  if(sPX>7){
    clearAll();
    face = 5;
    sPX = 7 - sPY;
    sPY = 0;
    feedBack(255);
    showAll();
  }
}

void setLEDFace5(){
  if(GyZ>9000){sPY++;}
  if(GyZ<0){sPY--;}

   if(sPY>7){
    clearAll();
    face = 1 ;
    sPY = sPX;
    sPX = 7;
    feedBack(255);
    showAll();
  }

  if(sPY<0){
    clearAll();
    face = 4;
    sPY = 7 - sPX;
    sPX = 7;
    
    feedBack(255);
    showAll();
  }

  if(GyY>5000){sPX--;}
  if(GyY<-5000){sPX++;}

  if(sPX>7){
    clearAll();
    face = 2;
    sPY = 7 - sPY;
    sPX = 7;
    feedBack(255);
    showAll();
  }

  if(sPX<0){
    clearAll();
    face = 0;
    sPX = 7;
    feedBack(255);
    showAll();
  }
}

