# Компоненти симуляції RoomLight

[Схема](../diagram.json) призначена для Wokwi ESP32-S3-DevKitC-1. Нумерація контактів стосується симулятора. Для XIAO ESP32S3 Sense в ЛР2 буде окрема конфігурація.

| Модуль | Підключення | Призначення і перевірка |
|---|---|---|
| InvenSense MPU6050 | 3,3 В, I²C 100 кГц, SDA 8, SCL 9, AD0 = 0 | Адреса 0x68. Запис 0 у PWR_MGMT_1 (0x6B), читання WHO_AM_I (0x75), очікується 0x68. Шість байтів від ACCEL_XOUT_H (0x3B) дають прискорення X/Y/Z у знакових відліках. Діапазон після скидання ±2g. Потік потрібен для аналізу вібрацій кріплення |
| NXP MFRC522 | 3,3 В, SPI2 mode 0, 1 МГц, CS 10 (SDA модуля), MOSI 11, SCK 12, MISO 13 | Індикація піднесеної мітки як додаткового сигналу присутності. VersionReg 0x37, FIFODataReg 0x09, ComIrqReg 0x04. Запит WUPA 0x52, очікуються два байти ATQA. Відповідь перевіряється на наступній ітерації |
| Фоторезистор Wokwi | 3,3 В, AO → GPIO4, ADC1_CH3, 12 біт | За меншої освітленості код зростає. Для перевірки змінити lux. Перетворення в фізичні одиниці в прошивці не виконується |
| PIR Wokwi | 5 В у симуляції, OUT → GPIO5 | Активний високий рівень продовжує таймер присутності. Перевірка через Simulate Motion |
| LCD1602 + PCF8574 | 5 В у симуляції, I²C 0x27, SDA 8, SCL 9 | Два рядки по 16 символів, режими env та imu |
| LED | GPIO6 через 330 Ом | Макет керованої лампи |
| UART0 | TX і RX, 115200 бод | Команди, події й діагностика |
| Logic Analyzer | D0 → 16, D1 → 17, D2 → RX, D3 → 6, D4 → 5 | Період, обробка команди, вхід UART, вихід лампи, рух |

Частота опитування за замовчуванням 50 Гц. Це частота читання з боку ESP32. Власні частоти оновлення датчиків від неї відрізняються. Для віртуальних аналогових модулів конкретна марка чутливого елемента не задана.

## Джерела

- [Карта регістрів MPU-6050](https://invensense.tdk.com/wp-content/uploads/2015/02/MPU-6000-Register-Map1.pdf) та [симуляція MPU6050](https://docs.wokwi.com/parts/wokwi-mpu6050).
- [NXP MFRC522](https://www.nxp.com/docs/en/data-sheet/MFRC522.pdf) та [симуляція RFID](https://docs.wokwi.com/parts/board-mfrc522).
- [LDR](https://docs.wokwi.com/parts/wokwi-photoresistor-sensor), [PIR](https://docs.wokwi.com/parts/wokwi-pir-motion-sensor), [дисплей](https://docs.wokwi.com/parts/wokwi-lcd1602) і [аналізатор](https://docs.wokwi.com/parts/wokwi-logic-analyzer).
