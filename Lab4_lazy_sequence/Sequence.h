#pragma once

#include "exceptions.h"
#include "option.h"
#include "ienumerable.h"
#include <functional> //std::function- класс-обЄртка, позвол€ющий хранить и вызывать функции, л€мбда-выражени€ и др
#include <tuple> //std::pair дл€ Zip() 
#include <algorithm> // std::min

namespace lab2 {

    template<typename T> class MutableArraySequence;
    class BitSequence;

    //абстрактный базовый класс дл€ последовательности, унифицированный интерфейс дл€ ArraySequence и ListSequence
    template<typename T>
    class Sequence : public IEnumerable<T> {
    public:
        virtual ~Sequence() = default; //деструктор

        //non-const верси€ 
        virtual IEnumerator<T>* GetEnumerator() override = 0;

        //const верси€ 
        virtual IEnumerator<const T>* GetEnumerator() const override = 0;

        virtual void ForEach(std::function<void(const T&)> func) const override = 0;

        //декомпозици€
        virtual const T& GetFirst() const = 0;
        virtual const T& GetLast() const = 0;
        virtual const T& Get(size_t index) const = 0; //дл€ linear_form
        virtual Sequence<T>* GetSubsequence(size_t startIndex, size_t endIndex) const = 0;
        virtual size_t GetLength() const = 0;

        //операции
        virtual Sequence<T>* Append(const T& item) = 0;
        virtual Sequence<T>* Prepend(const T& item) = 0;
        virtual Sequence<T>* InsertAt(const T& item, size_t index) = 0;
        virtual Sequence<T>* RemoveAt(size_t index) = 0;
        virtual Sequence<T>* Concat(const Sequence<T>& other) const = 0;
        virtual Sequence<T>* Slice(size_t start, size_t count, const Sequence<T>& replacement) = 0;

        Sequence<T>* Slice(size_t start, size_t count) {
            return Slice(start, count, *CreateEmpty());
        }

        //Map-Reduce операции
        //применить функцию ко всем
        template<typename U>
        Sequence<U>* Map(std::function<U(const T&)> func) const {
            Sequence<U>* result = CreateEmptyForType<U>();
            for (const auto& item : *this) {
                Sequence<U>* temp = result->Append(func(item));
                if (temp != result) {
                    delete result;
                    result = temp;
                }
            }
            return result;
        }

        //то же, что и Map, но с индексом
        template<typename U, typename F>
        Sequence<U>* MapWithIndex(F&& func) const {
            Sequence<U>* result = CreateEmptyForType<U>();
            size_t idx = 0;
            for (const auto& item : *this) {
                Sequence<U>* temp = result->Append(func(item, idx++));
                if (temp != result) {
                    delete result;
                    result = temp;
                }
            }
            return result;
        }

        //filter
        Sequence<T>* Where(std::function<bool(const T&)> predicate) const {
            Sequence<T>* result = CreateEmpty();
            for (const auto& item : *this) {
                if (predicate(item)) {
                    Sequence<T>* temp = result->Append(item);
                    if (temp != result) {
                        delete result;
                        result = temp;
                    }
                }
            }
            return result;
        }

        //свертка
        T Reduce(std::function<T(const T&, const T&)> func, const T& initial) const {
            T result = initial;
            for (const auto& item : *this) {
                result = func(result, item);
            }
            return result;
        }

        //TryGetFirst Ц возвращает первый элемент, удовлетвор€ющий предикату
        Option<T> TryGetFirst(std::function<bool(const T&)> predicate = nullptr) const {
            for (const auto& item : *this) {
                if (!predicate || predicate(item)) {
                    T copy = item;                     // создаЄм копию
                    return Some<T>(std::move(copy));   // перемещаем копию в Some
                }
            }
            return None<T>();
        }

        //TryGetLast Ц возвращает последний элемент, удовлетвор€ющий предикату
        Option<T> TryGetLast(std::function<bool(const T&)> predicate = nullptr) const {
            Option<T> last = None<T>();
            for (const auto& item : *this) {
                if (!predicate || predicate(item)) {
                    T copy = item;                     // создаЄм копию
                    last = Some<T>(std::move(copy));   // перемещаем копию
                }
            }
            return last;
        }

        //сделать пары
        template<typename U>
        Sequence<std::pair<T, U>>* Zip(const Sequence<U>& other) const {
            Sequence<std::pair<T, U>>* result = CreateEmptyForType<std::pair<T, U>>();
            auto it1 = this->begin();
            auto it2 = other.begin();
            auto end1 = this->end();
            auto end2 = other.end();
            while (it1 != end1 && it2 != end2) {
                result->Append(std::make_pair(*it1, *it2));
                ++it1; ++it2;
            }
            return result;
        }

        //Map + Flatten (Flatten объедин€ет все внутренние последовательности в одну)
        template<typename U>
        Sequence<U>* FlatMap(std::function<Sequence<U>* (const T&)> func) const {
            Sequence<U>* result = CreateEmptyForType<U>();
            for (const auto& item : *this) {
                Sequence<U>* mapped = func(item);
                for (const auto& inner : *mapped) {
                    Sequence<U>* temp = result->Append(inner);
                    if (temp != result) {
                        delete result;
                        result = temp;
                    }
                }
                delete mapped;
            }
            return result;
        }

        //разделение
        Sequence<T>** Split(std::function<bool(const T&)> isBoundary) const {
            size_t capacity = 16;
            size_t count = 0;
            Sequence<T>** result = new Sequence<T>*[capacity];

            Sequence<T>* current = CreateEmpty();

            for (const auto& item : *this) {
                if (isBoundary(item)) {
                    if (current->GetLength() > 0) {
                        if (count >= capacity - 1) {
                            capacity *= 2;
                            Sequence<T>** new_result = new Sequence<T>*[capacity];
                            for (size_t j = 0; j < count; ++j) {
                                new_result[j] = result[j];
                            }
                            delete[] result;
                            result = new_result;
                        }
                        result[count++] = current;
                        current = CreateEmpty();
                    }
                }
                else {
                    Sequence<T>* temp = current->Append(item);
                    if (temp != current) {
                        delete current;
                        current = temp;
                    }
                }
            }

            if (current->GetLength() > 0) {
                if (count >= capacity - 1) {
                    capacity *= 2;
                    Sequence<T>** new_result = new Sequence<T>*[capacity];
                    for (size_t j = 0; j < count; ++j) {
                        new_result[j] = result[j];
                    }
                    delete[] result;
                    result = new_result;
                }
                result[count++] = current;
            }
            else {
                delete current;
            }
            result[count] = nullptr;

            return result;
        }

        //преобразует в массив
        T* ToArray() const {
            size_t len = GetLength();
            T* result = new T[len + 1];
            size_t i = 0;
            for (const auto& item : *this) {
                result[i++] = item;
            }
            result[len] = T(); //маркер конца
            return result;
        }

        //очистить
        static void FreeArray(T* arr) {
            delete[] arr;
        }

        //очистить
        static void FreeSplitResult(Sequence<T>** arr) {
            if (!arr) return;
            for (size_t i = 0; arr[i] != nullptr; ++i) {
                delete arr[i];
            }
            delete[] arr;
        }

    protected:
        virtual Sequence<T>* CreateEmpty() const = 0;

        //метод дл€ создани€ пустой последовательности другого типа
        //по умолчанию создаем MutableArraySequence (дл€ временных результатов)
        template<typename U>
        Sequence<U>* CreateEmptyForType() const {
            return new MutableArraySequence<U>();
        }
    };

} // namespace lab2