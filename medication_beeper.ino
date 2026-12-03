//library
#include <HX711_ADC.h>
#include <math.h>

//Setting up the spots of connection for each load cell and the micro speaker on the Arduino.
const int BUZZER_PIN=8;
const int DOUT_1 = 2; const int SCK_1 = 3;
const int DOUT_2 = 4; const int SCK_2 = 5;
const int DOUT_3 = 6; const int SCK_3 = 7;

//Base values for the load cells
const float LOAD1 = 700.0;
const float LOAD2 = 700.0;
const float LOAD3 = 700.0;

/*"WEIGHT" represents the lowest weight of the intended detected object.
WEIGHT is currently set to a low placeholder variable for testing*/
const float WEIGHT = 2.0;
const float CHANGE_THRESHOLD = WEIGHT * 0.5;

/*Setting the variable for the freqency when an object is added or when an object is removed.
Also setting the duration of the beeps and pauses between beeps*/
const int freq_added = 2000;
const int freq_removed = freq_added * 0.25;
const int beepdur = 200;
const int beepause = beepdur * 0.25;

//startup time of 3 seconds and a 1 second variable for reading the weight
const int startup = 3000;
const int printerval = 1000;

//Recognizing the cells connected to the correct spots
HX711_ADC Cell1 (2,3);
HX711_ADC Cell2 (4,5);
HX711_ADC Cell3 (6,7);

//This structure contains every variable regarding the Load cells' readings
struct State{
  float prev_weight;
  bool bot_on;
  unsigned long prev_change;
  bool first_read;
  bool waiting;
};

//Establishing structures for each of the load cells
State C1;
State C2;
State C3;

//This is the function for calling a beep, with an input of the variable for the sound frequency. It automatically induces the set delay period.
void bep(int freq) {
  tone(8,freq,beepdur);
  delay(beepause);
}

//This function determines if a significant change has occured for the input cell and produces a buzzer if appropriate conditions are met
void ifchange(HX711_ADC & cell, State & c, int buzzno){
  //This first conditional is for the very first reading to establish a baseline reading
  if (c.first_read == false && c.waiting == false){
    c.prev_weight = cell.getData();
    c.first_read = true;
    c.prev_change = millis();
    return;
  }
  //This conditional occurs if the cell is in the "waiting" status.
  //If the change does not correspond to a bottle being placed on or off, then no beep is played.
  if (c.waiting == true){
    if (millis()-c.prev_change >= printerval){
      c.prev_change = millis();
      float next = cell.getData();
      float change = next - c.prev_weight;
      if (fabs(change) >= CHANGE_THRESHOLD){
        if (change > 0){
            if (c.bot_on == false){
              Serial.print("Beep count: ");
              Serial.println(buzzno);
              for (int i = 0; i < buzzno; i++){
                Serial.println(i);
                bep(freq_added);
                delay (beepdur + beepause);
              }
              c.bot_on = true;
            }
          }
        else if (change < 0){
          if (c.bot_on == true){
            Serial.print("Beep count: ");
            Serial.println(buzzno);
            for (int i = 0; i < buzzno; i++){
              Serial.println(i);
              bep(freq_removed);
              delay (beepdur + beepause);
              }
            c.bot_on = false;
          }
        }
        c.waiting = false;
      }
      else{
        c.waiting = false;
      }
      c.prev_weight = next;
    }
  }
  //This conditional occurs if there has been no change detected. It attempts to detect a change and then sets the cell to "waiting" status
  //The "waiting" status is an extra check in order to filter out noise. 
  else if (c.waiting == false){
    if (millis()-c.prev_change >= printerval){
      float next = cell.getData();
      float change= next - c.prev_weight; 
      if (fabs(change) >= CHANGE_THRESHOLD){
        c.waiting = true;
      }
      c.prev_change = millis();
    }
  }
}
//setup function. runs a setup and sets variables
void setup() {  

  pinMode (8, OUTPUT);

  Cell1.begin();
  Cell2.begin();
  Cell3.begin();
//serial.begin is just so that the arduino will print results, which is for troubleshooting.
  Serial.begin(115200);

  Cell1.setCalFactor(LOAD1);
  Cell2.setCalFactor(LOAD2);
  Cell3.setCalFactor(LOAD3);

  Cell1.startMultiple(startup, true);
  Cell2.startMultiple(startup, true);
  Cell3.startMultiple(startup, true);

  C1.bot_on = false;
  C2.bot_on = false;
  C3.bot_on = false;

  C1.first_read = false;
  C2.first_read = false;
  C3.first_read = false;

  C1.waiting = false;
  C2.waiting = false;
  C3.waiting = false;
}

//These commands will continuously run until the arduino is unplugged. 
void loop() {
  Cell1.update();
  Cell2.update();
  Cell3.update();
  ifchange(Cell1, C1, 1);
  ifchange(Cell2, C2, 2);
  ifchange(Cell3, C3, 3);
}