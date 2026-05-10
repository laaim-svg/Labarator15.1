#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <string>
#include <cstdlib>

using namespace std;

const string INPUT_FILE = "input.bmp";
const string OUTPUT_FILE = "output.bmp";

const double DARKEN_FACTOR = 0.5;

#pragma pack(push, 1)
struct BMPFileHeader {
    uint16_t bfType;
    uint32_t bfSize;
    uint16_t bfReserved1, bfReserved2;
    uint32_t bfOffBits;
};

struct BMPInfoHeader {
    uint32_t biSize;
    int32_t  biWidth, biHeight;
    uint16_t biPlanes, biBitCount;
    uint32_t biCompression, biSizeImage;
    int32_t  biXPelsPerMeter, biYPelsPerMeter;
    uint32_t biClrUsed, biClrImportant;
};
#pragma pack(pop)

int main() {
    setlocale(LC_ALL, "RU_ru.UTF-8");
    ifstream ifs(INPUT_FILE, ios::binary);
    if (!ifs) {
        cerr << "Ошибка: не удалось открыть файл '" << INPUT_FILE << "'.\n";
        return 1;
    }

    BMPFileHeader fHeader;
    BMPInfoHeader iHeader;

    ifs.read(reinterpret_cast<char*>(&fHeader), sizeof(fHeader));
    ifs.read(reinterpret_cast<char*>(&iHeader), sizeof(iHeader));

    if (fHeader.bfType != 0x4D42) {
        cerr << "Ошибка: файл не является BMP.\n";
        return 1;
    }
    if (iHeader.biBitCount != 24) {
        cerr << "Ошибка: поддерживаются только 24-битные BMP.\n";
        return 1;
    }
    if (iHeader.biCompression != 0) {
        cerr << "Ошибка: поддерживаются только несжатые BMP.\n";
        return 1;
    }

    int width = iHeader.biWidth;
    int height = abs(iHeader.biHeight);
    bool isBottomUp = (iHeader.biHeight > 0);

    int padding = (4 - (width * 3) % 4) % 4;
    size_t rowSize = static_cast<size_t>(width) * 3 + padding;
    size_t dataSize = rowSize * height;

    vector<uint8_t> pixels(dataSize);
    ifs.seekg(fHeader.bfOffBits);
    ifs.read(reinterpret_cast<char*>(pixels.data()), dataSize);
    ifs.close();
    //выбор канала
    int colorChoice;
    cout << "Выберите цветовой канал для затемнения:\n"
        << "1 - Красный (Red)\n"
        << "2 - Зелёный (Green)\n"
        << "3 - Синий (Blue)\n"
        << "Ваш выбор: ";
    cin >> colorChoice;

    int chIdx = -1;
    switch (colorChoice) {
    case 1: chIdx = 2; break;
    case 2: chIdx = 1; break; 
    case 3: chIdx = 0; break; 
    default:
        cerr << "Ошибка: неверный выбор. Введите 1, 2 или 3.\n";
        return 1;
    }

    int rx, ry, rw, rh;
    cout << "\nПараметры области:\n";
    cout << "Координаты левого верхнего угла (x y): "; cin >> rx >> ry;
    cout << "Размер прямоугольника (w h): "; cin >> rw >> rh;

    // Ограничение области в пределах изображения
    rx = max(0, rx); ry = max(0, ry);
    rw = min(rw, width - rx); rh = min(rh, height - ry);

    // 🔍 ПРИМЕНЕНИЕ ФИЛЬТРА (автоматическое затемнение в 2 раза)
    for (int y = 0; y < rh; ++y) {
        int bmpY = isBottomUp ? (height - 1 - (ry + y)) : (ry + y);
        if (bmpY < 0 || bmpY >= height) continue;

        for (int x = 0; x < rw; ++x) {
            int bmpX = rx + x;
            size_t offset = static_cast<size_t>(bmpY) * rowSize + static_cast<size_t>(bmpX) * 3 + chIdx;

            double newVal = pixels[offset] * DARKEN_FACTOR;
            if (newVal > 255.0) newVal = 255.0;
            if (newVal < 0.0) newVal = 0.0;

            pixels[offset] = static_cast<uint8_t>(newVal);
        }
    }

    // СОХРАНЕНИЕ
    ofstream ofs(OUTPUT_FILE, ios::binary);
    if (!ofs) {
        cerr << "Ошибка: не удалось создать файл '" << OUTPUT_FILE << "'.\n";
        return 1;
    }
    ofs.write(reinterpret_cast<char*>(&fHeader), sizeof(fHeader));
    ofs.write(reinterpret_cast<char*>(&iHeader), sizeof(iHeader));
    ofs.seekp(fHeader.bfOffBits);
    ofs.write(reinterpret_cast<char*>(pixels.data()), dataSize);
    ofs.close();

    cout << "\n Выбранный канал затемнён в 2 раза. Результат: " << OUTPUT_FILE << "\n";
    return 0;
}