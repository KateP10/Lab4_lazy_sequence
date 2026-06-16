#include <iostream>
#include <functional>
#include <limits>
#include <vector>
#include <sstream>
#include "Sequence.h"
#include "linked_list.h"        
#include "LazySequence.h"    
#include "Stream.h"           

using namespace lab2;

//вспомогательные функции ввода
void clearInput() {                     // очистка потока после ошибки
    std::cin.clear();
    //std::numeric_limits — предоставляет информацию о свойствах числовых типов (например, минимальное/максимальное значение, точность и т.д.)
    //std::streamsize — тип, определенный в стандартной библиотеке, который используется для хранения размеров данных в потоках ввода‑вывода
    //::max() — статический метод класса std::numeric_limits, который возвращает максимально допустимое значение для указанного типа
    //все выражение целиком дает огромное число
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); //очищает буфер ввода до конца текущей строки
}

size_t readSizeT(const std::string& prompt) { //безопасный способ считать с консоли неотрицательное целое число
    size_t value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value) {
            clearInput(); //очищает оставшиеся символы до конца строки, чтобы они не повлияли на следующий ввод
            return value;
        }
        else {
            std::cout << "Invalid input, try again.\n";
            clearInput();
        }
    }
}

std::string readString(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    std::getline(std::cin, s);
    return s;
}

//вывод первых N элементов генератора
template <typename T>
void showFirstN(Generator<T> gen, size_t n) {
    std::cout << "First " << n << " elements: ";
    for (size_t i = 0; i < n && gen.HasNext(); ++i) {
        std::cout << gen.GetNext() << " ";
    }
    std::cout << "\n";
}

//обычные функции
//функция naturalFunc возвращает int, а ее сигнатура int naturalFunc(size_t i)
int naturalFunc(size_t i) { return static_cast<int>(i + 1); }
int squareFunc(size_t i) { int n = static_cast<int>(i + 1); return n * n; }

class FibonacciFunc {
    int a = 1, b = 1;
public:
    int operator()(size_t i) {
        if (i == 0) return a;
        if (i == 1) return b;
        int next = a + b;
        a = b; b = next;
        return next;
    }
};

int add(int a, int b) { return a + b; }
int doubleVal(int x) { return x * 2; }

//RLE-кодер
class RLEEncoder {
public:
    RLEEncoder(Generator<char> src, size_t bufferSize = 16) : src_(src), bufferSize_(bufferSize) {}

    Generator<std::string> Encode() {
        auto gen = std::make_shared<RLEGenerator>(src_, bufferSize_);
        return Generator<std::string>(LazySequence<std::string>(gen));
    }

private:
    Generator<char> src_;
    size_t bufferSize_;
};

//демонстрация RLE
void runRLEDemo() {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::string input = readString("Enter a string to encode: ");
    size_t bufSize = readSizeT("Buffer size: ");

    //создаем конечную последовательность символов
    MutableArraySequence<char> charSeq;
    for (char c : input) charSeq.Append(c);
    LazySequence<char> lazyChars(std::make_shared<SequenceGenerator<char>>(&charSeq));
    Generator<char> charGen(lazyChars);

    RLEEncoder encoder(charGen, bufSize);
    auto encodedGen = encoder.Encode();

    std::cout << "RLE Encoded blocks:\n";
    while (encodedGen.HasNext()) {
        std::cout << "[" << encodedGen.GetNext() << "] ";
    }
    std::cout << "\n";
}

//чередование трух генераторов (InterleaveGenerator)
template <typename T>
Generator<T> interleave(Generator<T> a, Generator<T> b, Generator<T> c) {
    auto gen = std::make_shared<InterleaveGenerator<T>>(a, b, c);
    return Generator<T>(LazySequence<T>(gen));
}

// ==================== Главное меню ====================
int main() {
    //генераторы бесконечных последовательностей
    auto naturals = Generator<int>(LazySequence<int>::fromFunc(naturalFunc));
    auto squares = Generator<int>(LazySequence<int>::fromFunc(squareFunc));
    auto fibonacci = Generator<int>(LazySequence<int>::fromFunc(FibonacciFunc()));

    //конечные последовательности через SequenceGenerator
    MutableArraySequence<int> fin1, fin2;
    for (int v : {1, 2, 3}) fin1.Append(v);
    for (int v : {4, 5, 6}) fin2.Append(v);
    auto lfin1 = LazySequence<int>(std::make_shared<SequenceGenerator<int>>(&fin1));
    auto lfin2 = LazySequence<int>(std::make_shared<SequenceGenerator<int>>(&fin2));
    Generator<int> genFin1(lfin1), genFin2(lfin2);

    while (true) {
        std::cout << "\n===== Generators & Streams =====\n";
        std::cout << "1. Sum of naturals and squares (zipWith)\n";
        std::cout << "2. Show first N natural numbers\n";
        std::cout << "3. Show first N squares\n";
        std::cout << "4. Show first N Fibonacci numbers\n";
        std::cout << "5. Map (x2) on naturals\n";
        std::cout << "6. Concatenate finite [1,2,3] and [4,5,6]\n";
        std::cout << "7. Insert 99 at position 2 into squares\n";
        std::cout << "8. Remove element at index 3 from Fibonacci\n";
        std::cout << "9. RLE Encoding Demo\n";
        std::cout << "10. Interleave naturals, squares, Fibonacci (a0,b0,c0,a1...)\n";
        std::cout << "0. Exit\n";
        std::cout << "Your choice: ";

        int choice = -1;
        if (!(std::cin >> choice)) {
            clearInput();
            continue;
        }
        clearInput();

        if (choice == 0) break;

        size_t n = 0;
        if ((choice >= 2 && choice <= 8) || choice == 10) {
            n = readSizeT("How many elements to show? ");
        }

        switch (choice) {
        case 1: {
            auto sumGen = Generator<int>::zipWith(
                Generator<int>(naturals), Generator<int>(squares), add);
            showFirstN(sumGen, 10);
            break;
        }
        case 2: showFirstN(naturals, n); break;
        case 3: showFirstN(squares, n); break;
        case 4: showFirstN(fibonacci, n); break;
        case 5: {
            auto doubled = naturals.map(doubleVal);
            showFirstN(doubled, n);
            break;
        }
        case 6: {
            auto concat = genFin1.Concat(genFin2);
            showFirstN(concat, n);
            break;
        }
        case 7: {
            auto modified = squares.InsertAt(99, 2);
            showFirstN(modified, n);
            break;
        }
        case 8: {
            auto removed = fibonacci.RemoveAt(3);
            showFirstN(removed, n);
            break;
        }
        case 9: runRLEDemo(); break;
        case 10: {
            auto aCopy = Generator<int>(naturals);
            auto bCopy = Generator<int>(squares);
            auto cCopy = Generator<int>(fibonacci);
            auto interl = interleave(aCopy, bCopy, cCopy);
            showFirstN(interl, n);
            break;
        }
        default: std::cout << "Unknown command.\n";
        }
    }

    return 0;
}