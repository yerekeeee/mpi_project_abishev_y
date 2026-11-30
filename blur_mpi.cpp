// blur_mpi.cpp — параллельное размытие по Гауссу (ядро 3x3) изображения PGM с помощью MPI
// Дисциплина: Параллельное программирование
// Выполнил: Абишев Е.Б., группа М-ПИ-26-1р
//
// Используются только MPI_Send, MPI_Recv, MPI_Bcast, MPI_Reduce, MPI_Sendrecv
// (а также MPI_Init/Finalize, Comm_rank/size, Wtime).
//
// Запуск:  mpirun -np <p> ./blur_mpi <вход.pgm> <выход.pgm> [итераций=100]

#include <mpi.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "pgm_io.hpp"

enum { TAG_DIST = 10, TAG_UP = 20, TAG_DOWN = 21, TAG_GATHER = 30 };

// Ядро Гаусса из задания: W = [[1,2,1],[2,4,2],[1,2,1]], K = W / 16
static constexpr int GAUSS[9] = {1, 2, 1, 2, 4, 2, 1, 2, 1};

// Обработка одной строки: a — строка выше, c — текущая, b — строка ниже.
// Fixed = true: ядро известно при компиляции (компилятор векторизует цикл).
template <bool Fixed>
static inline void blur_row(const unsigned char* __restrict a, const unsigned char* __restrict c,
                            const unsigned char* __restrict b, unsigned char* __restrict out,
                            int nx, const int* Wr, int shift_r) {
    const int* W = Fixed ? GAUSS : Wr;
    const int shift = Fixed ? 4 : shift_r;
    const int half = 1 << (shift - 1);           // (s + 8) / 16 == (s + 8) >> 4 для s >= 0
    out[0] = c[0];                               // крайние столбцы не меняются
    out[nx - 1] = c[nx - 1];
    for (int j = 1; j < nx - 1; ++j) {
        const int s = W[0] * a[j - 1] + W[1] * a[j] + W[2] * a[j + 1]
                    + W[3] * c[j - 1] + W[4] * c[j] + W[5] * c[j + 1]
                    + W[6] * b[j - 1] + W[7] * b[j] + W[8] * b[j + 1];
        out[j] = static_cast<unsigned char>((s + half) >> shift);
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (argc < 3) {
        if (rank == 0) std::fprintf(stderr, "Использование: %s in.pgm out.pgm [итераций]\n", argv[0]);
        MPI_Finalize();
        return 1;
    }
    const std::string in_path = argv[1], out_path = argv[2];
    const int iters = argc > 3 ? std::atoi(argv[3]) : 100;

    // ---------- 1. Чтение изображения на процессе 0 ----------
    Image img;
    int dims[2] = {0, 0};                 // {Nx, Ny}; 0 означает ошибку чтения
    if (rank == 0) {
        try {
            img = read_pgm(in_path);
            dims[0] = img.nx;
            dims[1] = img.ny;
        } catch (const std::exception& e) {
            std::fprintf(stderr, "Ошибка: %s\n", e.what());
        }
    }
    MPI_Bcast(dims, 2, MPI_INT, 0, MPI_COMM_WORLD);
    const int nx = dims[0], ny = dims[1];
    if (nx == 0 || ny < size) {
        if (rank == 0 && nx != 0)
            std::fprintf(stderr, "Ошибка: высота изображения (%d) меньше числа процессов (%d)\n", ny, size);
        MPI_Finalize();
        return 1;
    }

    // Коэффициенты ядра W и делитель 16 рассылаются с процесса 0
    int kernel[10] = {1, 2, 1,
                      2, 4, 2,
                      1, 2, 1,
                      16};
    MPI_Bcast(kernel, 10, MPI_INT, 0, MPI_COMM_WORLD);
    const int div = kernel[9];
    // Делитель 16 = 2^4, поэтому round(s/16) = (s + 8) / 16 = (s + 8) >> 4 (s >= 0)
    int shift = 0;
    while ((1 << shift) < div) ++shift;
    if (shift == 0 || (1 << shift) != div) {
        if (rank == 0) std::fprintf(stderr, "Ошибка: делитель ядра должен быть степенью двойки\n");
        MPI_Finalize();
        return 1;
    }

    // ---------- 2. Разбиение на горизонтальные полосы ----------
    // Первые (ny % size) процессов получают на одну строку больше
    std::vector<int> counts(size), starts(size);
    for (int r = 0, off = 0; r < size; ++r) {
        counts[r] = ny / size + (r < ny % size ? 1 : 0);
        starts[r] = off;
        off += counts[r];
    }
    const int local_ny = counts[rank];
    const int g0 = starts[rank];          // глобальный номер первой собственной строки

    // Локальные массивы: local_ny собственных строк + 2 теневые (ghost) строки
    const size_t row_bytes = static_cast<size_t>(nx);
    std::vector<unsigned char> cur((local_ny + 2) * row_bytes, 0);
    std::vector<unsigned char> nxt((local_ny + 2) * row_bytes, 0);
    auto row = [nx](std::vector<unsigned char>& a, int li) { return a.data() + static_cast<size_t>(li) * nx; };

    if (rank == 0) {
        std::copy(img.pix.begin(), img.pix.begin() + static_cast<long>(local_ny) * nx, row(cur, 1));
        for (int r = 1; r < size; ++r)
            MPI_Send(img.pix.data() + static_cast<size_t>(starts[r]) * nx, counts[r] * nx,
                     MPI_UNSIGNED_CHAR, r, TAG_DIST, MPI_COMM_WORLD);
    } else {
        MPI_Recv(row(cur, 1), local_ny * nx, MPI_UNSIGNED_CHAR, 0, TAG_DIST, MPI_COMM_WORLD,
                 MPI_STATUS_IGNORE);
    }

    bool fixed = (shift == 4);
    for (int k = 0; k < 9; ++k) fixed = fixed && kernel[k] == GAUSS[k];

    const int up   = rank > 0        ? rank - 1 : MPI_PROC_NULL;
    const int down = rank < size - 1 ? rank + 1 : MPI_PROC_NULL;

    // ---------- 3–4. 100 итераций фильтрации с обменом теневыми строками ----------
    const double t_start = MPI_Wtime();
    for (int it = 0; it < iters; ++it) {
        // первую собственную строку — вверх, нижнюю теневую строку получаем снизу
        MPI_Sendrecv(row(cur, 1), nx, MPI_UNSIGNED_CHAR, up, TAG_UP,
                     row(cur, local_ny + 1), nx, MPI_UNSIGNED_CHAR, down, TAG_UP,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        // последнюю собственную строку — вниз, верхнюю теневую строку получаем сверху
        MPI_Sendrecv(row(cur, local_ny), nx, MPI_UNSIGNED_CHAR, down, TAG_DOWN,
                     row(cur, 0), nx, MPI_UNSIGNED_CHAR, up, TAG_DOWN,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        for (int li = 1; li <= local_ny; ++li) {
            const int gi = g0 + li - 1;
            unsigned char* out = row(nxt, li);
            const unsigned char* c = row(cur, li);
            if (gi == 0 || gi == ny - 1) {            // внешняя граница не меняется
                std::copy(c, c + nx, out);
                continue;
            }
            if (fixed) blur_row<true>(row(cur, li - 1), c, row(cur, li + 1), out, nx, kernel, shift);
            else       blur_row<false>(row(cur, li - 1), c, row(cur, li + 1), out, nx, kernel, shift);
        }
        std::swap(cur, nxt);                          // старый <-> новый массив
    }
    const double t_local = MPI_Wtime() - t_start;
    double t_max = 0.0;
    MPI_Reduce(&t_local, &t_max, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    // ---------- Сбор полос на процессе 0 и запись результата ----------
    if (rank == 0) {
        std::copy(row(cur, 1), row(cur, 1) + static_cast<size_t>(local_ny) * nx, img.pix.begin());
        for (int r = 1; r < size; ++r)
            MPI_Recv(img.pix.data() + static_cast<size_t>(starts[r]) * nx, counts[r] * nx,
                     MPI_UNSIGNED_CHAR, r, TAG_GATHER, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        write_pgm(out_path, img);
        std::printf("MPI: p=%d  image=%dx%d  iterations=%d  time=%.6f s\n", size, nx, ny, iters, t_max);
        std::printf("RESULT,%d,%d,%d,%d,%.6f\n", size, nx, ny, iters, t_max);
    } else {
        MPI_Send(row(cur, 1), local_ny * nx, MPI_UNSIGNED_CHAR, 0, TAG_GATHER, MPI_COMM_WORLD);
    }

    MPI_Finalize();
    return 0;
}
