#!/usr/bin/env bash
# Полный прогон работы на macOS: сборка, изображения, проверка, замеры.
# Выполнил: Абишев Е.Б., группа М-ПИ-26-1р
# Перед запуском: brew install open-mpi && pip3 install numpy scikit-image pillow matplotlib
set -euo pipefail
cd "$(dirname "$0")/.."

make
python3 scripts/make_images.py
mkdir -p results

# 1) Изображения после 1, 10, 50, 100 итераций (4 процесса)
for n in 1 10 50 100; do
  mpirun --oversubscribe -np 4 ./blur_mpi images/camera.pgm results/camera_${n}.pgm $n
done

# 2) Проверка: последовательная и параллельная версии дают одинаковые пиксели
./blur_seq images/camera.pgm results/camera_seq_100.pgm 100
for p in 1 2 3 4 8 16; do
  mpirun --oversubscribe -np $p ./blur_mpi images/camera.pgm results/check_p${p}.pgm 100 > /dev/null
  ./compare_pgm results/camera_seq_100.pgm results/check_p${p}.pgm
done

# 3) Замеры времени: 1024^2, 2048^2, 4096^2; p = 1, 2, 4, 8, 16 (по 3 повтора, берётся минимум)
echo "p,nx,ny,iters,time" > results/timings.csv
for n in 1024 2048 4096; do
  for p in 1 2 4 8 16; do
    for rep in 1 2 3; do
      mpirun --oversubscribe -np $p ./blur_mpi images/camera_${n}.pgm results/bench_out.pgm 100 \
        | grep '^RESULT' | cut -d, -f2- >> results/timings.csv
    done
    echo "готово: N=$n p=$p"
  done
done

python3 scripts/plots.py
echo "Результаты в папке results/"
