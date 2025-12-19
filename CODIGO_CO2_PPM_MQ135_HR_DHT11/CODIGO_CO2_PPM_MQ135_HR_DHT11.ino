// Incluimos librería
#include <DHT.h>

////////////////////////////// SENSOR CO2  /////////////////////////////////////////////
const int V = 5;
const int RL = 1 ; //Valor en sensor,
float RS;
float R0=1.63; ///18.035
float Valor_sensor;
float voltaje_CO2;
float LOG10_PPM;
float PPM;
////////////////////////////// SENSOR CO2  /////////////////////////////////////////////

////////////////////////////// PANTALLA  ///////////////////////////////////////////////
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
LiquidCrystal_I2C lcd(0x27, 16, 2); //(Direccion,tamano largo,tamano alto
////////////////////////////// PANTALLA  ///////////////////////////////////////////////

////////////////////////////// SENSOR HUMEDAD  /////////////////////////////////////////
// Pin digital donde se conecta el sensor 2
#define DHTPIN 4
// Tipo de sensor
#define DHTTYPE DHT11
// Inicializamos los sensores DHT11
DHT dht(DHTPIN, DHTTYPE);
////////////////////////////// SENSOR HUMEDAD  /////////////////////////////////////////




void setup() {
// Inicializamos comunicación serie
Serial.begin(9600);

////////////////////////////// SENSOR HUMEDAD  /////////////////////////////////////////
// Inicio de los sensores DHT
dht.begin();
////////////////////////////// SENSOR HUMEDAD  /////////////////////////////////////////

////////////////////////////// SENSOR CO2  /////////////////////////////////////////////
pinMode(A3, INPUT); //CO2 MQ-135
////////////////////////////// SENSOR CO2  /////////////////////////////////////////////

////////////////////////////// PANTALLA  ///////////////////////////////////////////////
lcd.init(); //Inicio-Encendido
lcd.backlight(); //Encender luz o brillo
lcd.setCursor(0,0);  
lcd.print("CO2 PPM");
lcd.setCursor(10,0);
lcd.print("HR %");
////////////////////////////// PANTALLA  ///////////////////////////////////////////////
}

void loop() {
// 0.1 segundos entre cada medición
delay(100);

////////////////////////////// SENSOR HUMEDAD  /////////////////////////////////////////
// Leemos la humedad relativa del sensor 1
 float h1 = dht.readHumidity();
// Comprobamos si ha ocurrido algún error en la lectura del sensor
  if (isnan(h1)) {
    Serial.println("Error obteniendo los datos del sensor DHT11");
    return;}
////////////////////////////// SENSOR HUMEDAD  /////////////////////////////////////////

////////////////////////////// SENSOR CO2  /////////////////////////////////////////////
//Codigo de sensor MQ-15
for(int x = 0 ; x < 500 ; x++) //Iniciar bucle for
{ Valor_sensor = Valor_sensor + analogRead(A3); delay(2);} //Agregar valores analógicos del sensor 500 veces 
Valor_sensor = Valor_sensor/500.0; //Valor promedio de las 500 mediciones
voltaje_CO2 = Valor_sensor * (V / 1023.0); //Convertimos la lectura en un valor de voltaje
RS= ((V*RL)/voltaje_CO2)-RL ;
LOG10_PPM =-2.8805*log10(RS/R0)+2.0436;
PPM=pow(10,LOG10_PPM);

////////////////////////////// SENSOR CO2  /////////////////////////////////////////////

////////////////////////////// PANTALLA  ///////////////////////////////////////////////
  lcd.setCursor(0,1);
  lcd.print(PPM);
  lcd.setCursor(10,1);
  lcd.print(h1);
  delay(100);
////////////////////////////// PANTALLA  ///////////////////////////////////////////////


Serial.print(PPM);
Serial.print(",");
Serial.print(h1);
Serial.print(",");
Serial.print(RS);
Serial.println();




}
