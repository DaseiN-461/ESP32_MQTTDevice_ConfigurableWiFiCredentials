/*
 * use HUM_read() to read the sensor
 * The global variables HUM, TMP and DEW to get the readings
 */


#include <Wire.h>                //enable I2C.
#define ezo_hum_addr 0x6F
#define AIR_SENSOR_ENABLE             true
#define SDA_PIN 13
#define SCL_PIN 14

char Humidity_data[25];          //we make a 2-byte character array to hold incoming data from the Humidity sensor.
byte in_char = 0;                //used as a 1 byte buffer to store inbound bytes from the Humidity  sensor.
byte i = 0;  

char *HUM;                       //char pointer used in string parsing.
char *TMP;                       //char pointer used in string parsing.
char *NUL;                       //char pointer used in string parsing (the sensor outputs some text that we don't need).
char *DEW;                       //char pointer used in string parsing.

float HUM_float;                 //float var used to hold the float value of the humidity.
float TMP_float;                 //float var used to hold the float value of the temperatur.
float DEW_float;                 //float var used to hold the float value of the dew point.

void HUM_read(){
  // Enviar comando de lectura "R"
  Wire.beginTransmission(ezo_hum_addr);
  Wire.write('R');
  Wire.endTransmission();

  delay(1000); // Esperar tiempo de procesamiento
  
  // Solicitar hasta 32 bytes de datos
  Wire.requestFrom(ezo_hum_addr, 32);
  if (Wire.available()) {
    Wire.read(); // <-- descartar este primer byte
  }
  while (Wire.available()) {
    in_char = Wire.read();                //receive a byte.
    Humidity_data[i] = in_char;           //load this byte into our array.
    i += 1;                               //incur the counter for the array element.
    if (in_char == 0) {                   //if we see that we have been sent a null command.
      i = 0;                              //reset the counter i to 0.
      break;                              //exit the while loop.
    }
  }

  HUM = strtok(Humidity_data, ",");         //let's pars the string at each comma.
  TMP = strtok(NULL, ",");                  //let's pars the string at each comma.
  NUL = strtok(NULL, ",");                  //let's pars the string at each comma (the sensor outputs the word "DEW" in the string, we dont need it.
  DEW = strtok(NULL, ",");    
}
