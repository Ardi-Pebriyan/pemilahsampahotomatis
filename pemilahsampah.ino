#include <ESP32Servo.h>

// ==========================================
// DEFINISI PIN KOMPONEN (SESUAI HARDWARE)
// ==========================================
const int PIN_PROXIMITY = 13;   // Pin pembagi tegangan sensor proximity (Logam)
const int PIN_SERVO     = 14;   // Pin PWM motor servo SG90
const int PIN_TRIG      = 25;   // Pin Trig sensor ultrasonik HC-SR04
const int PIN_ECHO      = 33;   // Pin Echo sensor ultrasonik HC-SR04

Servo pemilahServo;

// ==========================================
// PENGATURAN SUDUT JUNGKAT-JUNGKIT "V" 
// (Netral disesuaikan ke 110°)
// ==========================================
const int SUDUT_NETRAL    = 110;  // Posisi datar / standby di tengah (sesuai kalibrasi fisik)
const int SUDUT_ORGANIK   = 60;   // Miring ke KIRI (Organik)
const int SUDUT_ANORGANIK = 280;  // Miring curam maksimal ke KANAN (Anorganik)

// Variabel Pengaman Status
bool sedangDiproses = false;

void setup() {
  Serial.begin(115200);

  // Alokasi timer PWM ESP32 agar servo stabil
  ESP32PWM::allocateTimer(0);
  pemilahServo.setPeriodHertz(50); 
  pemilahServo.attach(PIN_SERVO, 500, 2400); // Rentang pulsa aman SG90

  // Konfigurasi Mode Pin I/O
  pinMode(PIN_PROXIMITY, INPUT);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);

  // Set posisi awal jungkat-jungkit di posisi netral baru (110°)
  pemilahServo.write(SUDUT_NETRAL);

  Serial.println("==================================================");
  Serial.println("   SMART TRASH BIN (NETRAL 110°) - SIAP!        ");
  Serial.println("==================================================\n");
}

void loop() {
  // Jika sistem sedang memproses sampah, abaikan pembacaan baru sejenak
  if (sedangDiproses) return;

  // 1. Baca Jarak dari Sensor Ultrasonik
  int jarakSampah = bacaJarakUltrasonik();

  // 2. Jika ada objek mendekat ke lubang (jarak < 10 cm)
  if (jarakSampah > 0 && jarakSampah < 10) {
    sedangDiproses = true;
    
    Serial.println("\n[👋] Objek terdeteksi!");
    Serial.println("[⚖️] Jungkat-jungkit standby di posisi netral (110°)...");
    
    // Pastikan posisi di netral saat sampah masuk
    pemilahServo.write(SUDUT_NETRAL); 
    delay(2000); // Beri waktu 2 detik bagi pengguna menaruh sampah di wadah "V"

    // 3. Deteksi Jenis Sampah menggunakan Sensor Proximity
    int statusLogam = digitalRead(PIN_PROXIMITY);
    
    Serial.println("[🔍] Menganalisis material sampah...");
    delay(1000); // Jeda stabilisasi sensor

    // 4. Logika Pemilahan Bentuk "V"
    if (statusLogam == HIGH) {
      // Kondisi Logam / Anorganik -> Miring curam ke Kanan (175°)
      Serial.println("--------------------------------------------------");
      Serial.println("⚠️  HASIL: Anorganik / Logam! Miring ke KANAN (175°) ");
      Serial.println("--------------------------------------------------");
      
      pemilahServo.write(SUDUT_ANORGANIK);
      delay(2500); // Waktu jeda agar sampah meluncur turun ke kanan
      
    } else {
      // Kondisi Non-Logam / Organik -> Miring ke Kiri (60°)
      Serial.println("--------------------------------------------------");
      Serial.println("🍃 HASIL: Organik! Miring ke KIRI (60°)           ");
      Serial.println("--------------------------------------------------");
      
      pemilahServo.write(SUDUT_ORGANIK);
      delay(2500); // Waktu jeda agar sampah meluncur turun ke kiri
    }

    // 5. Kembalikan jungkat-jungkit ke posisi netral (110°)
    Serial.println("[🔄] Mengembalikan jungkat-jungkit ke posisi netral.\n");
    pemilahServo.write(SUDUT_NETRAL);
    delay(1000); 

    sedangDiproses = false;
  }

  delay(150); 
}

// ==========================================
// FUNGSI PENDUKUNG ULTRASONIK AMAN ERROR
// ==========================================
int bacaJarakUltrasonik() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long durasi = pulseIn(PIN_ECHO, HIGH, 30000); // Timeout 30ms cegah hang
  if (durasi == 0) return 999;

  int jarak = durasi * 0.034 / 2;
  return jarak;
}