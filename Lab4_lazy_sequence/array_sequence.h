#pragma once

#include "sequence.h"
#include "dynamic_array.h"

namespace lab2 {

    //последовательность на основе динамического массива, абстрактный базовый класс дл€ mutable/immutable вариантов
    //size dynamic_array = capacity

    template<typename T>
    class ArraySequenceBase : public Sequence<T> {
    protected:
        DynamicArray<T>* data_; //указатель на динамический массив

        explicit ArraySequenceBase(DynamicArray<T>* arr) : data_(arr) {}
        ArraySequenceBase(T* items, size_t count) : data_(new DynamicArray<T>(items, count)) {}
        ArraySequenceBase() : data_(new DynamicArray<T>(0)) {}
        explicit ArraySequenceBase(size_t size) : data_(new DynamicArray<T>(size)) {}
        ArraySequenceBase(const ArraySequenceBase& other) : data_(new DynamicArray<T>(*other.data_)) {}
        ArraySequenceBase(ArraySequenceBase&& other) noexcept : data_(other.data_) {
            other.data_ = nullptr;
        }

        //виртуальный метод Instance - возвращает указатель на объект, с которым будут работать операции
        //дл€ mutable возвращает this (измен€ет текущий объект)
        //дл€ immutable возвращает копию (создает новый объект)
        virtual ArraySequenceBase<T>* Instance() = 0;
        virtual const ArraySequenceBase<T>* Instance() const = 0;

    public:
        virtual ~ArraySequenceBase() {
            delete data_;
        }

        T& Get(size_t index) {
            if (index >= data_->GetSize()) {
                throw IndexOutOfRange("Get: index out of range");
            }
            return (*data_)[index];
        }

        const T& Get(size_t index) const {
            if (index >= data_->GetSize()) {
                throw IndexOutOfRange("Get: index out of range");
            }
            return (*data_)[index];
        }

        T& GetFirst() {
            if (data_->GetSize() == 0) {
                throw EmptyContainerError("GetFirst: array is empty");
            }
            return (*data_)[0];
        }

        const T& GetFirst() const {
            if (data_->GetSize() == 0) {
                throw EmptyContainerError("GetFirst: array is empty");
            }
            return (*data_)[0];
        }

        T& GetLast() {
            if (data_->GetSize() == 0) {
                throw EmptyContainerError("GetLast: array is empty");
            }
            return (*data_)[data_->GetSize() - 1];
        }

        const T& GetLast() const {
            if (data_->GetSize() == 0) {
                throw EmptyContainerError("GetLast: array is empty");
            }
            return (*data_)[data_->GetSize() - 1];
        }

        size_t GetLength() const override {
            return data_->GetSize();
        }

        //итераторы
        class Iterator : public IEnumerator<T> {
        private:
            DynamicArray<T>* arr_;
            size_t index_;

        public:
            Iterator(DynamicArray<T>* arr) : arr_(arr), index_(0) {
                if (!arr_) {
                    throw std::invalid_argument("Iterator: array is null");
                }
            }

            bool MoveNext() override {
                if (index_ < arr_->GetSize()) {
                    ++index_;
                    return index_ <= arr_->GetSize();
                }
                return false;
            }

            T& Current() override {
                if (index_ == 0 || index_ > arr_->GetSize()) {
                    throw std::runtime_error("Invalid iterator position");
                }
                return (*arr_)[index_ - 1];
            }

            const T& Current() const override {
                if (index_ == 0 || index_ > arr_->GetSize()) {
                    throw std::runtime_error("Invalid iterator position");
                }
                return (*arr_)[index_ - 1];
            }

            void Reset() override {
                index_ = 0;
            }
        };

        class ConstIterator : public IEnumerator<const T> {
        private:
            const DynamicArray<T>* arr_;
            size_t index_;

        public:
            ConstIterator(const DynamicArray<T>* arr) : arr_(arr), index_(0) {
                if (!arr_) {
                    throw std::invalid_argument("ConstIterator: array is null");
                }
            }

            bool MoveNext() override {
                if (index_ < arr_->GetSize()) {
                    ++index_;
                    return index_ <= arr_->GetSize();
                }
                return false;
            }

            const T& Current() override {
                if (index_ == 0 || index_ > arr_->GetSize()) {
                    throw std::runtime_error("Invalid iterator position");
                }
                return (*arr_)[index_ - 1];
            }

            const T& Current() const override {
                if (index_ == 0 || index_ > arr_->GetSize()) {
                    throw std::runtime_error("Invalid iterator position");
                }
                return (*arr_)[index_ - 1];
            }

            void Reset() override {
                index_ = 0;
            }
        };

        IEnumerator<T>* GetEnumerator() override {
            return new Iterator(data_);
        }

        IEnumerator<const T>* GetEnumerator() const override {
            return new ConstIterator(data_);
        }

        void ForEach(std::function<void(const T&)> func) const override {
            for (size_t i = 0; i < data_->GetSize(); ++i) {
                func(data_->Get(i));
            }
        }

        Sequence<T>* GetSubsequence(size_t startIndex, size_t endIndex) const override {
            if (startIndex > endIndex || endIndex >= data_->GetSize()) {
                throw IndexOutOfRange("GetSubsequence: invalid indices");
            }
            size_t new_size = endIndex - startIndex + 1;

            ArraySequenceBase<T>* result = static_cast<ArraySequenceBase<T>*>(CreateEmpty());
            result->data_->Resize(new_size);
            for (size_t i = 0; i < new_size; ++i) {
                result->data_->Set(i, data_->Get(startIndex + i));
            }
            return result;
        }

        //добавл€ет элемент в конец
        Sequence<T>* Append(const T& item) override {
            ArraySequenceBase<T>* target = Instance();
            size_t new_size = target->data_->GetSize() + 1;
            target->data_->Resize(new_size);
            target->data_->Set(new_size - 1, item);
            return target;
        }

        //добавл€ет элемент в начало
        Sequence<T>* Prepend(const T& item) override {
            ArraySequenceBase<T>* target = Instance();
            size_t size = target->data_->GetSize();
            target->data_->Resize(size + 1);
            for (size_t i = size; i > 0; --i) {
                target->data_->Set(i, target->data_->Get(i - 1));
            }
            target->data_->Set(0, item);
            return target;
        }

        //вставл€ет элемент по индексу
        Sequence<T>* InsertAt(const T& item, size_t index) override {
            if (index > data_->GetSize()) {
                throw IndexOutOfRange("InsertAt: index out of range");
            }
            ArraySequenceBase<T>* target = Instance();
            size_t size = target->data_->GetSize();
            target->data_->Resize(size + 1);
            for (size_t i = size; i > index; --i) {
                target->data_->Set(i, target->data_->Get(i - 1));
            }
            target->data_->Set(index, item);
            return target;
        }

        //удал€ет элемент по индексу
        Sequence<T>* RemoveAt(size_t index) override {
            if (index >= data_->GetSize()) {
                throw IndexOutOfRange("RemoveAt: index out of range");
            }
            ArraySequenceBase<T>* target = Instance();
            size_t size = target->data_->GetSize();
            for (size_t i = index; i < size - 1; ++i) {
                target->data_->Set(i, target->data_->Get(i + 1));
            }
            target->data_->Resize(size - 1);
            return target;
        }

        //сцепл€ет две последовательности
        Sequence<T>* Concat(const Sequence<T>& other) const override {
            Sequence<T>* result = this->CreateEmpty();

            for (const auto& item : *this) {
                Sequence<T>* temp = result->Append(item);
                if (temp != result) { delete result; result = temp; }
            }

            for (const auto& item : other) {
                Sequence<T>* temp = result->Append(item);
                if (temp != result) { delete result; result = temp; }
            }

            return result;
        }

        //удал€ет элементы и вставл€ет новые 
        Sequence<T>* Slice(size_t start, size_t count, const Sequence<T>& replacement) override {
            size_t len = this->GetLength();

            if (start >= len) {
                throw IndexOutOfRange("Slice: start index out of range");
            }

            size_t end = std::min(start + count, len);
            size_t remove_count = end - start;
            size_t insert_count = replacement.GetLength();
            size_t new_len = len - remove_count + insert_count;

            DynamicArray<T>* new_data = new DynamicArray<T>(new_len);
            size_t pos = 0;

            //копируем первые start элементов
            for (size_t i = 0; i < start; ++i) {
                new_data->Set(pos++, this->Get(i));
            }

            //вставл€ем replacement
            for (const auto& item : replacement) {
                new_data->Set(pos++, item);
            }

            //копируем хвост
            for (size_t i = end; i < len; ++i) {
                new_data->Set(pos++, this->Get(i));
            }

            ArraySequenceBase<T>* target = Instance();
            delete target->data_;
            target->data_ = new_data;

            return target;
        }

    protected:
        DynamicArray<T>* GetData() const { return data_; }

        virtual Sequence<T>* CreateEmpty() const override = 0;
    };

    //mutableArraySequence
    template<typename T>
    class MutableArraySequence : public ArraySequenceBase<T> {
    public:
        using ArraySequenceBase<T>::ArraySequenceBase;

        //метод Set дл€ установки элемента по индексу (нужен дл€ LinearForm)
        void Set(size_t index, const T& value) {
            if (index >= this->GetLength()) {
                throw IndexOutOfRange("MutableArraySequence::Set: index out of range");
            }
            this->data_->Set(index, value);
        }

        //шаблонный метод дл€ создани€ пустой последовательности другого типа (дл€ Map, Zip)
        template<typename U>
        Sequence<U>* CreateEmpty() const {
            return new MutableArraySequence<U>();
        }

    protected:
        //дл€ mutable возвращаем this (измен€ем текущий объект)
        ArraySequenceBase<T>* Instance() override {
            return this;
        }

        //константна€ верси€
        const ArraySequenceBase<T>* Instance() const override {
            return this;
        }

        Sequence<T>* CreateEmpty() const override {
            return new MutableArraySequence<T>();
        }
    };

    //immutableArraySequence
    template<typename T>
    class ImmutableArraySequence : public ArraySequenceBase<T> {
    public:
        using ArraySequenceBase<T>::ArraySequenceBase;

        //шаблонный метод дл€ создани€ пустой последовательности другого типа (дл€ Map, Zip и др.)
        template<typename U>
        Sequence<U>* CreateEmpty() const {
            return new ImmutableArraySequence<U>();
        }

    protected:
        //дл€ immutable создаем копию и возвращаем еЄ
        ArraySequenceBase<T>* Instance() override {
            return new ImmutableArraySequence<T>(*this);
        }

        //константна€ верси€
        const ArraySequenceBase<T>* Instance() const override {
            return new ImmutableArraySequence<T>(*this);
        }

        Sequence<T>* CreateEmpty() const override {
            return new ImmutableArraySequence<T>();
        }
    };

} // namespace lab2