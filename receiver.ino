// receiver
#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <Adafruit_NeoPixel.h>

#include <Arduino_GFX_Library.h>

#define NEXTION_RX 17 //RX pin
#define NEXTION_TX 18 //TX pin 
#define LED_PIN 11 //pin with led strip
#define NUM_LED 10 // led count
//built in screen
#define LCD_SCLK 39
#define LCD_MOSI 38
#define LCD_MISO 40
#define LCD_DC 42
#define LCD_RST -1
#define LCD_CS 45
#define LCD_BL 1

#define LCD_Rotation 0
#define LCD_Height 320
#define LCD_Width 240

Arduino_DataBus *Bus = new Arduino_ESP32SPI(LCD_DC, LCD_CS, LCD_SCLK, LCD_MOSI, LCD_MISO);
Arduino_GFX *gfx = new Arduino_ST7789(Bus, LCD_RST, LCD_Rotation, true,LCD_Width ,LCD_Height);

Adafruit_NeoPixel pixels=Adafruit_NeoPixel(NUM_LED, LED_PIN, NEO_GRB + NEO_KHZ800);

struct __attribute__((packed)) Data{
	int speed;
	int rpm;
	int gear;
	int wheel_pressure_fl;
	int wheel_pressure_fr;
	int wheel_pressure_rl;
	int wheel_pressure_rr;
	int tire_temp_fl;
	int tire_temp_fr;
	int tire_temp_rl;
	int tire_temp_rr;
	int brake_temp_fl;
	int brake_temp_fr;
	int brake_temp_rl;
	int brake_temp_rr;
	int fuel;
	bool pit_limiter;
	int clock;
	int current_time;
	int last_time;
	int best_time;
	int tc_level;
	int abs_level;
	int rpm_max;
	int rpm_shift;
	uint32_t packetId;
	uint32_t sendTime;
} incomingData;
struct sysdiag{
	uint32_t lastPacketId=0;
	uint32_t receivedPackets= 0;
	uint32_t lostPackets=0;
	float lossPercent=0;
	
	uint32_t minLatency=0xFFFFFFFF;
	int32_t maxLatency=0;
	double avgLatency=0;
	double jitter=0;
	int32_t lastLatency=0;
} diag;
volatile bool newdata=false;
bool firstPacket=true;
volatile int64_t clockOffset=0;


void sendNextion(String cmd){
  Serial1.print(cmd);
  Serial1.write(0xFF);
  Serial1.write(0xFF);
  Serial1.write(0xFF);
}

String convert_lap(int timems){
  int timemin=timems/60000;
  int times=(timems%60000)/1000;
  int timemms=(timems%1000)/10;
  char buffer[16];
  snprintf(buffer,sizeof(buffer),"%02d:%02d:%02d",timemin,times,timemms);
  return(buffer);
}

String convert_clock(int times){
  int timeh=times/3600;
  int timem=(times%3600)/60;
  char buffer[16];
  snprintf(buffer,sizeof(buffer),"%02d:%02d",timeh,timem);
  return(buffer);
}

void BlinkingLedLight(int rpm,int rpm_shift,int rpm_max,bool pit){
  pixels.clear();
  //pit limiter
  if(pit==true){
      static bool blinking=false;
      blinking=!blinking;
      uint32_t blinkcolor=blinking ? pixels.Color(0,0,255):pixels.Color(0,0,0);
      for (int i=0;i<NUM_LED/2;i=i+2){
        pixels.setPixelColor(i,blinkcolor);
        pixels.setPixelColor(NUM_LED-(i+1),blinkcolor);
      }
      pixels.show();
      return;
    }
  // shift
  if(rpm>=rpm_shift){
    static bool blinking=false;
    blinking=!blinking;
    uint32_t blinkcolor=blinking ? pixels.Color(255,0,0):pixels.Color(0,0,0);
    for (int i=0;i<NUM_LED;i++){
      pixels.setPixelColor(i,blinkcolor);
      }
    pixels.show();
    return;
  }
  //normal rpm section
  int LedToLight=map(rpm,rpm_max*0.7,rpm_shift,0,NUM_LED/2);
  LedToLight=constrain(LedToLight,0,NUM_LED/2);

  for(int i=0;i<LedToLight;i++){
    if(i<2){
      pixels.setPixelColor(i, pixels.Color(0, 255, 0));
      pixels.setPixelColor(NUM_LED-(i+1), pixels.Color(0, 255, 0));
      //your elemental power is green
    }
    else if(i<4){
      pixels.setPixelColor(i, pixels.Color(255,255,0));
      pixels.setPixelColor(NUM_LED-(i+1), pixels.Color(255,255,0));
      //yellow
    }
    else{
      pixels.setPixelColor(i, pixels.Color(255, 0, 0));
      pixels.setPixelColor(NUM_LED-(i+1), pixels.Color(255, 0, 0));    //red
    }

  }
  pixels.show();
}
void onDataRecv(const esp_now_recv_info_t *info,const uint8_t *incomingDataPtr,int len){
  if(len==sizeof(incomingData)){
    memcpy(&incomingData, incomingDataPtr,sizeof(incomingData));
    uint32_t recvTime=micros();
    int32_t rec_diff=int32_t(recvTime-incomingData.sendTime);
    if(firstPacket==true){
      clockOffset=rec_diff;
      firstPacket=false;
    }
    else if (rec_diff<clockOffset && diag.receivedPackets<7200){
      clockOffset=rec_diff;
    }
    int32_t latency=recvTime-incomingData.sendTime-clockOffset;
    if (latency < 0) {
      clockOffset=rec_diff;
      latency = 0;
    }
    if(diag.receivedPackets>0){
      uint32_t expectedId=diag.lastPacketId+1;
      if(incomingData.packetId>expectedId){
        diag.lostPackets +=(incomingData.packetId-expectedId);
      }
    }
    diag.lastPacketId=incomingData.packetId;
    diag.receivedPackets++;
    diag.lossPercent=((float)diag.lostPackets/(diag.receivedPackets+diag.lostPackets))*100;
    if(diag.receivedPackets>=2){
      int32_t latencyDiff=(int32_t)latency-(int32_t)diag.lastLatency;
      if (latencyDiff<0){
        latencyDiff=-latencyDiff;
      }
      diag.jitter =(latencyDiff+diag.jitter*(diag.receivedPackets-2))/(diag.receivedPackets-1);
    }
    diag.lastLatency=latency;
    if(latency<diag.minLatency && diag.receivedPackets>7200){
      diag.minLatency=latency;
    }

    if(latency>diag.maxLatency){
      diag.maxLatency=latency;
      }
    diag.avgLatency=(double(latency)+diag.avgLatency*double(diag.receivedPackets-1))/double(diag.receivedPackets);
    newdata=true;
  }
}

void setup() {
  // put your setup code here, to run once:
  //Serial.begin(115200);
  Serial1.begin(115200,SERIAL_8N1,NEXTION_RX,NEXTION_TX);

  pinMode(LCD_BL, OUTPUT);
  digitalWrite(LCD_BL, HIGH);
  gfx->begin();
  gfx->fillScreen(RGB565_BLACK);
  gfx->setTextSize(2);
  gfx->setTextColor(65535);

  pixels.begin();
  pixels.setBrightness(15); //ok, might to change val better below 32
  //pokazanie przy starcie że działa
   for(int i=0; i<NUM_LED/2; i++) {
    pixels.setPixelColor(i, pixels.Color(255, 0, 255));
    pixels.setPixelColor(NUM_LED-(i+1), pixels.Color(255, 0, 255));
    pixels.show();
    delay(75);
    }
  pixels.clear();
  pixels.show();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  if (esp_now_init() !=ESP_OK){
    for(int i=0; i<NUM_LED; i=i+2) {
      pixels.setPixelColor(i, pixels.Color(255, 0, 0));
      pixels.show();
    }
    gfx->setCursor(0,0);
    gfx->println("error");
  }
  gfx->setCursor(0,0);
  gfx->println("Working");
  gfx->setCursor(0,20);
  //uint32_t vers;
 // esp_now_get_version(&vers);
  gfx->println(sizeof(Data));
  gfx->setCursor(0,260);
  gfx->println(WiFi.macAddress());
  esp_now_register_recv_cb(onDataRecv);
}

void loop() {
  // put your main code here, to run repeatedly:
  if (newdata){
    newdata=false;

    BlinkingLedLight(incomingData.rpm,incomingData.rpm_shift,incomingData.rpm_max,incomingData.pit_limiter);
    sendNextion("speed.txt=\""+String(incomingData.speed)+"\"");
    sendNextion("rpm.txt=\""+String(incomingData.rpm)+"\"");
       //zrobic by wysyłało R, N i cyfry
    char gears[2]={0};
    if (incomingData.gear==0) gears[0]='R'; //pd Assetto corse (przy f1 trzeba to uwzględnić przed wysłaniem)
    else if (incomingData.gear==1) gears[0]='N';
    else gears[0]='0'+(incomingData.gear-1);
    sendNextion("gear.txt=\""+String(gears)+"\"");
    //i forgot to mention thah there is wheels i nextion
    sendNextion("pressure_fl.txt=\""+String(float(incomingData.wheel_pressure_fl)/10,1)+"\""); //int to float to string cast 
    sendNextion("pressure_fr.txt=\""+String(float(incomingData.wheel_pressure_fr)/10,1)+"\"");
    sendNextion("pressure_rl.txt=\""+String(float(incomingData.wheel_pressure_rl)/10,1)+"\"");
    sendNextion("pressure_rr.txt=\""+String(float(incomingData.wheel_pressure_rr)/10,1)+"\"");
    sendNextion("temp_fl.txt=\""+String(float(incomingData.tire_temp_fl)/10,1)+"\"");
    sendNextion("temp_fr.txt=\""+String(float(incomingData.tire_temp_fr)/10,1)+"\"");
    sendNextion("temp_rl.txt=\""+String(float(incomingData.tire_temp_rl)/10,1)+"\"");
    sendNextion("temp_rr.txt=\""+String(float(incomingData.tire_temp_rr)/10,1)+"\"");
    sendNextion("brake_temp_fl.txt=\""+String(float(incomingData.brake_temp_fl)/10,1)+"\"");
    sendNextion("brake_temp_fr.txt=\""+String(float(incomingData.brake_temp_fr)/10,1)+"\"");
    sendNextion("brake_temp_rl.txt=\""+String(float(incomingData.brake_temp_rl)/10,1)+"\"");
    sendNextion("brake_temp_rr.txt=\""+String(float(incomingData.brake_temp_rr)/10,1)+"\""); 
    sendNextion("fuel.txt=\""+String(incomingData.fuel)+"\"");
    if (incomingData.pit_limiter==1){sendNextion("pit_limiter.pco=1500");}
    else {sendNextion("pit_limiter.pco=0");}
    sendNextion("clock.txt=\""+convert_clock(incomingData.clock)+"\"");
    sendNextion("current_time.txt=\""+convert_lap(incomingData.current_time)+"\"");
    sendNextion("last_time.txt=\""+convert_lap(incomingData.last_time)+"\"");
    sendNextion("best_time.txt=\""+convert_lap(incomingData.best_time)+"\"");
    sendNextion("tc_level.txt=\""+String(incomingData.tc_level)+"\"");
    sendNextion("abs_level.txt=\""+String(incomingData.abs_level)+"\"");
  }
    
  static uint32_t lastrefr=0;
  if(millis()-lastrefr>=5000){
    lastrefr=millis();
    gfx->fillScreen(RGB565_BLACK);
    gfx->setCursor(0,0);
    gfx->println("avgjitter");
    gfx->setCursor(0,20); 
    gfx->println(String(diag.jitter));
    gfx->setCursor(0,40);
    gfx->println("minLatency");
    gfx->setCursor(0,60); 
    gfx->println(String(diag.minLatency));
    gfx->setCursor(0,80);
    gfx->println("avgLatency");
    gfx->setCursor(0,100); 
    gfx->println(String(int32_t(diag.avgLatency)));
    gfx->setCursor(0,120);
    gfx->println("maxLatency");
    gfx->setCursor(0,140); 
    gfx->println(String(diag.maxLatency));
    gfx->setCursor(0,160);
    gfx->println("receivedPackets");
    gfx->setCursor(0,180); 
    gfx->println(String(diag.receivedPackets));
    gfx->setCursor(0,200);
    gfx->println("lostPackets");
    gfx->setCursor(0,220); 
    gfx->println(String(diag.lostPackets));
    gfx->setCursor(0,240);
    gfx->println("lossPercent");
    gfx->setCursor(0,260); 
    gfx->println(String(diag.lossPercent));
    gfx->setCursor(0,280); 
    gfx->println("offset");
    gfx->setCursor(0,300); 
    gfx->println(String(clockOffset));
      
  }
}