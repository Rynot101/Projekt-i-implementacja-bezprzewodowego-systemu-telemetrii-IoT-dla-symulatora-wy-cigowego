// transmitter
#include <M5Cardputer.h>
#include <WiFi.h>
#include <esp_now.h>

//uint8_t receiverAddress[6]={0xFF,0xFF,0xFF,0xFF,0xFF,0xFF}; //broadcast
uint8_t receiverAddress[6]={0x3C,0xDC,0x75,0x6E,0xDE,0x7C}; 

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
} sendingData;
uint32_t packetCount=0;

void onDataSent(const wifi_tx_info_t *tx_info, esp_now_send_status_t status){
}

void setup() {
  // put your setup code here, to run once:
  auto cfg =M5.config();
  M5Cardputer.begin( cfg);
  // serial init
  Serial.begin(115200);
  while (!Serial){
    delay(10);// wait for serial connetion 
  }
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  if (esp_now_init() !=ESP_OK){
    M5.Lcd.println("ESP NOW init error!");
    return;
    }

    esp_now_peer_info_t peerInfo={};
    memcpy(peerInfo.peer_addr, receiverAddress,6);
    peerInfo.channel=0;
    peerInfo.encrypt=false;

    if(esp_now_add_peer(&peerInfo)!=ESP_OK){M5.Lcd.println("ESP NOW peer error!");}

    M5.Lcd.setRotation(1);
    M5.Lcd.setTextSize(2);
    M5.Lcd.fillScreen(TFT_BLACK);
    M5.Lcd.setTextColor(TFT_PINK,TFT_BLACK);
    M5.Lcd.println("Transmiter");
    M5.Lcd.setTextSize(1);
    M5.Lcd.setCursor(0,30);
    M5.Lcd.println("Ready to start");
    //uint32_t vers;
    //esp_now_get_version(&vers);
    //M5.Lcd.println(sizeof(Data));


}

void loop() {
  // put your main code here, to run repeatedly:
  M5.update();
  
  if (Serial.available()>0) {
    String data = Serial.readStringUntil('\n'); // reading line to \n, (need to rethink data type)
    data.trim();
    int speed, rpm, gear, tc_level, abs_level, rpm_max, rpm_shift;
    // to lazy to ctrl+c ctrl+v :3
    int  wheel_pressure_fl, wheel_pressure_fr, wheel_pressure_rl, wheel_pressure_rr, tire_temp_fl, tire_temp_fr, tire_temp_rl, tire_temp_rr, brake_temp_fl, brake_temp_fr, brake_temp_rl, brake_temp_rr, fuel;
    int pit_limiter;
    int clock,current_time, last_time, best_time;
    sscanf(data.c_str(),"%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",&speed, &rpm, &gear, &wheel_pressure_fl, &wheel_pressure_fr, &wheel_pressure_rl, &wheel_pressure_rr, &tire_temp_fl, &tire_temp_fr, &tire_temp_rl, &tire_temp_rr, &brake_temp_fl, &brake_temp_fr, &brake_temp_rl, &brake_temp_rr, &fuel, &pit_limiter, &tc_level, &abs_level, &rpm_max, &rpm_shift, &clock, &current_time, &last_time, &best_time);
    //nie chce zmienić odebranych danych
    M5.Lcd.setCursor(0,60);
    M5.Lcd.fillRect(0,60,M5.Lcd.width(),M5.Lcd.height()-60,BLACK);
      sendingData.speed=(int)speed;
      sendingData.rpm=(int)rpm;
      sendingData.gear=(int)gear;
      sendingData.wheel_pressure_fl=(int)wheel_pressure_fl;
      sendingData.wheel_pressure_fr=(int)wheel_pressure_fr;
      sendingData.wheel_pressure_rl=(int)wheel_pressure_rl;
      sendingData.wheel_pressure_rr=(int)wheel_pressure_rr;
      sendingData.tire_temp_fl=(int)tire_temp_fl;
      sendingData.tire_temp_fr=(int)tire_temp_fr;
      sendingData.tire_temp_rl=(int)tire_temp_rl;
      sendingData.tire_temp_rr=(int)tire_temp_rr;
      sendingData.brake_temp_fl=(int)brake_temp_fl;
      sendingData.brake_temp_fr=(int)brake_temp_fr;
      sendingData.brake_temp_rl=(int)brake_temp_rl;
      sendingData.brake_temp_rr=(int)brake_temp_rr;
      sendingData.fuel=(int)fuel;
      sendingData.pit_limiter=(bool)pit_limiter;
      
      sendingData.clock=(int)clock;
      sendingData.current_time=(int)current_time;
      sendingData.last_time=(int)last_time;
      sendingData.best_time=(int)best_time;
      sendingData.tc_level=(int)tc_level;
      sendingData.abs_level=(int)abs_level;
      
      sendingData.rpm_max=(int)rpm_max;
      sendingData.rpm_shift=(int)rpm_shift;

      sendingData.packetId=++packetCount;
      sendingData.sendTime=micros();
      esp_err_t result=esp_now_send(receiverAddress,(uint8_t *)&sendingData,sizeof(sendingData));
      if(result==ESP_OK){M5.Lcd.println("send");}
      else{M5.Lcd.println(result);}
    //only debug
     M5.Lcd.println(packetCount);
  }

}
