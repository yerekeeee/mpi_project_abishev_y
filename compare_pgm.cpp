// compare_pgm.cpp — попиксельное сравнение двух PGM-изображений
// Выполнил: Абишев Е.Б., группа М-ПИ-26-1р
// Запуск: ./compare_pgm a.pgm b.pgm   (код возврата 0 — изображения идентичны)

#include <cstdio>
#include <cstdlib>

#include "pgm_io.hpp"

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "Использование: %s a.pgm b.pgm\n", argv[0]); return 2; }
    Image a = read_pgm(argv[1]), b = read_pgm(argv[2]);
    if (a.nx != b.nx || a.ny != b.ny) {
        std::printf("РАЗЛИЧИЕ: размеры %dx%d и %dx%d\n", a.nx, a.ny, b.nx, b.ny);
        return 1;
    }
    long diff = 0; int maxd = 0;
    for (size_t k = 0; k < a.pix.size(); ++k) {
        int d = std::abs(int(a.pix[k]) - int(b.pix[k]));
        if (d) { ++diff; if (d > maxd) maxd = d; }
    }
    if (diff == 0) {
        std::printf("OK: %s и %s идентичны (%zu пикселей)\n", argv[1], argv[2], a.pix.size());
        return 0;
    }
    std::printf("РАЗЛИЧИЕ: %ld пикселей, макс. разница %d\n", diff, maxd);
    return 1;
}
