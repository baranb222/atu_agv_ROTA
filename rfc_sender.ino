#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

struct VeriPaketi {
  byte hiz;
  byte yon;
  byte buton;
};

VeriPaketi veri;
// CE: 10, CSN: 8
RF24 radio(10, 8);
const byte address[6] = "00001";

// Motor Pinleri
int ENA = 3; int IN1 = 6; int IN2 = 7;
int IN3 = 4; int IN4 = 5; int ENB = 9;

void setup() {
  Serial.begin(115200);
  pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);

  if (!radio.begin()) {
    Serial.println("nRF24L01 bulunamadi!");
    while (1);
  }
  
  radio.openReadingPipe(1, address);
  radio.setDataRate(RF24_250KBPS); 
  radio.setPALevel(RF24_PA_MIN);   // Verici ile aynı yapıldı (Test için MIN daha iyidir, yan yana iken boğulmaz)
  radio.setAutoAck(false);         
  
  // İŞTE EKSİK OLAN VE SİSTEMİ DURDURAN KOMUT BURASI:
  radio.startListening(); 
  
  Serial.println("Alici Hazir, Dinleniyor...");
}

void loop() {
  if (radio.available()) {
    radio.read(&veri, sizeof(VeriPaketi));

    // --- Skid-Steer Karıştırma Mantığı --
    // 127 merkez (durma) noktasıdır.
    int ileriGeri = map(veri.hiz, 0, 255, -255, 255);
    int sagSol = map(veri.yon, 0, 255, -255, 255);

    // Motor hızlarını hesapla
    int solMotorHiz = ileriGeri + sagSol;
    int sagMotorHiz = ileriGeri - sagSol;

    // Hızları 0-255 arasına sınırla
    solMotorHiz = constrain(solMotorHiz, -255, 255);
    sagMotorHiz = constrain(sagMotorHiz, -255, 255);
    
    motorSur(solMotorHiz, sagMotorHiz);

    // Debug için Seri Porttan izle
    Serial.print("Sol Hiz: "); Serial.print(solMotorHiz);
    Serial.print(" | Sag Hiz: "); Serial.println(sagMotorHiz);

  } else {
    // Güvenlik için: Sinyal koptuğunda motorları durdurmak istersen burayı aktif et
    // motorSur(0, 0); 
  }
}

void motorSur(int solHiz, int sagHiz) {
  // Sol Motor Kontrol
  if (solHiz > 50) { // 50 ölü bölge eşiği
    digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
    analogWrite(ENA, solHiz);
  } else if (solHiz < -50) {
    digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH);
    analogWrite(ENA, abs(solHiz));
  } else {
    analogWrite(ENA, 0);
  }

  // Sağ Motor Kontrol
  if (sagHiz > 50) {
    digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
    analogWrite(ENB, sagHiz);
  } else if (sagHiz < -50) {
    digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH);
    analogWrite(ENB, abs(sagHiz));
  } else {
    analogWrite(ENB, 0);
  }
}