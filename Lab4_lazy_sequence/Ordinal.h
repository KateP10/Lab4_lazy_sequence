#ifndef ORDINAL_H
#define ORDINAL_H

#include <cstddef> //size_t
#include <string>

namespace lab2 {

    //ординал представляется в виде w * k + n, где k и n — неотрицательные целые числа
    //если k == 0, ординал конечен и равен n
    //если k > 0, ординал бесконечен
    class Ordinal {
    public:
        //конечный ординал
        //omegaPart – коэффициент при w
        Ordinal(size_t finite = 0) : omegaPart(0), finitePart(finite) {}

        //возвращает бесконечность
        static Ordinal Omega() { return Ordinal(1, 0); }

        //w * k + n (k > 0)
        Ordinal(size_t omega, size_t finite) : omegaPart(omega), finitePart(finite) {}

        size_t GetOmegaPart() const { return omegaPart; }
        size_t GetFinitePart() const { return finitePart; }

        bool IsFinite() const { return omegaPart == 0; }
        bool IsInfinite() const { return !IsFinite(); }

        //сравнение
        bool operator < (const Ordinal& other) const {
            if (omegaPart != other.omegaPart) return omegaPart < other.omegaPart;
            return finitePart < other.finitePart;
        }
        bool operator == (const Ordinal& other) const {
            return omegaPart == other.omegaPart && finitePart == other.finitePart;
        }

        //сложение (w + (w+5) = w*2 + 5)
        Ordinal Add(const Ordinal& other) const {
            if (other.omegaPart > 0)
                return Ordinal(omegaPart + other.omegaPart, other.finitePart);
            return Ordinal(omegaPart, finitePart + other.finitePart);
        }

        //вычитание левой длины (для Concat/Insert)
        bool TrySubtractLeftLength(const Ordinal& leftLength, Ordinal& result) const {
            if (*this < leftLength) return false; //если текущий ординал меньше вычитаемого, операция невозможна – возвращаем false
            if (leftLength.omegaPart == 0) {
                if (omegaPart == 0) result = Ordinal(finitePart - leftLength.finitePart);
                else result = Ordinal(omegaPart, finitePart); //вычитание конечного числа из бесконечного не меняет w-часть, конечная часть остается неизменной
                return true;
            }
            if (omegaPart < leftLength.omegaPart) return false;
            if (omegaPart == leftLength.omegaPart) {
                if (finitePart < leftLength.finitePart) return false;
                result = Ordinal(finitePart - leftLength.finitePart);
                return true;
            }
            result = Ordinal(omegaPart - leftLength.omegaPart, finitePart);
            return true;
        }

        std::string ToString() const { //преобразование в строку
            if (omegaPart == 0) return std::to_string(finitePart);
            std::string s = (omegaPart == 1) ? "w" : std::to_string(omegaPart) + "*w";
            if (finitePart > 0) s += " + " + std::to_string(finitePart);
            return s;
        }

    private:
        size_t omegaPart; //коэффициент при w
        size_t finitePart; //конечное слагаемое
    };

} // namespace lab2

#endif