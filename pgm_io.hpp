// pgm_io.hpp — чтение и запись изображений ASCII PGM (P2)
// Дисциплина: Параллельное программирование. Выполнил: Абишев Е.Б., гр. М-ПИ-26-1р
#pragma once

#include <cctype>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

struct Image {
    int nx = 0;                         // ширина (число столбцов)
    int ny = 0;                         // высота (число строк)
    std::vector<unsigned char> pix;     // пиксели построчно, размер nx*ny
};

// Считывает следующий токен, пропуская пробелы и комментарии, начинающиеся с '#'
static bool pgm_next_token(std::istream& in, std::string& tok) {
    tok.clear();
    char c;
    while (in.get(c)) {
        if (c == '#') {                              // комментарий до конца строки
            std::string dummy;
            std::getline(in, dummy);
        } else if (!std::isspace(static_cast<unsigned char>(c))) {
            tok.push_back(c);
            while (in.get(c) && !std::isspace(static_cast<unsigned char>(c))) {
                if (c == '#') { std::string d; std::getline(in, d); break; }
                tok.push_back(c);
            }
            return true;
        }
    }
    return false;
}

inline Image read_pgm(const std::string& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("не удалось открыть " + path);
    std::stringstream buf;
    buf << f.rdbuf();

    std::string tok;
    if (!pgm_next_token(buf, tok) || tok != "P2")
        throw std::runtime_error("ожидался формат P2 (ASCII PGM)");

    Image img;
    int maxval = 0;
    pgm_next_token(buf, tok); img.nx = std::stoi(tok);
    pgm_next_token(buf, tok); img.ny = std::stoi(tok);
    pgm_next_token(buf, tok); maxval = std::stoi(tok);
    if (img.nx <= 0 || img.ny <= 0 || maxval <= 0 || maxval > 255)
        throw std::runtime_error("некорректный заголовок PGM");

    img.pix.resize(static_cast<size_t>(img.nx) * img.ny);
    for (size_t k = 0; k < img.pix.size(); ++k) {
        if (!pgm_next_token(buf, tok)) throw std::runtime_error("недостаточно пикселей в файле");
        int v = std::stoi(tok);
        if (maxval != 255) v = (v * 255 + maxval / 2) / maxval;   // приведение к 0..255
        img.pix[k] = static_cast<unsigned char>(v < 0 ? 0 : (v > 255 ? 255 : v));
    }
    return img;
}

inline void write_pgm(const std::string& path, const Image& img) {
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) throw std::runtime_error("не удалось создать " + path);
    std::fprintf(f, "P2\n%d %d\n255\n", img.nx, img.ny);
    for (int i = 0; i < img.ny; ++i) {
        const unsigned char* row = &img.pix[static_cast<size_t>(i) * img.nx];
        for (int j = 0; j < img.nx; ++j)
            std::fprintf(f, j + 1 < img.nx ? "%d " : "%d\n", row[j]);
    }
    std::fclose(f);
}
