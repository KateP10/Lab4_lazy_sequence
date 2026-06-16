#pragma once

#include <stdexcept> //std::out_of_range, std::runtime_error, std::invalid_argument
#include <string> //std::string

namespace lab2 {

    //explicit — это спецификатор, который запрещает неявные преобразования типов для конструкторов и операторов преобразования
    class IndexOutOfRange : public std::out_of_range { //ошибки индексации
    public:
        explicit IndexOutOfRange(const std::string& msg = "Index out of range") : std::out_of_range(msg) {} //конструктор
    };

    class EmptyContainerError : public std::runtime_error { //для пустых контейнеров
    public:
        explicit EmptyContainerError(const std::string& msg = "Container is empty") : std::runtime_error(msg) {} //конструктор
    };

    class InvalidArgumentError : public std::invalid_argument { //для неверных аргументов
    public:
        explicit InvalidArgumentError(const std::string& msg = "Invalid argument") : std::invalid_argument(msg) {} //конструктор
    };
    class UnsupportedOperationError : public std::logic_error {
    public:
        explicit UnsupportedOperationError(const std::string& msg = "Operation not supported") : std::logic_error(msg) {}
    };

} // namespace lab2s