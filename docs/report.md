# ЛР1. RoomLight на ESP32-S3

[Звіт у PDF](report.pdf) · [Редагований Word](report.docx) · [Схема](screenshots/wiring.png) · [Гістограми](screenshots/hist.png)

Для повторної перевірки запустіть із кореня проєкту на Python 3:

~~~sh
python tools/timing.py docs/data/50Hz.vcd --skip-ms 1000
python tools/latency.py docs/data/50Hz.vcd
python tools/timing.py docs/data/switch.vcd --skip-ms 84000 --hz 100
~~~

| Метрика | Ціль | Виміряно |
|---|---|---|
| Джиттер 50 Гц | ≤ 5 % | 2,512 % (4047 інтервалів) |
| Реакція stats | ≤ 100 мс | 15,672 мс, максимум трьох |
| Вільна heap | ≥ 30 % | 90,68 % |
| Стек sensorTask | ≥ 20 % | 69,63 % |
| Стек cmdTask | ≥ 20 % | 50,72 % |
| Стек displayTask | ≥ 20 % | 61,04 % |

[Витяг UART](data/50Hz-stats.txt) зроблено через 74,136 с. [Другий запис](data/switch.vcd) містить зміну режиму на 100 Гц, для аналізу береться відрізок від 84 с від початку симуляції. Скріншоти LCD зроблено при повторному запуску.

Відкрийте [logic.html](data/logic.html) локально в браузері. Список дозволяє перемикати фрагменти запису між найдовшим періодом D0 та реакцією на stats. Канал D2 відповідає UART RX, D1 — імпульсу обробки команди.

Використання Codex описано у звіті. Перед здачею заповніть позначені поля у Word та оновіть PDF.
