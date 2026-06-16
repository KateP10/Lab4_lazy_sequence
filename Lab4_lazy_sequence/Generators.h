#ifndef GENERATORS_H
#define GENERATORS_H

#include "IGenerator.h"
#include "Ordinal.h"
#include "array_sequence.h"       
#include "Sequence.h"             
#include "Option.h"               
#include <functional>
#include <stdexcept>
#include <vector>
#include <memory>

namespace lab2 {

    //1. FunctionGenerator (f: size_t -> T) 
    template <typename T>
    class FunctionGenerator : public IGenerator<T> {
        std::function<T(size_t)> func; //функция, которая по индексу возвращает значение элемента
        bool infinite; //флаг: true для бесконечной, false для конечной
        size_t limit; //количество элементов (для конечной версии)
        mutable MutableArraySequence<T>* cache;   //кэш
    public:
        //бесконечная версия
        FunctionGenerator(std::function<T(size_t)> f) : func(f), infinite(true), limit(0), cache(new MutableArraySequence<T>()) {}
        //конечная версия (до limit-1)
        FunctionGenerator(std::function<T(size_t)> f, size_t limit) : func(f), infinite(false), limit(limit), cache(new MutableArraySequence<T>()) {}

        ~FunctionGenerator() { delete cache; }

        T Get(const Ordinal& index) const override { //получение элемента
            if (!index.IsFinite())
                throw std::out_of_range("FunctionGenerator: index must be finite");
            size_t i = index.GetFinitePart();
            if (!infinite && i >= limit)
                throw std::out_of_range("FunctionGenerator: index out of range");

            //пока в кэше нет элемента с индексом i, вызываем func(cur) и добавляем результат. Для конечной версии останавливаемся, когда достигнут limit
            while (cache->GetLength() <= i) {
                size_t cur = cache->GetLength();
                if (!infinite && cur >= limit) break;
                cache->Append(func(cur));
            }
            if (i < cache->GetLength())
                return cache->Get(i);
            throw std::out_of_range("FunctionGenerator: index out of range");
        }

        Ordinal GetLength() const override { //для бесконечной возвращаем w, для конечной – конкретное число
            return infinite ? Ordinal::Omega() : Ordinal(limit);
        }

        std::shared_ptr<IGenerator<T>> Clone() const override { //создаем копию генератора с тем же состоянием кэша
            auto copy = std::make_shared<FunctionGenerator<T>>(func, limit);
            copy->infinite = infinite;
            for (size_t i = 0; i < cache->GetLength(); ++i)
                copy->cache->Append(cache->Get(i));
            return copy;
        }
    };

    //2. VectorGenerator 
    template <typename T>
    class VectorGenerator : public IGenerator<T> {
        std::vector<T> data; //хранит копию вектора
    public:
        VectorGenerator(const std::vector<T>& v) : data(v) {}
        T Get(const Ordinal& index) const override {
            if (!index.IsFinite())
                throw std::out_of_range("VectorGenerator: index must be finite");
            size_t i = index.GetFinitePart();
            if (i >= data.size())
                throw std::out_of_range("VectorGenerator: index out of range");
            return data[i];
        }
        Ordinal GetLength() const override { return Ordinal(data.size()); } //длина равна размеру вектора
        std::shared_ptr<IGenerator<T>> Clone() const override {
            return std::make_shared<VectorGenerator<T>>(data); //копирует вектор внутрь нового генератора
        }
    };

    //3. RepeatGenerator 
    template <typename T>
    class RepeatGenerator : public IGenerator<T> {
        T value;
    public:
        RepeatGenerator(const T& v) : value(v) {} //хранит значение, которое будет возвращаться на любой конечный запрос
        T Get(const Ordinal& index) const override {
            if (!index.IsFinite())
                throw std::out_of_range("RepeatGenerator: index must be finite");
            return value;
        }
        Ordinal GetLength() const override { return Ordinal::Omega(); } //длина w (бесконечность)
        std::shared_ptr<IGenerator<T>> Clone() const override {
            return std::make_shared<RepeatGenerator<T>>(value); //просто копирует значение
        }
    };

    //4. FibonacciGenerator 
    class FibonacciGenerator : public IGenerator<unsigned long long> {
        mutable std::vector<unsigned long long> cache;
    public:
        unsigned long long Get(const Ordinal& index) const override { //вычисляет числа Фибоначчи до нужного индекса по мере необходимости
            if (!index.IsFinite())
                throw std::out_of_range("FibonacciGenerator: index must be finite");
            size_t n = index.GetFinitePart();
            while (cache.size() <= n) {
                size_t s = cache.size();
                if (s == 0) cache.push_back(0);
                else if (s == 1) cache.push_back(1);
                else cache.push_back(cache[s - 1] + cache[s - 2]);
            }
            return cache[n];
        }
        Ordinal GetLength() const override { return Ordinal::Omega(); } //бесконечная длина
        std::shared_ptr<IGenerator<unsigned long long>> Clone() const override {
            auto copy = std::make_shared<FibonacciGenerator>();
            copy->cache = cache;
            return copy;
        }
    };

    //5. ConcatGenerator
    template <typename T>
    class ConcatGenerator : public IGenerator<T> {
        std::shared_ptr<IGenerator<T>> left, right; //хранит левый и правый генераторы
    public:
        ConcatGenerator(std::shared_ptr<IGenerator<T>> l, std::shared_ptr<IGenerator<T>> r) : left(l), right(r) {}
        //если индекс меньше длины левого генератора – берем из левого 
        //иначе пытаемся вычесть длину левого из индекса(TrySubtractLeftLength). Если вычитание успешно, запрашиваем элемент из правого генератора с полученным смещением
        //это корректно работает, даже если левый генератор бесконечен (тогда index < leftLen всегда истинно, и до правого мы никогда не дойдем)
        T Get(const Ordinal& index) const override {
            Ordinal leftLen = left->GetLength();
            if (index < leftLen)
                return left->Get(index);
            Ordinal rightIndex;
            if (!index.TrySubtractLeftLength(leftLen, rightIndex))
                throw std::out_of_range("ConcatGenerator: index out of range");
            return right->Get(rightIndex);
        }
        Ordinal GetLength() const override { //для w + n = w
            return left->GetLength().Add(right->GetLength());
        }
        std::shared_ptr<IGenerator<T>> Clone() const override { //клонирует оба генератора
            return std::make_shared<ConcatGenerator<T>>(left->Clone(), right->Clone());
        }
    };

    //6. InsertAtGenerator 
    template <typename T>
    class InsertAtGenerator : public IGenerator<T> {
        //source – исходный генератор
        //inserted – генератор, который вставляется
        //insertIndex – индекс, начиная с которого будет вставлен inserted
        std::shared_ptr<IGenerator<T>> source, inserted;
        size_t insertIndex;
    public:
        InsertAtGenerator(std::shared_ptr<IGenerator<T>> src, std::shared_ptr<IGenerator<T>> ins, size_t idx) : source(src), inserted(ins), insertIndex(idx) {}
        T Get(const Ordinal& index) const override {
            //если до вставки – берем из source без изменений
            //если попадает в диапазон вставленного генератора – берем из inserted со смещением
            //если после вставки – берем из source со смещением - insLen
            if (index.IsFinite()) {
                size_t i = index.GetFinitePart();
                if (i < insertIndex) return source->Get(Ordinal(i));
                size_t insLen = inserted->GetLength().IsFinite() ? inserted->GetLength().GetFinitePart() : 0;
                if (i < insertIndex + insLen) return inserted->Get(Ordinal(i - insertIndex));
                return source->Get(Ordinal(i - insLen));
            }
            //w + n
            //если исходный генератор бесконечен и мы получили индекс вида w + n, то считаем, что вставка конечного генератора не меняет w, а сдвигает элементы после w
            if (source->GetLength().IsInfinite() && index.GetOmegaPart() == 1)
                //дает доступ к элементам исходного генератора, которые после w оказались на позициях w + insertIndex + n
                return source->Get(Ordinal(insertIndex + index.GetFinitePart()));
            throw std::out_of_range("InsertAtGenerator: ordinal index out of range");
        }
        Ordinal GetLength() const override {
            Ordinal srcLen = source->GetLength();
            Ordinal insLen = inserted->GetLength();
            if (srcLen.IsInfinite()) return srcLen; //источник бесконечен – результат остаётся w
            if (insLen.IsInfinite()) return insLen.Add(srcLen); //вставка бесконечна – получаем w + srcLen
            return Ordinal(srcLen.GetFinitePart() + insLen.GetFinitePart()); //оба конечны – сумма длин
        }
        std::shared_ptr<IGenerator<T>> Clone() const override {
            return std::make_shared<InsertAtGenerator<T>>(source->Clone(), inserted->Clone(), insertIndex);
        }
    };

    //7. RemoveAtGenerator
    template <typename T>
    class RemoveAtGenerator : public IGenerator<T> {
        std::shared_ptr<IGenerator<T>> source; //исходный генератор
        size_t removeIndex; //индекс удаляемого элемента
    public:
        RemoveAtGenerator(std::shared_ptr<IGenerator<T>> src, size_t idx) : source(src), removeIndex(idx) {}
        //для индексов до удаляемого – без изменений. Для индексов после – запрашиваем из исходного со сдвигом +1 (пропуская удаленный элемент)
        T Get(const Ordinal& index) const override {
            if (!index.IsFinite())
                throw std::out_of_range("RemoveAtGenerator: index must be finite");
            size_t i = index.GetFinitePart();
            if (i < removeIndex) return source->Get(Ordinal(i));
            return source->Get(Ordinal(i + 1));
        }
        Ordinal GetLength() const override { //длина уменьшается на 1, если была конечной. Бесконечная остаётся бесконечной
            Ordinal len = source->GetLength();
            if (len.IsInfinite()) return len;
            if (len.GetFinitePart() == 0) return Ordinal(0);
            return Ordinal(len.GetFinitePart() - 1);
        }
        std::shared_ptr<IGenerator<T>> Clone() const override {
            return std::make_shared<RemoveAtGenerator<T>>(source->Clone(), removeIndex);
        }
    };

    //8. MapGenerator
    template <typename T, typename F>
    class MapGenerator : public IGenerator<decltype(std::declval<F>()(std::declval<T>()))> {
        using ResultType = decltype(std::declval<F>()(std::declval<T>()));
        std::shared_ptr<IGenerator<T>> src; //исходный генератор
        F func; //функция
    public:
        MapGenerator(std::shared_ptr<IGenerator<T>> s, F f) : src(s), func(f) {}
        ResultType Get(const Ordinal& index) const override { //применяет func к элементу, полученному из src
            return func(src->Get(index)); 
        }
        Ordinal GetLength() const override { return src->GetLength(); }
        std::shared_ptr<IGenerator<ResultType>> Clone() const override {
            return std::make_shared<MapGenerator>(src->Clone(), func);
        }
    };

    //9. ZipWithGenerator
    template <typename T, typename U, typename F>
    class ZipWithGenerator : public IGenerator<decltype(std::declval<F>()(std::declval<T>(), std::declval<U>()))> {
        using ResultType = decltype(std::declval<F>()(std::declval<T>(), std::declval<U>()));
        //хранит два исходных генератора и функцию двух аргументов
        std::shared_ptr<IGenerator<T>> srcA;
        std::shared_ptr<IGenerator<U>> srcB;
        F func;
    public:
        ZipWithGenerator(std::shared_ptr<IGenerator<T>> a, std::shared_ptr<IGenerator<U>> b, F f) : srcA(a), srcB(b), func(f) {}
        ResultType Get(const Ordinal& index) const override { //вызывает func от элементов, полученных из обоих генераторов
            return func(srcA->Get(index), srcB->Get(index));
        }
        Ordinal GetLength() const override { //длина равна длине более короткой последовательности
            Ordinal la = srcA->GetLength(), lb = srcB->GetLength();
            return (la < lb) ? la : lb;
        }
        std::shared_ptr<IGenerator<ResultType>> Clone() const override {
            return std::make_shared<ZipWithGenerator>(srcA->Clone(), srcB->Clone(), func);
        }
    };

    //10. SequenceGenerator (из Sequence<T>*)
    template <typename T>
    class SequenceGenerator : public IGenerator<T> {
        const Sequence<T>* seq; //последовательность
    public:
        SequenceGenerator(const Sequence<T>* s) : seq(s) {}
        T Get(const Ordinal& index) const override {
            if (!index.IsFinite())
                throw std::out_of_range("SequenceGenerator: index must be finite");
            size_t i = index.GetFinitePart();
            if (i >= seq->GetLength())
                throw std::out_of_range("SequenceGenerator: index out of range");
            return seq->Get(i);
        }
        Ordinal GetLength() const override { return Ordinal(seq->GetLength()); }
        std::shared_ptr<IGenerator<T>> Clone() const override {
            return std::make_shared<SequenceGenerator<T>>(seq);
        }
    };

} // namespace lab2

#endif