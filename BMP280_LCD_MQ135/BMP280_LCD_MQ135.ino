#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <SPI.h>
#include <Adafruit_BMP280.h>
#include <SD.h>

//MG811
#include "CO2Sensor.h"


#define SD_CS_PIN 53     // Chip Select para módulo SD

#define botonPin 12
#define ledPin 10

bool estadoboton=false;
unsigned long ultimapulsacion=0;
bool recording = false;

//MQ-135
const int MQ_1 = A7; //CO2 MQ-135 1
const int MQ_2 = A6; //CO2 MQ-135 2
const int MQ_3 = A5; //CO MQ-7 3
//const int MQ_4 = A4; //CO2 MQ-135 4
const int RL = 20; // La resistencia de carga
const int RLCO=10;
const int V = 5; //Voltaje
const float aire_limpio_relacion = 3.6 ; //Tomado de la grafica del Datasheet del MQ-135

//MG811
CO2Sensor co2Sensor(A4, 0.99, 100);

// Configuración LCD (0x27 o 0x3F)
#define LCD_ADDRESS 0x27
#define LCD_COLUMNAS 20
#define LCD_FILAS 4

// Configuración multiplexor TCA9548A
#define TCAADDR 0x70

// Objetos para los sensores
Adafruit_BME280 bme1; // Canal 0
Adafruit_BME280 bme2; // Canal 1
Adafruit_BME280 bme3; // Canal 2

// Objeto LCD
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNAS, LCD_FILAS);

// Variables para los sensores
float temp1, hum1, pres1;
float temp2, hum2, pres2;
float temp3, hum3, pres3;

File dataFile; //Variable para almacenar datos SD
RTC_DS3231 rtc;

// Control de tiempos
unsigned long previoLCD = 0;
unsigned long previoSD = 0;
const int intervaloLCD = 2000;  // 2 segundos para LCD
const int intervaloSD = 1000;    // 1 segundo para SD
bool mostrar = true;         // Alternar entre temp/hum en LCD

void selectTCAChannel(uint8_t channel) {
  if (channel > 7) return;
  Wire.beginTransmission(TCAADDR);
  Wire.write(1 << channel);
  Wire.endTransmission();
}

void setup() {
  Wire.begin();
   //MG811
  co2Sensor.calibrate();

    //MQ-135  
  pinMode(A7, INPUT); //CO2 MQ-135 1
  pinMode(A6, INPUT); //CO2 MQ-135 2
  pinMode(A5, INPUT); //CO2 MQ-135 3
  //pinMode(A4, INPUT); //CO2 MQ-135 4

  pinMode(botonPin, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);

  digitalWrite(ledPin,LOW);
  
  // Inicializar LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(4, 0);
  lcd.print("INICIALIZANDO");
  lcd.setCursor(7, 1);
  lcd.print("SISTEMA");
  lcd.setCursor(9, 2);
  lcd.print("DE");
  lcd.setCursor(6, 3);
  lcd.print("MONITOREO");
  delay(3000);
  lcd.clear();
  
  // Inicializar Sensor 1
  selectTCAChannel(0);
  if (!bme1.begin(0x76)) {
    lcd.print("Error Sensor 1");
    delay(1000);
    lcd.clear();
  }
  
  // Inicializar Sensor 2
  selectTCAChannel(1);
  if (!bme2.begin(0x76)) {
    lcd.print("Error Sensor 2");
    delay(1000);
    lcd.clear();
  }
  
  // Inicializar Sensor 3
  selectTCAChannel(2);
  if (!bme3.begin(0x76)) {
    lcd.print("Error Sensor 3");
    delay(1000);
    lcd.clear();
  }

  // Iniciar RTC
  if (!rtc.begin()) {
    lcd.print("Error RTC");
    delay(1000);
    lcd.clear();
  }

    // Iniciar tarjeta SD
  if (!SD.begin(SD_CS_PIN)) {
    lcd.print("Error SD");
    delay(1000);
    lcd.clear();
  }
  
lcd.clear();
}

void loop() {

unsigned long actual = millis();

  // Leer datos del Sensor 1
  selectTCAChannel(0);
  temp1 = bme1.readTemperature();
  hum1 = bme1.readHumidity();
  pres1 = bme1.readPressure() / 100.0F;
  
  // Leer datos del Sensor 2
  selectTCAChannel(1);
  temp2 = bme2.readTemperature();
  hum2 = bme2.readHumidity();
  pres2 = bme2.readPressure() / 100.0F;
  
  // Leer datos del Sensor 3
  selectTCAChannel(2);
  temp3 = bme3.readTemperature();
  hum3 = bme3.readHumidity();
  pres3 = bme3.readPressure() / 100.0F;

  // MQ-135-leer datos
float An_CO2_1= analogRead(MQ_1);//Lemos la salida analógica  del MQ
float voltaje_gas_1 = An_CO2_1 * (V / 1023.0); //Convertimos la lectura en un valor de voltaje
float Rs_1=RL*((V-voltaje_gas_1)/voltaje_gas_1);  //Calculamos Rs con un RL de 20k
float Ro_1=Rs_1/aire_limpio_relacion;

float An_CO2_2= analogRead(MQ_2);//Lemos la salida analógica  del MQ
float voltaje_gas_2 = An_CO2_2 * (V / 1023.0); //Convertimos la lectura en un valor de voltaje
float Rs_2=RL*((V-voltaje_gas_2)/voltaje_gas_2);  //Calculamos Rs con un RL de 20k
float Ro_2=Rs_2/aire_limpio_relacion;

float An_CO_3= analogRead(MQ_3);//Lemos la salida analógica  del MQ
float voltaje_gas_3 = An_CO_3 * (V / 1023.0); //Convertimos la lectura en un valor de voltaje
float Rs_3=RLCO*((V-voltaje_gas_3)/voltaje_gas_3);  //Calculamos Rs con un RL de 20k
float Ro_3=Rs_3/aire_limpio_relacion;


int ppm_CO2_4 = co2Sensor.read();


// Obtener fecha y hora completa
  DateTime fecha = rtc.now();      // funcion que devuelve fecha y horario en formato
  String year = String(fecha.year());
  String mes = String(fecha.month());
  String dia= String(fecha.day());
  String hora = String(fecha.hour());
  String minuto = String(fecha.minute());
  String segundo = String(fecha.second());

  // --- Mostrar en LCD cada 2 segundos (alternando) ---
  if (actual - previoLCD >= intervaloLCD) {
    previoLCD = actual;
    
    lcd.clear();
    if (mostrar) {

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("T(C)   Hum    P(Hpa)");
  
       // Módulo 1
       lcd.setCursor(0, 1);
       lcd.print(temp1, 1);
       lcd.setCursor(7, 1);
       lcd.print(hum1, 1);
       lcd.setCursor(14, 1);
       lcd.print(pres1, 1);
  
       // Módulo 2
       lcd.setCursor(0, 2);
       lcd.print(temp2, 1);
       lcd.setCursor(7, 2);
       lcd.print(hum2, 1);
       lcd.setCursor(14, 2);
       lcd.print(pres2, 1);
  
       // Módulo 3
       lcd.setCursor(0, 3);
       lcd.print(temp3, 1);
       lcd.setCursor(7, 3);
       lcd.print(hum3, 1);
       lcd.setCursor(14, 3);
       lcd.print(pres3, 1);
      
    } else {
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("An_1:");
        lcd.setCursor(5,0);
        lcd.print(An_CO2_1);
        lcd.setCursor(10,0);
        lcd.print("Ro_1:");
        lcd.setCursor(15,0);
        lcd.print(Ro_1);

        lcd.setCursor(0,1);
        lcd.print("An_2:");
        lcd.setCursor(5,1);
        lcd.print(An_CO2_2);
        lcd.setCursor(10,1);
        lcd.print("Ro_2:");
        lcd.setCursor(15,1);
        lcd.print(Ro_2);

        lcd.setCursor(0,2);
        lcd.print("An_3:");
        lcd.setCursor(5,2);
        lcd.print(An_CO_3);
        lcd.setCursor(10,2);
        lcd.print("Ro_3:");
        lcd.setCursor(15,2);
        lcd.print(Ro_3);
        
        lcd.setCursor(0,3);
        lcd.print("CO2_4:");
        lcd.setCursor(6,3);
        lcd.print( ppm_CO2_4);
        lcd.setCursor(13,3);
        lcd.print("PPM");

    }
    mostrar = !mostrar;  // Alternar
  }
  
  estadoboton=digitalRead(botonPin);
  if (estadoboton == LOW && (millis()-ultimapulsacion)>200) {
    recording = !recording;          // Cambia el estado del LED
    dataFile = SD.open("DATOS.txt", FILE_WRITE);
    dataFile.println("AÑO/MES/DIA/HORA/MINUTO/SEGUNDO TEMP1/TEMP2/TEMP3  HUM1/HUM2/HUM3  PRES1/PRES2/PRES3  An1/An2/An3  Ro1/Ro2/Ro3/ppm");
    dataFile.close();
    ultimapulsacion=millis();
  }
    
  if(recording){
    digitalWrite(ledPin, HIGH);
  if (actual - previoSD >= intervaloSD) {
    previoSD = actual;
    dataFile = SD.open("DATOS.txt", FILE_WRITE);
  if (dataFile) {
    dataFile.print(year);
    dataFile.print(",");
    dataFile.print(mes);
    dataFile.print(",");
    dataFile.print(dia);
    dataFile.print(",");
    dataFile.print(hora);
    dataFile.print(",");
    dataFile.print(minuto);
    dataFile.print(",");
    dataFile.print(segundo);
    dataFile.print(",");
    dataFile.print(temp1);
    dataFile.print(",");
    dataFile.print(temp2);
    dataFile.print(",");
    dataFile.print(temp3);
    dataFile.print(",");
    dataFile.print(hum1);
    dataFile.print(",");
    dataFile.print(hum2);
    dataFile.print(",");
    dataFile.print(hum3);
    dataFile.print(",");
    dataFile.print(pres1);
    dataFile.print(",");
    dataFile.print(pres2);
    dataFile.print(",");
    dataFile.print(pres3);
    dataFile.print (",");
    dataFile.print(An_CO2_1);
    dataFile.print (",");
    dataFile.print(An_CO2_2);
    dataFile.print (",");
    dataFile.print(An_CO_3);
    dataFile.print (",");
    dataFile.print(Ro_1);
    dataFile.print (",");
    dataFile.print(Ro_2);
    dataFile.print (",");
    dataFile.print(Ro_3);
    dataFile.print (",");
    dataFile.println(ppm_CO2_4);
    dataFile.close();
    }
      }
  }else{
    digitalWrite(ledPin, LOW);
    dataFile.close();
  }
}
