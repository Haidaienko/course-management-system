# Система управління навчальними курсами (Варіант 6)

Консольний застосунок на C++20 для обліку навчальних курсів, реєстрації слухачів, контролю наповнюваності груп, управління життєвим циклом реєстрації та формування аналітичних звітів.

## 1. Структура проєкту
- `include/course_mgmt/` — публічні заголовкові файли бібліотеки (`Models.hpp`, `Exceptions.hpp`, `DatabaseManager.hpp`, `Repository.hpp`, `BusinessRules.hpp`, `GradeStrategy.hpp`, `EnrollmentState.hpp`, `AnalyticsService.hpp`).
- `src/` — реалізація статичної бібліотеки `course_mgmt_core` (робота з SQLite через `sqlite_orm`, патерн `Repository`, бізнес-правила, `Strategy`, `State`, аналітика на `std::ranges`).
- `demo/main.cpp` — консольний демонстраційний застосунок, що взаємодіє з БД виключно через публічний інтерфейс бібліотеки.
- `tests/test_course_mgmt.cpp` — модульні тести на базі Google Test.
- `CMakeLists.txt` — конфігурація збирання бібліотеки, консольного застосунку та тестів.

## 2. Структура бази даних (SQLite + sqlite_orm)
- **`courses`**: `id` (`INTEGER PRIMARY KEY AUTOINCREMENT`), `title` (`TEXT`), `category` (`TEXT`), `duration_hours` (`INTEGER`), `max_participants` (`INTEGER`), `price` (`REAL`).
- **`enrollments`**: `id` (`INTEGER PRIMARY KEY AUTOINCREMENT`), `course_id` (`INTEGER` -> `courses.id`, `ON DELETE CASCADE`), `student_name` (`TEXT`), `registration_date` (`TEXT`), `final_grade` (`REAL` / `NULL`), `status` (`TEXT`).

## 3. Основні функції та режими роботи
- Керування курсами та реєстраціями через `CourseRepository` і `EnrollmentRepository`.
- Перевірка 3 бізнес-правил: наявність вільних місць, заборона повторної реєстрації слухача на той самий курс, внесення підсумкової оцінки лише після завершення в межах `0..100`.
- Перемикання стратегій підрахунку підсумкового балу (`WeightedGradeStrategy`, `ThresholdGradeStrategy`, `ComprehensiveGradeStrategy`).
- Керування життєвим циклом реєстрації (`Registered`, `Studying`, `Completed`, `Failed`, `Cancelled`) із валідацією переходів.
- Формування аналітичних звітів (описова статистика, аналіз результатів навчання, додатковий звіт цінності/успішності) із використанням `std::ranges` та `std::optional`.

## 4. Приклади сценаріїв взаємодії
- Реєстрація слухачів на курс із контролем ліміту учасників та дубльованих записів.
- Переведення слухача до стану `Studying` та завершення (`Completed`) з розрахованою оцінкою.
- Масова реєстрація слухачів у межах однієї транзакції з фіксацією (`COMMIT`) або відкатом (`ROLLBACK`) при помилці.

## 5. Збирання та запуск застосунку
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/course_mgmt_demo
```

## 6. Запуск тестів
```bash
ctest --test-dir build --output-on-failure
```
Перевіряються 3 бізнес-правила (коректні та некоректні кейси), 3 стратегії розрахунку, переходи станів (`State`), CRUD та критеріальні запити `Repository`, транзакції (`COMMIT` і `ROLLBACK`), обробка виключень і `std::optional`.
