#pragma once

#include <functional> // std::function
#include <iterator>   // std::input_iterator_tag

namespace lab2 {

    //нтерфейс итератора
    template<typename T>
    class IEnumerator {
    public:
        virtual ~IEnumerator() = default; //деструктор
        virtual bool MoveNext() = 0; //переход к следующему
        virtual T& Current() = 0; //получить текущий
        virtual const T& Current() const = 0; //для const
        virtual void Reset() = 0; //вернуться в начало
    };

    //обертка для range-based for (т.е. приводим мой итератор к общему виду (под стандартные правила плюсов))
    template<typename T>
    class EnumeratorWrapper {
    public:
        using iterator_category = std::input_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = T*;
        using reference = T&;

    private:
        IEnumerator<T>* enumerator_;
        bool valid_;
        bool end_;

    public:
        //конструктор: если end == true – конец
        EnumeratorWrapper(IEnumerator<T>* en, bool end = false)
            : enumerator_(en), valid_(false), end_(end) {
            if (en && !end) {
                valid_ = en->MoveNext();
                if (!valid_) end_ = true;  // последовательность пуста -> помечаем как конец
            }
        }

        ~EnumeratorWrapper() { delete enumerator_; }

        EnumeratorWrapper(const EnumeratorWrapper&) = delete;
        EnumeratorWrapper& operator=(const EnumeratorWrapper&) = delete;

        EnumeratorWrapper(EnumeratorWrapper&& other) noexcept
            : enumerator_(other.enumerator_), valid_(other.valid_), end_(other.end_) {
            other.enumerator_ = nullptr;
            other.valid_ = false;
        }

        T& operator*() const { return enumerator_->Current(); }
        T* operator->() const { return &enumerator_->Current(); }

        EnumeratorWrapper& operator++() {
            valid_ = enumerator_->MoveNext();
            if (!valid_) end_ = true;
            return *this;
        }

        bool operator==(const EnumeratorWrapper& other) const {
            //два итератора конца равны
            if (end_ && other.end_) return true;
            //иначе сравниваем адреса 
            return enumerator_ == other.enumerator_ && valid_ == other.valid_;
        }

        bool operator!=(const EnumeratorWrapper& other) const {
            return !(*this == other);
        }
    };

    //интерфейс последовательности 
    template<typename T>
    class IEnumerable {
    public:
        virtual ~IEnumerable() = default;

        //non-const итератор
        virtual IEnumerator<T>* GetEnumerator() = 0;

        //const итератор
        virtual IEnumerator<const T>* GetEnumerator() const = 0;

        //применение функции ко всем элементам
        virtual void ForEach(std::function<void(const T&)> func) const {
            IEnumerator<const T>* it = GetEnumerator();
            while (it->MoveNext()) {
                func(it->Current());
            }
            delete it;
        }

        //методы для range-based for
        EnumeratorWrapper<T> begin() { return EnumeratorWrapper<T>(GetEnumerator()); }
        EnumeratorWrapper<const T> begin() const { return EnumeratorWrapper<const T>(GetEnumerator()); }
        EnumeratorWrapper<T> end() { return EnumeratorWrapper<T>(nullptr, true); }
        EnumeratorWrapper<const T> end() const { return EnumeratorWrapper<const T>(nullptr, true); }
    };

} // namespace lab2