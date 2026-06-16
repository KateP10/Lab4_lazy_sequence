#pragma once

#include "exceptions.h"
#include <stdexcept> //std::runtime_error
#include <utility>   //std::move
#include <iterator>  //std::forward_iterator_tag

namespace lab2 {

    template<typename T>
    class LinkedList {
    private:
        struct Node {
            T data;
            Node* next;
            Node(const T& value) : data(value), next(nullptr) {}
            Node(T&& value) : data(std::move(value)), next(nullptr) {}
        };

        Node* head_;
        Node* tail_;
        size_t size_;

        void Clear() {
            Node* current = head_;
            while (current != nullptr) {
                Node* next = current->next;
                delete current;
                current = next;
            }
            head_ = tail_ = nullptr;
            size_ = 0;
        }

        Node* GetNode(size_t index) {
            if (index >= size_)
                throw IndexOutOfRange("GetNode: index out of range");
            Node* current = head_;
            for (size_t i = 0; i < index; ++i)
                current = current->next;
            return current;
        }

        const Node* GetNode(size_t index) const {
            if (index >= size_)
                throw IndexOutOfRange("GetNode: index out of range");
            const Node* current = head_;
            for (size_t i = 0; i < index; ++i)
                current = current->next;
            return current;
        }

    public:
        //итераторы
        class Iterator {
        private:
            Node* current_;
        public:
            using iterator_category = std::forward_iterator_tag;
            using value_type = T;
            using difference_type = std::ptrdiff_t;
            using pointer = T*;
            using reference = T&;

            Iterator(Node* node) : current_(node) {}
            T& operator*() const { return current_->data; }
            T* operator->() const { return &current_->data; }
            Iterator& operator++() { current_ = current_->next; return *this; }
            Iterator operator++(int) { Iterator tmp = *this; ++(*this); return tmp; }
            bool operator==(const Iterator& other) const { return current_ == other.current_; }
            bool operator!=(const Iterator& other) const { return !(*this == other); }
        };

        class ConstIterator {
        private:
            const Node* current_;
        public:
            using iterator_category = std::forward_iterator_tag;
            using value_type = const T;
            using difference_type = std::ptrdiff_t;
            using pointer = const T*;
            using reference = const T&;

            ConstIterator(const Node* node) : current_(node) {}
            const T& operator*() const { return current_->data; }
            const T* operator->() const { return &current_->data; }
            ConstIterator& operator++() { current_ = current_->next; return *this; }
            ConstIterator operator++(int) { ConstIterator tmp = *this; ++(*this); return tmp; }
            bool operator==(const ConstIterator& other) const { return current_ == other.current_; }
            bool operator!=(const ConstIterator& other) const { return !(*this == other); }
        };

        Iterator begin() { return Iterator(head_); }
        Iterator end() { return Iterator(nullptr); }
        ConstIterator begin() const { return ConstIterator(head_); }
        ConstIterator end() const { return ConstIterator(nullptr); }

        //конструкторы 
        LinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}

        LinkedList(T* items, size_t count) : head_(nullptr), tail_(nullptr), size_(0) {
            for (size_t i = 0; i < count; ++i)
                Append(items[i]);
        }

        LinkedList(const LinkedList<T>& other) : head_(nullptr), tail_(nullptr), size_(0) {
            Node* current = other.head_;
            while (current != nullptr) {
                Append(current->data);
                current = current->next;
            }
        }

        LinkedList(LinkedList<T>&& other) noexcept : head_(other.head_), tail_(other.tail_), size_(other.size_) {
            other.head_ = nullptr;
            other.tail_ = nullptr;
            other.size_ = 0;
        }

        ~LinkedList() { Clear(); }

        //базовые операции
        const T& GetFirst() const {
            if (size_ == 0) throw EmptyContainerError("GetFirst: list is empty");
            return head_->data;
        }

        T& GetFirst() {
            if (size_ == 0) throw EmptyContainerError("GetFirst: list is empty");
            return head_->data;
        }

        const T& GetLast() const {
            if (size_ == 0) throw EmptyContainerError("GetLast: list is empty");
            return tail_->data;
        }

        T& GetLast() {
            if (size_ == 0) throw EmptyContainerError("GetLast: list is empty");
            return tail_->data;
        }

        const T& Get(size_t index) const {
            if (index >= size_) throw IndexOutOfRange("Get: index out of range");
            const Node* current = GetNode(index);
            return current->data;
        }

        T& Get(size_t index) {
            if (index >= size_) throw IndexOutOfRange("Get: index out of range");
            Node* current = GetNode(index);
            return current->data;
        }

        size_t GetLength() const { return size_; }

        LinkedList<T> GetSubList(size_t startIndex, size_t endIndex) const {
            if (startIndex > endIndex || endIndex >= size_)
                throw IndexOutOfRange("GetSubList: invalid indices");
            LinkedList<T> result;
            const Node* current = GetNode(startIndex);
            for (size_t i = startIndex; i <= endIndex; ++i) {
                result.Append(current->data);
                current = current->next;
            }
            return result;
        }

        void Append(const T& item) {
            Node* new_node = new Node(item);
            if (size_ == 0) {
                head_ = tail_ = new_node;
            }
            else {
                tail_->next = new_node;
                tail_ = new_node;
            }
            ++size_;
        }

        void Prepend(const T& item) {
            Node* new_node = new Node(item);
            if (size_ == 0) {
                head_ = tail_ = new_node;
            }
            else {
                new_node->next = head_;
                head_ = new_node;
            }
            ++size_;
        }

        void InsertAt(const T& item, size_t index) {
            if (index > size_)
                throw IndexOutOfRange("InsertAt: index out of range");
            if (index == 0) {
                Prepend(item);
            }
            else if (index == size_) {
                Append(item);
            }
            else {
                Node* prev = GetNode(index - 1);
                Node* new_node = new Node(item);
                new_node->next = prev->next;
                prev->next = new_node;
                ++size_;
            }
        }

        void RemoveAt(size_t index) {
            if (index >= size_)
                throw IndexOutOfRange("RemoveAt: index out of range");
            if (index == 0) {
                Node* to_delete = head_;
                head_ = head_->next;
                delete to_delete;
                if (size_ == 1) tail_ = nullptr;
            }
            else {
                Node* prev = GetNode(index - 1);
                Node* to_delete = prev->next;
                prev->next = to_delete->next;
                if (to_delete == tail_) tail_ = prev;
                delete to_delete;
            }
            --size_;
        }

        LinkedList<T> Concat(const LinkedList<T>& other) const {
            LinkedList<T> result(*this);
            Node* current = other.head_;
            while (current != nullptr) {
                result.Append(current->data);
                current = current->next;
            }
            return result;
        }

        T& operator[](size_t index) { return GetNode(index)->data; }
        const T& operator[](size_t index) const { return GetNode(index)->data; }
    };

} // namespace lab2