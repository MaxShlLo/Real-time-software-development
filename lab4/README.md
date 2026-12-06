# Лабораторна робота №4 — GTest, GMock та rtest

Місце зберігання: `C:/Study/Розробки ПЗ СРЧ/lab4`.
Реалізація для ROS 2 Jazzy написана за завданнями методички. Вона містить один пакет `lab4_testing`, два звичайні вузли та чотири тестові програми.

## Що відкривати

- `КВ-31 Шило Максим РПЗСРЧ4.docx` — звіт без таблиць, із 9 місцями для власних скріншотів та відповідями на всі 5 контрольних питань.
- `Інструкція — команди та скріншоти.txt` — усі команди в порядку демонстрації, що вони перевіряють та який результат фотографувати.
- `ros2_ws/src/lab4_testing` — вихідний код і тести.
- `ros2_ws/results` — журнали виконаної перевірки.

Методичка та попередні лабораторні збережені без змін. У звіті немає підставлених чужих скріншотів: місця заповнюються після власного запуску.

## Швидкий запуск

PowerShell із відкритим Docker Desktop:

```powershell
Set-Location -LiteralPath 'C:/Study/Розробки ПЗ СРЧ/lab4'
docker build -t ros2_lab4_image .
docker run -it --rm --name ros2_lab4_screens -e ROS_DOMAIN_ID=44 --mount "type=bind,source=$($PWD.Path)/ros2_ws,target=/ros2_ws" ros2_lab4_image
```

Bash контейнера, для повної збірки та всіх тестів:

```bash
bash /ros2_ws/tools/run_tests.sh
```

Для додаткової перевірки справжніх тем та сервісу:

```bash
source /ros2_ws/install/setup.bash
python3 /ros2_ws/tools/verify_runtime.py
```

Для скріншотів використовуй окрему інструкцію. Основні тести й додаткова перевірка запускаються в одному терміналі; вони самі створюють потрібні вузли та завершують процеси.

Образ Docker зберігається після завершення. Контейнер із `--rm` видаляється після виходу з головного Bash. Підключена папка `ros2_ws` лишається у Windows, тому код, збірка та результати не губляться. Наступного разу достатньо `docker run`. До вже працюючого контейнера підключайся через `docker exec -it ros2_lab4_screens /entrypoint.sh bash`.

## Головні файли

`include/lab4_testing/low_pass_filter.hpp`, `src/low_pass_filter.cpp`: клас `LowPassFilter`. Конструктор перевіряє коефіцієнт `alpha`; `apply()` перевіряє масив і обчислює `y[k] = alpha*x[k] + (1-alpha)*y[k-1]`, починаючи з `y[0]=x[0]`. За замовчуванням alpha=0.25. Кожен масив обробляється як незалежний запис.

`include/lab4_testing/filter_node.hpp`, `src/filter_node.cpp`: вузол `FilterNode` підписується на `raw_data` (`std_msgs/msg/Float64MultiArray`), обробляє дані й публікує `filtered_data` того самого типу. В root namespace це `/raw_data` та `/filtered_data`. `src/filter_main.cpp` — ініціалізація ROS та запуск executor через `rclcpp::spin`.

`include/lab4_testing/hardware_logger.hpp`: абстрактний інтерфейс `HardwareLogger` із `logCriticalFault(reason, voltage)` та `setStatusLed(color_code)`. `GREEN=1`, `RED=2`.

`include/lab4_testing/battery_monitor.hpp`, `src/battery_monitor.cpp`: вузол `BatteryMonitor`. `on_voltage()` перевіряє Float32 у `battery_voltage`; `enter_fault()` один раз фіксує аварію, записує причину, вмикає RED та публікує true; `on_watchdog()` рахує пропущені тіки; `on_reset()` перевіряє можливість скидання; `publish_stop()` надсилає Bool у `emergency_stop`. Сервіс `reset_fault` має тип `std_srvs/srv/Trigger`.

`src/battery_main.cpp`: консольний адаптер інтерфейсу обладнання та звичайний запуск вузла. Він друкує причину аварії й LED=GREEN/RED; фізична батарея або світлодіод для лабораторної не потрібні.

`test/test_low_pass_filter.cpp`: 6 звичайних TEST із математичним алгоритмом.

`test/test_filter_death.cpp`: 3 EXPECT_DEATH для порожнього масиву, NaN та infinity. Увесь цей виконуваний файл не ініціалізує ROS, а CTest задає режим `threadsafe`.

`test/test_filter_node.cpp`: 2 TEST_F із справжніми видавцем і підписником. `SetUp()` ініціалізує ROS і створює вузли; `TearDown()` звільняє їх і вимикає контекст. Очікування з’єднань та результату має верхню межу 5 с. Кожен сценарій використовує приватний namespace, CTest додатково задає ROS_DOMAIN_ID=144.

`test/mock_hardware_logger.hpp`: клас `MockHardwareLogger` із двома MOCK_METHOD. У тестах використано `StrictMock`, що виявляє неочікувані виклики обладнання.

`test/test_battery_monitor.cpp`: 8 TEST_F. `rtest::findSubscription`, `findPublisher`, `findTimers` і `findService` знаходять створені вузлом компоненти. `handle_message()` вводить вимірювання у callback, `execute_callback(nullptr)` вручну викликає таймер, `handle_request()` викликає сервіс. `EXPECT_CALL` перевіряє апаратні виклики, публікації та відповідь сервісу. Для кожного тесту задається свій домен 150–157.

`test/test_main.cpp`: `InitGoogleMock()` та `RUN_ALL_TESTS()`. ROS-контекстом керує фікстура кожного тесту.

`CMakeLists.txt`: збірка двох вузлів та чотирьох тестових програм через `ament_add_gtest` і `ament_add_gmock`. Файл `battery_monitor.cpp` компілюється окремо для звичайної бібліотеки та для rtest. Підміни rtest не потрапляють у звичайний виконуваний вузол.

`package.xml`: залежності та опис пакета. `Dockerfile`, `entrypoint.sh`: відтворюване середовище й підключення ROS. `tools/run_tests.sh`: локальний CI зі збереженням журналів та ненульовим кодом при відмові. `tools/verify_runtime.py`: автоматична перевірка двох звичайних вузлів через реальні теми та сервіс.

## Прийняті правила

Поріг низької напруги — 10.5 В (`low_voltage`), watchdog — 3 пропущені тіки (`timeout_ticks`) з періодом 1 с. Методичка задає приклади 12.4/9.8/12.0 В і частоту 1 Гц, а конкретний поріг і кількість пропусків залишає реалізації. Watchdog відраховує тіки: час від довільного моменту надходження останнього вимірювання залежить від фази таймера.

Аварія фіксується до скидання. Нормальне вимірювання саме по собі не вимикає emergency_stop. Для успішного reset потрібна свіжа скінченна напруга не нижче порогу. Прострочені/відсутні дані або низька напруга дають success=false. Повторні вимірювання чи тіки в уже зафіксованій аварії не дублюють logCriticalFault.

Порожній або нескінченний/NaN масив фільтра спричиняє явний abort() — це навчальна політика для EXPECT_DEATH. Для неправильного alpha використано звичайний виняток і EXPECT_THROW. Такі дві перевірки мають різний зміст: перехоплений C++ виняток сам по собі не є death-тестом.

rtest усе одно потребує контексту ROS. Він підміняє компоненти при компіляції тестового вихідного коду, тому не слід лінкувати тест із уже зібраною звичайною бібліотекою вузла. У пакеті це враховано.

Пакет rtest 0.2.5 для Jazzy підключає системний GMock у `rtest_common`. Звичайний виклик ament може додати ще vendor-копію та спричинити аварію вже після PASSED. У CMake використано `ament_find_gmock`, узгоджене `GMOCK_LIBRARIES=rtest::rtest_common`, `SKIP_LINKING_MAIN_LIBRARIES` та власний main. Тести завершуються з кодом 0; `_Exit` чи ігнорування аварії не застосовуються.

## Що перевірено

6 грудня 2026 року в Docker із ROS 2 Jazzy / rtest 0.2.5:

- успішна збірка пакета та двох виконуваних вузлів;
- 19 перевірок GTest/GMock у 4 тестових цілях;
- повний серійний запуск colcon та паралельний запуск CTest із -j4;
- локальний CI-сценарій `run_tests.sh`;
- 5 додаткових сценаріїв через звичайні ROS-вузли: фільтр, штатна напруга, занижена напруга, reset і watchdog.

`colcon test-result --verbose` показує 23 tests, 0 errors, 0 failures, 0 skipped: 19 перевірок плюс 4 службові записи CTest. Основні журнали: `results/build.log`, `tests.log`, `test-result.log`, `parallel-tests.log`, `runtime.log`; журнали звичайних вузлів і summary.json — у `results/runtime`.

## Джерела для інструментів

- Методичка до ЛР4 у цій папці — перелік вимог і контрольних питань.
- [GoogleTest / GoogleMock](https://google.github.io/googletest/) — макроси та фікстури.
- [rtest](https://github.com/Beam-and-Spyrosoft/rtest) і [документація](https://rtest.readthedocs.io/en/latest/) — підміна ROS-компонентів і правила збірки. Пояснення конфлікту двох копій GMock наведене також у README бібліотеки.
