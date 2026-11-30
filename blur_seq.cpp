// blur_seq.cpp — последовательная версия размытия по Гауссу (эталон для проверки)
// Дисциплина: Параллельное программирование
// Выполнил: Абишев Е.Б., группа М-ПИ-26-1р
//
// Запуск: ./blur_seq <вход.pgm> <выход.pgm> [итераций=100]

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include <vector>

#include "pgm_io.hpp"

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "Использование: %s in.pgm out.pgm [итераций]\n", argv[0]);
        return 1;
    }
    const int iters = argc > 3 ? std::atoi(argv[3]) : 100;
    Image img = read_pgm(argv[1]);
    const int nx = img.nx, ny = img.ny;
    static const int W[3][3] = {{1, 2, 1}, {2, 4, 2}, {1, 2, 1}};

    std::vector<unsigned char> oldv = img.pix, newv = img.pix;

    const auto t0 = std::chrono::steady_clock::now();
    for (int n = 0; n < iters; ++n) {
        for (int i = 0; i < ny; ++i)
            for (int j = 0; j < nx; ++j) {
                const size_t idx = static_cast<size_t>(i) * nx + j;
                if (i == 0 || j == 0 || i == ny - 1 || j == nx - 1) {   // граница без изменений
                    newv[idx] = oldv[idx];
                    continue;
                }
                int s = 0;
                for (int k = -1; k <= 1; ++k)
                    for (int l = -1; l <= 1; ++l)
                        s += W[k + 1][l + 1] * oldv[static_cast<size_t>(i + k) * nx + (j + l)];
                newv[idx] = static_cast<unsigned char>((s + 8) / 16);    // round(s / 16)
            }
        std::swap(oldv, newv);
    }
    const double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    img.pix = oldv;
    write_pgm(argv[2], img);
    std::printf("SEQ: image=%dx%d  iterations=%d  time=%.6f s\n", nx, ny, iters, t);
    return 0;
}
