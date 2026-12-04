# Projekt-i-implementacja-bezprzewodowego-systemu-telemetrii-IoT-dla-symulatora-wy-cigowego
Projekt i implementacja bezprzewodowego systemu telemetrii IoT dla symulatora wyścigowego  

Dash.hmi - interfejs nextion NX3224T028   
Dash.tft - skompilowany interfejs nextion NX3224T028   
receiver.ino - kod odbiornika pod ESP32-S3-touch-lcd-2  
simData.py - kod programu pobierający dane z assetto corsa competizione  
transmitter.ino - kod nadajnika pod m5stack cardputer  

biblioteki:  
pyaccsharedmemory - https://pypi.org/project/pyaccsharedmemory/  
Adafruit_NeoPixel  
Arduino_GFX_Library  
M5Cardputer
esp_now  
