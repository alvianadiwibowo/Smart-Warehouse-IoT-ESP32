# Smart Warehouse Environmental Control (ALT 3)

Prototipe sistem pemantauan lingkungan gudang penyimpanan obat dan otomasi sirkulasi udara berbasis **ESP32**. Sistem ini memantau suhu, kelembapan udara, serta simulasi kadar gas secara *real-time*, mengaktifkan kipas *exhaust* otomatis saat melewati ambang batas aman, mencatat riwayat data ke **MicroSD** dalam format JSON, dan mengirimkan telemetri ke aplikasi **Blynk IoT**.

## Fitur Utama
- **Real-Time Environmental Monitoring:** Pembacaan suhu & kelembapan udara (DHT11) serta simulasi konsentrasi gas (potensiometer ADC).
- **Automated Exhaust Fan Control:** Aktivasi otomatis kipas DC 5V melalui modul *relay active-low* menggunakan logika kondisi OR (`||`):
  - Suhu **> 32°C**, atau
  - Kelembapan **> 70%**, atau
  - Nilai sensor gas **> 3000 ADC**
- **Local JSON Data Logging:** Menyimpan catatan pembacaan sensor setiap **5 detik** ke file `/warehouse_log.txt` pada modul SPI MicroSD.
- **Cloud Telemetry:** Monitoring jarak jauh melalui dashboard mobile **Blynk IoT**.

## Spesifikasi Hardware & Pinout ESP32

| Komponen | Pin ESP32 | Keterangan |
| :--- | :--- | :--- |
| **Sensor DHT11** | `GPIO 4` | Input data suhu & kelembapan |
| **Potentiometer (Gas Sim)** | `GPIO 34` | Input analog (ADC) simulasi sensor gas |
| **Relay 5V (Active-Low)** | `GPIO 26` | Kontrol saklar kipas *exhaust* DC 5V |
| **MicroSD - CS** | `GPIO 5` | Chip Select (SPI) |
| **MicroSD - SCK** | `GPIO 18` | Serial Clock (SPI) |
| **MicroSD - MOSI** | `GPIO 23` | Master Out Slave In (SPI) |
| **MicroSD - MISO** | `GPIO 19` | Master In Slave Out (SPI) |

## Skema Rangkaian
![Skema Rangkaian Smart Warehouse](docs/skema_rangkaian.jpeg)