# Параллельное размытие изображений с MPI

Дисциплина: Параллельное программирование
Выполнил: Абишев Е.Б., группа М-ПИ-26-1р

Программа размывает полутоновое изображение PGM (P2) фильтром Гаусса 3×3
заданное число итераций. Изображение делится между MPI-процессами на горизонтальные полосы.

## Состав проекта

| Файл | Назначение |
| --- | --- |
| `blur_mpi.cpp` | параллельная версия (MPI) — основная программа |
| `blur_seq.cpp` | последовательная версия — эталон для проверки |
| `compare_pgm.cpp` | попиксельное сравнение двух PGM |
| `pgm_io.hpp` | чтение и запись ASCII PGM (P2) |
| `Makefile` | сборка на macOS / Linux / MSYS2 |
| `CMakeLists.txt` | кроссплатформенная сборка (в т.ч. Visual Studio) |
| `scripts/make_images.py` | тестовые изображения: camera 512² и 1024², 2048², 4096² |
| `scripts/run_all.sh` | полный прогон (macOS / Linux / MSYS2) |
| `scripts/run_all.ps1` | полный прогон (Windows PowerShell) |
| `scripts/plots.py` | графики времени, ускорения, эффективности |

> Все `.cpp` и `pgm_io.hpp` должны лежать в одной папке, иначе компилятор выдаст
> `'pgm_io.hpp' file not found`.

## Использование программ

```text
blur_mpi    <вход.pgm> <выход.pgm> [итераций=100]   # запуск через mpirun / mpiexec
blur_seq    <вход.pgm> <выход.pgm> [итераций=100]
compare_pgm <a.pgm> <b.pgm>                          # код 0 — изображения идентичны
```

Программа `blur_mpi` печатает время цикла фильтрации (максимум по процессам):

```text
MPI: p=4  image=512x512  iterations=100  time=0.010070 s
RESULT,4,512,512,100,0.010070
```

> MPI-программу нужно собирать через `mpicxx` (или CMake), а не через обычный `g++`/`clang++`:
> иначе будет ошибка `'mpi.h' file not found`.

---

## 1. macOS

```bash
xcode-select --install                 # компилятор clang и make (один раз)
brew install open-mpi                  # MPI (нужен Homebrew: https://brew.sh)

python3 -m venv .venv && source .venv/bin/activate
pip install numpy scikit-image pillow matplotlib

make                                   # соберёт blur_mpi, blur_seq, compare_pgm
python3 scripts/make_images.py         # создаст images/*.pgm
mpirun -np 4 ./blur_mpi images/camera.pgm results/out.pgm 100

./scripts/run_all.sh                   # всё сразу: снимки, проверка, замеры, графики
```

Если процессов больше, чем ядер (например, `-np 16`), добавьте `--oversubscribe`:
`mpirun --oversubscribe -np 16 ./blur_mpi ...` (в `run_all.sh` флаг уже есть).

## 2. Linux (Ubuntu / Debian)

```bash
sudo apt install build-essential openmpi-bin libopenmpi-dev python3-venv
python3 -m venv .venv && source .venv/bin/activate
pip install numpy scikit-image pillow matplotlib

make
python3 scripts/make_images.py
mpirun -np 4 ./blur_mpi images/camera.pgm results/out.pgm 100
./scripts/run_all.sh
```

## 3. Windows

В Windows используется **Microsoft MPI (MS-MPI)**. Скачайте со страницы
<https://learn.microsoft.com/message-passing-interface/microsoft-mpi> и установите **оба** файла:

- `msmpisetup.exe` — среда выполнения (`mpiexec`);
- `msmpisdk.msi` — заголовки и библиотеки для компиляции.

После установки откройте новое окно терминала и проверьте: `mpiexec -help`.

Python: установите с <https://www.python.org> (отметьте «Add python.exe to PATH»), затем:

```powershell
python -m venv .venv
.venv\Scripts\activate
pip install numpy scikit-image pillow matplotlib
```

### Вариант А: Visual Studio + CMake (рекомендуется)

Нужна Visual Studio 2019/2022 с компонентом «Разработка классических приложений на C++»
(CMake входит в него). В **Developer PowerShell for VS** из папки проекта:

```powershell
cmake -S . -B build
cmake --build build --config Release

python scripts\make_images.py
mpiexec -n 4 build\Release\blur_mpi.exe images\camera.pgm results\out.pgm 100

powershell -ExecutionPolicy Bypass -File scripts\run_all.ps1   # всё сразу
```

Можно также открыть папку проекта в Visual Studio («Файл → Открыть → Папка»):
она сама подхватит `CMakeLists.txt`.

Сборка без CMake, одной командой (в **x64 Native Tools Command Prompt for VS**):

```bat
cl /O2 /std:c++17 /EHsc /utf-8 /I"%MSMPI_INC%" blur_mpi.cpp /link /LIBPATH:"%MSMPI_LIB64%" msmpi.lib
cl /O2 /std:c++17 /EHsc /utf-8 blur_seq.cpp
cl /O2 /std:c++17 /EHsc /utf-8 compare_pgm.cpp
mpiexec -n 4 blur_mpi.exe images\camera.pgm results\out.pgm 100
```

### Вариант Б: MSYS2 (g++ и make, как на Linux)

Установите MSYS2 (<https://www.msys2.org>), откройте терминал **MSYS2 UCRT64**:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-msmpi make
export PATH="$PATH:/c/Program Files/Microsoft MPI/Bin"     # mpiexec из MS-MPI

make
# если mpicxx не найден, соберите напрямую:
# g++ -O3 -std=c++17 -o blur_mpi blur_mpi.cpp -lmsmpi

python scripts/make_images.py
mpiexec -n 4 ./blur_mpi images/camera.pgm results/out.pgm 100
MPIRUN="mpiexec" ./scripts/run_all.sh
```

MS-MPI по умолчанию разрешает запуск большего числа процессов, чем ядер,
поэтому флаг `--oversubscribe` (только для Open MPI) там не нужен.

---

## Результаты

После `run_all.sh` / `run_all.ps1` в папке `results/` появятся:

- `camera_1.png`, `camera_10.png`, `camera_50.png`, `camera_100.png`, `blur_series.png` — изображения;
- строки `OK: ... идентичны` в консоли — проверка совпадения с последовательной версией;
- `timings.csv`, `summary.csv` — время, ускорение, эффективность;
- `plot_time.png`, `plot_speedup.png`, `plot_efficiency.png`, `decomposition.png` — графики и схема.

Папка `results/` в архиве уже содержит пример результатов; запуск перезапишет их замерами
с вашего компьютера.

## Частые ошибки

| Ошибка | Решение |
| --- | --- |
| `'mpi.h' file not found` | собирайте через `mpicxx`, `make` или CMake, а не `g++` |
| `'pgm_io.hpp' file not found` | положите `pgm_io.hpp` в одну папку с `.cpp` |
| `mpicxx: command not found` (macOS) | `brew install open-mpi`, затем откройте терминал заново |
| `There are not enough slots available` | добавьте `--oversubscribe` (Open MPI) |
| `Could NOT find MPI` (CMake, Windows) | установите `msmpisdk.msi` и откройте терминал заново |
| `mpiexec` не найден (Windows) | установите `msmpisetup.exe`, откройте терминал заново |
| `externally-managed-environment` от pip | используйте виртуальное окружение `.venv` (см. выше) |
