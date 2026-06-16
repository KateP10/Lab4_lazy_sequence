#pragma once

#include "exceptions.h"
#include <stdexcept> //базовый класс std::out_of_range

namespace lab2 { //пространство имен чтоб не было конфликтов

    template<typename T> //шаблонный класс
    class DynamicArray {
    private:
        T* data_;            //указатель на динамический массив
        size_t size_;        //текущее кол-во элементов 

    public:
        //создание из переданного массива
        DynamicArray(T* items, size_t count) : size_(count) {
            if (count == 0) {
                data_ = nullptr;
                return;
            }
            data_ = new T[size_];
            for (size_t i = 0; i < count; ++i) {
                data_[i] = items[i];
            }
        }

        //создание пустого массива заданного размера
        explicit DynamicArray(size_t size) : size_(size) {
            if (size == 0) {
                data_ = nullptr;
                return;
            }
            data_ = new T[size_];
            for (size_t i = 0; i < size; ++i) {
                data_[i] = T(); //T() - значение по умолчанию (0 для int, пустая строка для string)
            }
        }

        //копирующий конструктор
        DynamicArray(const DynamicArray<T>& other) : size_(other.size_) {
            if (size_ == 0) {
                data_ = nullptr;
                return;
            }
            data_ = new T[size_];
            for (size_t i = 0; i < size_; ++i) {
                data_[i] = other.data_[i];
            }
        }

        //перемещающий конструктор
        DynamicArray(DynamicArray<T>&& other) noexcept : data_(other.data_), size_(other.size_) {
            other.data_ = nullptr;
            other.size_ = 0;
        }

        //деструктор
        ~DynamicArray() {
            delete[] data_;
        }

        //оператор присваивания
        DynamicArray<T>& operator=(const DynamicArray<T>& other) {
            if (this != &other) {
                delete[] data_;
                size_ = other.size_;
                if (size_ == 0) {
                    data_ = nullptr;
                }
                else {
                    data_ = new T[size_];
                    for (size_t i = 0; i < size_; ++i) {
                        data_[i] = other.data_[i];
                    }
                }
            }
            return *this;
        }

        //получение элемента по индексу
        T Get(size_t index) const {
            if (index >= size_) {
                throw IndexOutOfRange("Get: index out of range");
            }
            return data_[index];
        }

        //установка элемента по индексу
        void Set(size_t index, const T& value) {
            if (index >= size_) {
                throw IndexOutOfRange("Set: index out of range");
            }
            data_[index] = value;
        }

        //получение размера
        size_t GetSize() const {
            return size_;
        }

        //изменение размера (пересоздает массив с новым размером)
        void Resize(size_t new_size) {
            if (new_size == size_) return;

            T* new_data = nullptr;
            if (new_size > 0) {
                new_data = new T[new_size];

                //копируем старые элементы
                size_t copy_size = (size_ < new_size) ? size_ : new_size;
                for (size_t i = 0; i < copy_size; ++i) {
                    new_data[i] = std::move(data_[i]);
                }

                //инициализируем новые элементы значениями по умолчанию
                for (size_t i = copy_size; i < new_size; ++i) {
                    new_data[i] = T();
                }
            }

            delete[] data_;
            data_ = new_data;
            size_ = new_size;
        }

        //доступ по индексу 
        T& operator[](size_t index) {
            if (index >= size_) {
                throw IndexOutOfRange("operator[]: index out of range");
            }
            return data_[index];
        }

        //для константных
        const T& operator[](size_t index) const {
            if (index >= size_) {
                throw IndexOutOfRange("operator[]: index out of range");
            }
            return data_[index];
        }
    };

} //namespace lab2