from pyaccsharedmemory import accSharedMemory
import serial
import time
import random

run=True
simdata={
    "speed":int(0),
    "rpm":int(0),
    "gear":int(0),
    "wheel_pressure_fl":int(0),
    "wheel_pressure_fr":int(0),
    "wheel_pressure_rl":int(0),
    "wheel_pressure_rr":int(0),
    "tire_temp_fl":int(0),
    "tire_temp_fr":int(0),
    "tire_temp_rl":int(0),
    "tire_temp_rr":int(0),
    "brake_temp_fl":int(0),
    "brake_temp_fr":int(0),
    "brake_temp_rl":int(0),
    "brake_temp_rr":int(0),
    "fuel":int(0),
    "pit_limiter":int(0),
    "clock":int(0),
    "current_time":int(0),
    "last_time":int(0),
    "best_time":int(0),
    "tc_level":int(0),
    "abs_level":int(0),
    "rpm_max":int(0),
    "rpm_shift":int(0)
}
def ACC():
    asm=accSharedMemory()
    sm=asm.read_shared_memory()
    simdata["speed"]=int(sm.Physics.speed_kmh) #float to int 
    simdata["rpm"]=sm.Physics.rpm #int
    simdata["gear"]=sm.Physics.gear #int
    simdata["wheel_pressure_fl"]=int(sm.Physics.wheel_pressure.front_left *10) #float to int multi 10 to not lose valu, will calc it on receiver
    simdata["wheel_pressure_fr"]=int(sm.Physics.wheel_pressure.front_right *10) #float to int
    simdata["wheel_pressure_rl"]=int(sm.Physics.wheel_pressure.rear_left *10) #float to int
    simdata["wheel_pressure_rr"]=int(sm.Physics.wheel_pressure.rear_right *10) #float to int
    simdata["tire_temp_fl"]=int(sm.Physics.tyre_core_temp.front_left *10) #float to int
    simdata["tire_temp_fr"]=int(sm.Physics.tyre_core_temp.front_right *10) #float to int
    simdata["tire_temp_rl"]=int(sm.Physics.tyre_core_temp.rear_left *10) #float to int
    simdata["tire_temp_rr"]=int(sm.Physics.tyre_core_temp.rear_right *10) #float to int 
    simdata["brake_temp_fl"]=int(sm.Physics.brake_temp.front_left *10) #float to int
    simdata["brake_temp_fr"]=int(sm.Physics.brake_temp.front_right *10) #float to int
    simdata["brake_temp_rl"]=int(sm.Physics.brake_temp.rear_left *10) #float to int
    simdata["brake_temp_rr"]=int(sm.Physics.brake_temp.rear_right *10) #float to int
    simdata["fuel"]=int(sm.Physics.fuel) #float to int
    simdata["pit_limiter"]=int(sm.Physics.pit_limiter_on) #bool to int
    simdata["clock"]=int(sm.Graphics.clock) #int in seconds
    simdata["current_time"]=sm.Graphics.current_time #int in miliseconds
    simdata["last_time"]=sm.Graphics.last_time #int in miliseconds
    simdata["best_time"]=sm.Graphics.best_time #int in miliseconds
    simdata["tc_level"]=sm.Graphics.tc_level #int
    simdata["abs_level"]=sm.Graphics.abs_level #int
    simdata["rpm_max"]=sm.Static.max_rpm #int
    threshold_rpm=0.85 #threshold for optimal rpm for shift up (might change later for easy set up value)
    simdata["rpm_shift"]=int(simdata["rpm_max"]*threshold_rpm) #int
            
def debug():
    simdata["speed"]=int(random.randint(0,300)) 
    simdata["rpm"]=random.randint(0,8000)
    simdata["gear"]=random.randint(0,8)
    simdata["wheel_pressure_fl"]=int(random.randint(0,200)) 
    simdata["wheel_pressure_fr"]=int(random.randint(0,200)) 
    simdata["wheel_pressure_rl"]=int(random.randint(0,200)) 
    simdata["wheel_pressure_rr"]=int(random.randint(0,200))
    simdata["tire_temp_fl"]=int(random.randint(0,900)) 
    simdata["tire_temp_fr"]=int(random.randint(0,900)) 
    simdata["tire_temp_rl"]=int(random.randint(0,900)) 
    simdata["tire_temp_rr"]=int(random.randint(0,900)) 
    simdata["brake_temp_fl"]=int(random.randint(0,900)) 
    simdata["brake_temp_fr"]=int(random.randint(0,900)) 
    simdata["brake_temp_rl"]=int(random.randint(0,900)) 
    simdata["brake_temp_rr"]=int(random.randint(0,900)) 
    simdata["fuel"]=int(random.randint(0,120)) 
    simdata["pit_limiter"]=int(random.randint(0,1)) 
    simdata["clock"]=int(random.randint(0,10800)) 
    simdata["current_time"]=random.randint(0,600000)
    simdata["last_time"]=random.randint(0,600000)
    simdata["best_time"]=random.randint(0,600000) 
    simdata["tc_level"]=random.randint(0,10)
    simdata["abs_level"]=random.randint(0,10)
    simdata["rpm_max"]=8000
    threshold_rpm=0.85 
    simdata["rpm_shift"]=int(simdata["rpm_max"]*threshold_rpm) #int

while run:
    print("opcje:\n1. assetto corsa\n2. debug random values\n3. wyjście")
    char=input()
    if(char=='1'):
        ser=serial.Serial('COM9',115200) #port COM is to change
        while run:
            ACC()
            data=f"{simdata['speed']},{simdata['rpm']},{simdata['gear']},{simdata['wheel_pressure_fl']},{simdata['wheel_pressure_fr']},{simdata['wheel_pressure_rl']},{simdata['wheel_pressure_rr']},{simdata['tire_temp_fl']},{simdata['tire_temp_fr']},{simdata['tire_temp_rl']},{simdata['tire_temp_rr']},{simdata['brake_temp_fl']},{simdata['brake_temp_fr']},{simdata['brake_temp_rl']},{simdata['brake_temp_rr']},{simdata['fuel']},{simdata['pit_limiter']},{simdata['tc_level']},{simdata['abs_level']},{simdata['rpm_max']},{simdata['rpm_shift']},{simdata['clock']},{simdata['current_time']},{simdata['last_time']},{simdata['best_time']}\n"            
            ser.write(data.encode('utf-8')) #here sends through serial to com port which will be ESP32
            
            time.sleep(0.016) #refresh every 20 Hz
    if(char=='2'):
        ser=serial.Serial('COM9',115200) #port COM is to change
        while run:
            debug()
            data=f"{simdata['speed']},{simdata['rpm']},{simdata['gear']},{simdata['wheel_pressure_fl']},{simdata['wheel_pressure_fr']},{simdata['wheel_pressure_rl']},{simdata['wheel_pressure_rr']},{simdata['tire_temp_fl']},{simdata['tire_temp_fr']},{simdata['tire_temp_rl']},{simdata['tire_temp_rr']},{simdata['brake_temp_fl']},{simdata['brake_temp_fr']},{simdata['brake_temp_rl']},{simdata['brake_temp_rr']},{simdata['fuel']},{simdata['pit_limiter']},{simdata['tc_level']},{simdata['abs_level']},{simdata['rpm_max']},{simdata['rpm_shift']},{simdata['clock']},{simdata['current_time']},{simdata['last_time']},{simdata['best_time']}\n"            
            ser.write(data.encode('utf-8')) #here sends through serial to com port which will be ESP32
            
            time.sleep(0.016) #refresh every 20 Hz
    if(char=='3'):
        run=False
    else:
        print("podaj istniejącą opcje")
