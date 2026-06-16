#pragma once

//std::forward - объекты в виде lvalue должны копироваться, а объекты в виде rvalue должны перемещаться
#include <stdexcept> //std::runtime_error, который выбрасывается при попытке получить значение из пустого Option
#include <utility> //std::move (перемещение ресурсов), std::forward(идеальная передача)

namespace lab2 {

    //класс Option<T> может быть в состоянии Some (есть значение) или None (нет) (используется для try-семантики в методах поиска)
    //альтернатива null-указателям и кодам ошибок
    template<typename T>
    class Option {
    private:
        bool has_value_; //флаг: true если есть значение, false если пусто
        T value_;        //само значение

    public:
        //конструктор None
        Option() : has_value_(false), value_() {} //для чего-то простого value_() -> 0, для классов -> вызов конструктора по умолчанию

        //конструктор Some
        Option(const T& value) : has_value_(true), value_(value) {} //для lvalue
        Option(T&& value) : has_value_(true), value_(std::move(value)) {} //для rvalue

        //копирующий конструктор
        Option(const Option& other) : has_value_(other.has_value_) {
            if (has_value_) value_ = other.value_;
        }

        //перемещающий конструктор
        Option(Option&& other) noexcept : has_value_(other.has_value_) {
            if (has_value_) value_ = std::move(other.value_);
            other.has_value_ = false;
        }

        //оператор присваивания
        Option& operator=(const Option& other) {
            if (this != &other) {
                has_value_ = other.has_value_;
                if (has_value_) value_ = other.value_;
            }
            return *this;
        }

        //перемещающее присваивание
        Option& operator=(Option&& other) noexcept {
            if (this != &other) {
                has_value_ = other.has_value_;
                if (has_value_) value_ = std::move(other.value_);
                other.has_value_ = false;
            }
            return *this;
        }

        //проверка наличия значения
        bool HasValue() const { return has_value_; }
        //позволяет использовать объект Option<T> с if, while итд (как bool), не позволяя использовать его там, где ожидается число
        explicit operator bool() const { return has_value_; }

        //получение значения (выбрасывает исключение если None)
        T& Get() {
            if (!has_value_) {
                throw std::runtime_error("Option has no value");
            }
            return value_;
        }

        const T& Get() const { //для const
            if (!has_value_) {
                throw std::runtime_error("Option has no value");
            }
            return value_;
        }

        //получение значения с значением по умолчанию
        T GetOrElse(const T& default_value) const {
            return has_value_ ? value_ : default_value;
        }

        //применение функции к значению, если оно есть
        //-> это способ указать тип возврата после параметров (те мы говорим auto, что тип будет потом)
        //Func&& - универсальная ссылка (принимает любую функцию)
        //decltype(f(value_)) - определяет тип возвращаемого значения функции
        template<typename Func>
        auto Map(Func&& f) const -> Option<decltype(f(value_))> {
            using ResultType = decltype(f(value_)); //using = псевдоним
            if (has_value_) {
                return Option<ResultType>(f(value_)); //возвращаем Option нового типа
            }
            return Option<ResultType>();
        }

        //плоское отображение (возвращает непосредственно Option, а не Some или None)
        template<typename Func>
        auto FlatMap(Func&& f) const -> decltype(f(value_)) {
            if (has_value_) {
                return f(value_);
            }
            return decltype(f(value_))();
        }

        //выполнить действие, если значение есть
        template<typename Func>
        void IfPresent(Func&& f) const {
            if (has_value_) {
                f(value_);
            }
        }
    };

    //вспомогательная функция для создания Some
    template<typename T>
    Option<T> Some(T&& value) {
        return Option<T>(std::forward<T>(value)); //идеальная передача (сохраняет lvalue/rvalue)
    }

    //вспомогательная функция для создания None
    template<typename T>
    Option<T> None() {
        return Option<T>();
    }

} // namespace lab2