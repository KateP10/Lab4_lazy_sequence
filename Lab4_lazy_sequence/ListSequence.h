#pragma once

#include "sequence.h"
#include "linked_list.h"

namespace lab2 {

    template<typename T>
    class ListSequenceBase : public Sequence<T> { //абстрактный класс, публичное наследование от Sequence
    protected:
        LinkedList<T>* data_; //указатель на связный список

        //конструкторы
        explicit ListSequenceBase(LinkedList<T>* list) : data_(list) {}           //использует готовый список (забирает владение)
        ListSequenceBase() : data_(new LinkedList<T>()) {}                                //создает пустую последовательность
        ListSequenceBase(T* items, size_t count) : data_(new LinkedList<T>(items, count)) {} //создает из массива элементов
        ListSequenceBase(const ListSequenceBase& other) : data_(new LinkedList<T>(*other.data_)) {} //копирование
        ListSequenceBase(ListSequenceBase&& other) noexcept : data_(other.data_) {        //перемещение
            other.data_ = nullptr;
        }

        //виртуальный метод Instance - возвращает указатель на объект, с которым будут работать операции
        //для mutable возвращает this (изменяет текущий объект)
        //для immutable возвращает копию (создает новый объект)
        virtual ListSequenceBase<T>* Instance() = 0;
        virtual const ListSequenceBase<T>* Instance() const = 0;

        //виртуальный метод InstanceMutable - возвращает изменяемый указатель даже из const контекста
        //для mutable возвращает this (const_cast)
        //для immutable возвращает новую копию
        virtual ListSequenceBase<T>* InstanceMutable() const = 0;

    public:
        virtual ~ListSequenceBase() { //виртуальный деструктор
            delete data_;
        }

        //override - переопределяет виртуальный метод базового класса
        const T& GetFirst() const override { //возвращает первый элемент
            if (data_->GetLength() == 0) {
                throw EmptyContainerError("ListSequence is empty");
            }
            return data_->GetFirst();
        }

        const T& GetLast() const override { //возвращает последний элемент
            if (data_->GetLength() == 0) {
                throw EmptyContainerError("ListSequence is empty");
            }
            return data_->GetLast();
        }

        const T& Get(size_t index) const override { //возвращает элемент по индексу
            return data_->Get(index);
        }

        size_t GetLength() const override { //возвращает размер последовательности
            return data_->GetLength();
        }

        Sequence<T>* GetSubsequence(size_t startIndex, size_t endIndex) const override {
            if (startIndex > endIndex || endIndex >= data_->GetLength()) {
                throw IndexOutOfRange("GetSubsequence: invalid indices");
            }

            // Создаем новую пустую последовательность правильного типа
            ListSequenceBase<T>* result = static_cast<ListSequenceBase<T>*>(CreateEmpty());

            // Копируем элементы, используя итератор по текущей последовательности
            size_t idx = 0;
            for (const auto& item : *this) {
                if (idx >= startIndex && idx <= endIndex)
                    result->data_->Append(item);
                if (idx > endIndex) break;
                ++idx;
            }
            return result;
        }

        //добавляет элемент в конец
        Sequence<T>* Append(const T& item) override {
            ListSequenceBase<T>* target = Instance();
            target->data_->Append(item);
            return target;
        }

        //добавляет элемент в начало
        Sequence<T>* Prepend(const T& item) override {
            ListSequenceBase<T>* target = Instance();
            target->data_->Prepend(item);
            return target;
        }

        //вставляет элемент по индексу
        Sequence<T>* InsertAt(const T& item, size_t index) override {
            ListSequenceBase<T>* target = Instance();
            target->data_->InsertAt(item, index);
            return target;
        }

        //удаляет элемент по индексу
        Sequence<T>* RemoveAt(size_t index) override {
            ListSequenceBase<T>* target = Instance();
            target->data_->RemoveAt(index);
            return target;
        }

        //сцепляет две последовательности
        Sequence<T>* Concat(const Sequence<T>& other) const override {
            ListSequenceBase<T>* result = static_cast<ListSequenceBase<T>*>(CreateEmpty());

            for (const auto& item : *this) {
                Sequence<T>* temp = result->Append(item);
                if (temp != result) {
                    delete result;
                    result = static_cast<ListSequenceBase<T>*>(temp);
                }
            }

            for (const auto& item : other) {
                Sequence<T>* temp = result->Append(item);
                if (temp != result) {
                    delete result;
                    result = static_cast<ListSequenceBase<T>*>(temp);
                }
            }

            return result;
        }

        //удаляет элементы и вставляет новые
        //start - начальная позиция, count - количество удаляемых элементов, replacement - последовательность для вставки
        Sequence<T>* Slice(size_t start, size_t count, const Sequence<T>& replacement) override {
            size_t len = this->GetLength();

            if (start >= len) {
                throw IndexOutOfRange("Slice: start index out of range");
            }

            ListSequenceBase<T>* target = Instance();

            size_t end = std::min(start + count, len);
            size_t remove_count = end - start;

            for (size_t i = 0; i < remove_count; ++i) {
                target->RemoveAt(start);
            }

            for (const auto& item : replacement) {
                target->InsertAt(item, start++);
            }

            return target;
        }

        //non-const итератор - для изменения элементов
        class Iterator : public IEnumerator<T> {
        private:
            LinkedList<T>* list_;  //указатель на массив
            size_t index_;         //текущее положение

        public:
            Iterator(LinkedList<T>* list) : list_(list), index_(0) { //конструктор
                if (!list_) {
                    throw std::invalid_argument("Iterator: list is null");
                }
            }

            bool MoveNext() override {  //переход к следующему элементу
                if (index_ < list_->GetLength()) {
                    ++index_;
                    return index_ <= list_->GetLength();
                }
                return false;
            } //возвращает true, если есть следующий элемент, возвращает false, если достигнут конец

            T& Current() override { //возвращает текущий элемент (non-const)
                if (index_ == 0 || index_ > list_->GetLength()) {
                    throw std::runtime_error("Invalid iterator position");
                }
                return list_->Get(index_ - 1);
            }

            const T& Current() const override { //const
                if (index_ == 0 || index_ > list_->GetLength()) {
                    throw std::runtime_error("Invalid iterator position");
                }
                return list_->Get(index_ - 1);
            }

            void Reset() override { //сброс в начальное положение
                index_ = 0;
            }
        };

        //const итератор - только для чтения
        class ConstIterator : public IEnumerator<const T> {
        private:
            const LinkedList<T>* list_;
            size_t index_;

        public:
            ConstIterator(const LinkedList<T>* list) : list_(list), index_(0) {
                if (!list_) {
                    throw std::invalid_argument("ConstIterator: list is null");
                }
            }

            bool MoveNext() override {
                if (index_ < list_->GetLength()) {
                    ++index_;
                    return index_ <= list_->GetLength();
                }
                return false;
            }

            const T& Current() override {
                if (index_ == 0 || index_ > list_->GetLength()) {
                    throw std::runtime_error("Invalid iterator position");
                }
                return list_->Get(index_ - 1);
            }

            const T& Current() const override {
                if (index_ == 0 || index_ > list_->GetLength()) {
                    throw std::runtime_error("Invalid iterator position");
                }
                return list_->Get(index_ - 1);
            }

            void Reset() override {
                index_ = 0;
            }
        };

        //non-const версия - для изменения объектов
        IEnumerator<T>* GetEnumerator() override {
            return new Iterator(data_);
        }

        //const версия - только для чтения
        IEnumerator<const T>* GetEnumerator() const override {
            return new ConstIterator(data_);
        }

        //std::function<void(const T&)> -функциональный объект, принимающий const T& и возвращающий void
        void ForEach(std::function<void(const T&)> func) const override { //применяет функцию к каждому элементу
            for (size_t i = 0; i < data_->GetLength(); ++i) {
                func(data_->Get(i));
            }
        }

    protected:
        LinkedList<T>* GetData() const { return data_; } //возвращает указатель на список

        virtual Sequence<T>* CreateEmpty() const override = 0;
    };

    //изменяемая последовательность на основе списка
    template<typename T>
    class MutableListSequence : public ListSequenceBase<T> {
    public:
        using ListSequenceBase<T>::ListSequenceBase; //наследует конструкторы базового класса

        //шаблонный метод для создания пустой последовательности другого типа (для Map, Zip)
        template<typename U>
        Sequence<U>* CreateEmpty() const {
            return new MutableListSequence<U>();
        }

    protected:
        //для mutable возвращаем this (изменяем текущий объект)
        ListSequenceBase<T>* Instance() override {
            return this;
        }

        //константная версия
        const ListSequenceBase<T>* Instance() const override {
            return this;
        }

        //для mutable из const контекста возвращаем this через const_cast
        ListSequenceBase<T>* InstanceMutable() const override {
            return const_cast<MutableListSequence<T>*>(this);
        }

        Sequence<T>* CreateEmpty() const override {
            return new MutableListSequence<T>();
        }
    };

    //неизменяемая последовательность на основе списка
    template<typename T>
    class ImmutableListSequence : public ListSequenceBase<T> {
    public:
        using ListSequenceBase<T>::ListSequenceBase;

        //шаблонный метод для создания пустой последовательности другого типа (для Map, Zip)
        template<typename U>
        Sequence<U>* CreateEmpty() const {
            return new ImmutableListSequence<U>();
        }

    protected:
        //для immutable создаем копию и возвращаем её
        ListSequenceBase<T>* Instance() override {
            return new ImmutableListSequence<T>(*this);
        }

        //константная версия
        const ListSequenceBase<T>* Instance() const override {
            return new ImmutableListSequence<T>(*this);
        }

        //для immutable из const контекста создаем новую копию
        ListSequenceBase<T>* InstanceMutable() const override {
            return new ImmutableListSequence<T>(*this);
        }

        Sequence<T>* CreateEmpty() const override {
            return new ImmutableListSequence<T>();
        }
    };

} // namespace lab2