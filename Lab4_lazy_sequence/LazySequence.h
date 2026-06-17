#ifndef LAZYSEQUENCE_HPP
#define LAZYSEQUENCE_HPP

#include "IGenerator.h"
#include "Generators.h"      
#include "Ordinal.h"
#include "Option.h"
#include <functional> //std::function
#include <memory> //std::shared_ptr и std::make_shared
#include <sstream> 

namespace lab2 {

    template <typename T>
    class LazySequence {
    public:
        //explicit запрещает неявное преобразование из shared_ptr в LazySequence
        //принимает готовый генератор и сохраняет его в приватном поле generator
        explicit LazySequence(std::shared_ptr<IGenerator<T>> gen) : generator(gen) {} //конструктор
        LazySequence() : generator(std::make_shared<VectorGenerator<T>>(std::vector<T>())) {} //создает пустую последовательность(конечную, длиной 0)

        static LazySequence<T> FromVector(const std::vector<T>& v) { //создает ленивую последовательность из готового вектора (конечная длина)
            return LazySequence<T>(std::make_shared<VectorGenerator<T>>(v));
        }
        static LazySequence<T> Repeat(const T& value) { //создает бесконечную последовательность, состоящую из одного повторяющегося значения
            return LazySequence<T>(std::make_shared<RepeatGenerator<T>>(value));
        }
        static LazySequence<T> fromFunc(std::function<T(size_t)> f) { //создание последовательности из функции от индекса (бесконечная)
            return LazySequence<T>(std::make_shared<FunctionGenerator<T>>(f));
        }
        static LazySequence<T> fromFunc(std::function<T(size_t)> f, size_t limit) { //создание последовательности из функции от индекса (конечная)
            return LazySequence<T>(std::make_shared<FunctionGenerator<T>>(f, limit));
        }

        T get(size_t index) const { return generator->Get(Ordinal(index)); } //возвращает элемент по конечному индексу, преобразуя его в Ordinal
        T get(const Ordinal& index) const { return generator->Get(index); } //возвращает элемент по ординальному индексу

        Option<T> maybeGet(size_t index) const { //возвращает Some(значение), если элемент есть, иначе None
            try { return Option<T>(get(index)); }
            catch (...) { return None<T>(); }
        }

        bool isEnded() const { return false; }
        size_t materializedCount() const { return 0; }

        Ordinal GetLength() const { return generator->GetLength(); } //возвращает длину (конечную или бесконечную в виде Ordinal)
        bool IsInfinite() const { return generator->IsInfinite(); } //конечная/бесконечная

        //каждая операция создает новый генератор и оборачивает его в LazySequence
        LazySequence<T> Append(const T& item) const { //добавляет один элемент в конец
            auto one = std::make_shared<VectorGenerator<T>>(std::vector<T>{item});
            return LazySequence<T>(std::make_shared<ConcatGenerator<T>>(generator, one));
        }
        LazySequence<T> Prepend(const T& item) const {
            return InsertAt(item, 0);
        }
        LazySequence<T> Concat(const LazySequence<T>& other) const { //конкатенация двух последовательностей
            return LazySequence<T>(std::make_shared<ConcatGenerator<T>>(generator, other.generator));
        }
        LazySequence<T> InsertAt(const T& item, size_t index) const { //вставка одного элемента на позицию index
            auto one = std::make_shared<VectorGenerator<T>>(std::vector<T>{item});
            return LazySequence<T>(std::make_shared<InsertAtGenerator<T>>(generator, one, index));
        }
        LazySequence<T> RemoveAt(size_t index) const { //удаление элемента на позиции index (пропуск этого элемента)
            return LazySequence<T>(std::make_shared<RemoveAtGenerator<T>>(generator, index));
        }

        template <typename F>
        //тип результата выводится автоматически через decltype
        //создается MapGenerator, который при запросе элемента вызывает f(исходный_элемент)
        auto map(F&& f) const -> LazySequence<decltype(std::declval<F>()(std::declval<T>()))> { //применяет функцию f к каждому элементу
            using ResultType = decltype(f(std::declval<T>()));
            auto newGen = std::make_shared<MapGenerator<T, F>>(generator, std::forward<F>(f));
            return LazySequence<ResultType>(newGen);
        }

        template <typename U, typename F>
        static auto zipWith(const LazySequence<T>& a, const LazySequence<U>& b, F&& f) //поэлементно комбинирует две последовательности функцией f
            -> LazySequence<decltype(std::declval<F>()(std::declval<T>(), std::declval<U>()))>
        {
            using ResultType = decltype(f(std::declval<T>(), std::declval<U>()));
            auto newGen = std::make_shared<ZipWithGenerator<T, U, F>>(a.generator, b.generator, std::forward<F>(f));
            return LazySequence<ResultType>(newGen);
        }

        void PrintFirst(size_t count) const { //выводит первые count элементов в квадратных скобках через запятую
            std::cout << "[";
            for (size_t i = 0; i < count; ++i) {
                if (i > 0) std::cout << ", ";
                std::cout << get(i);
            }
            std::cout << "]\n";
        }

    private:
        std::shared_ptr<IGenerator<T>> generator; //указатель на генератор, который реализует всю логику
    };

    //Generator – итератор с позицией
    template <typename T>
    class Generator {
    public:
        explicit Generator(const LazySequence<T>& seq) : seq(seq), pos(0) {} //принимает LazySequence и сохраняет ее копию, обнуляет позицию чтения pos
        T GetNext() { return seq.get(pos++); } //возвращает текущий элемент и увеличивает позицию на 1 (если элемент не существует, seq.get бросит исключение)
        bool HasNext() const { //проверяет, есть ли элемент на текущей позиции, не сдвигая ее. Если get выбрасывает исключение – возвращает false
            try { seq.get(pos); return true; }
            catch (...) { return false; }
        }
        Option<T> TryGetNext() { //возвращает Some только если элемент существует, иначе None. Позиция сдвигается только при успехе
            if (!HasNext()) return None<T>();
            T val = seq.get(pos++);
            return Option<T>(val);
        }
        size_t GetPosition() const { return pos; } //возвращает текущую позицию


        //каждый метод создает новую LazySequence с помощью соответствующей операции и оборачивает её в Generator. Позиция сбрасывается в 0
        //все эти методы делегируют вызовы соответствующим методам LazySequence
        Generator<T> Append(T item) const { return Generator<T>(seq.Append(item)); }
        Generator<T> Prepend(T item) const { return Generator<T>(seq.InsertAt(item, 0)); }
        Generator<T> InsertAt(T item, size_t index) const { return Generator<T>(seq.InsertAt(item, index)); }
        Generator<T> RemoveAt(size_t index) const { return Generator<T>(seq.RemoveAt(index)); }
        Generator<T> Concat(const Generator<T>& other) const { return Generator<T>(seq.Concat(other.seq)); }

        template <typename F>
        auto map(F&& f) const -> Generator<decltype(std::declval<F>()(std::declval<T>()))> {
            return Generator<decltype(std::declval<F>()(std::declval<T>()))>(seq.map(std::forward<F>(f)));
        }

        template <typename U, typename F>
        static auto zipWith(const Generator<T>& a, const Generator<U>& b, F&& f)
            -> Generator<decltype(std::declval<F>()(std::declval<T>(), std::declval<U>()))>
        {
            return Generator<decltype(std::declval<F>()(std::declval<T>(), std::declval<U>()))>(
                LazySequence<T>::zipWith(a.seq, b.seq, std::forward<F>(f)));
        }

        LazySequence<T> AsSequence() const { return seq; } //возвращает лежащую в основе LazySequence (без позиции)

    private:
        LazySequence<T> seq; //последовательность
        size_t pos; //текущая позиция
    };

    //RLEGenerator
    class RLEGenerator : public IGenerator<std::string> {
        mutable Generator<char> src;         //генератор символов
        size_t bufferSize;                   //размер буфера
        mutable MutableArraySequence<std::string> cache; //кэш закодированных блоков 
    public:
        RLEGenerator(Generator<char> s, size_t bs) : src(std::move(s)), bufferSize(bs) {}
        std::string Get(const Ordinal& index) const override { //получение элемента по индексу
            if (!index.IsFinite()) //если передано w или больше – выбрасываем исключение (RLE работает только с конечными индексами)
                throw std::out_of_range("RLEGenerator: index must be finite");
            size_t i = index.GetFinitePart();
            while (cache.GetLength() <= i) { //пока в кэше нет нужного блока, пытаемся прочитать из источника
                if (!src.HasNext()) break;
                std::vector<char> buffer;
                buffer.reserve(bufferSize);
                while (buffer.size() < bufferSize && src.HasNext()) //читаем до bufferSize символов из генератора
                    buffer.push_back(src.GetNext());
                std::ostringstream oss;
                for (size_t j = 0; j < buffer.size(); ) { //находим серии одинаковых символов и записываем символ + количество в поток строк
                    char c = buffer[j];
                    size_t cnt = 1;
                    while (j + cnt < buffer.size() && buffer[j + cnt] == c) ++cnt;
                    oss << c << cnt;
                    j += cnt;
                }
                cache.Append(oss.str()); //результат добавляем в кэш как один элемент
            }
            if (i < cache.GetLength()) return cache.Get(i); //проверяем, есть ли запрошенный блок
            throw std::out_of_range("RLEGenerator: index out of range");
        }
        //считаем длину бесконечной(поток символов потенциально бесконечен, значит и закодированных блоков бесконечно много)
        Ordinal GetLength() const override { return Ordinal::Omega(); }
        //создаем копию генератора, копируя буфер и кэш
        std::shared_ptr<IGenerator<std::string>> Clone() const override {
            auto copy = std::make_shared<RLEGenerator>(src, bufferSize);
            for (size_t i = 0; i < cache.GetLength(); ++i) {
                copy->cache.Append(cache.Get(i));
            }
            return copy;
        }
    };

    //InterleaveGenerator
    template <typename T>
    class InterleaveGenerator : public IGenerator<T> {
        mutable Generator<T> a, b, c;
        mutable MutableArraySequence<T> cache;
    public:
        ////конструктор принимает три генератора и сохраняет их
        InterleaveGenerator(Generator<T> a, Generator<T> b, Generator<T> c) : a(std::move(a)), b(std::move(b)), c(std::move(c)) {}

        T Get(const Ordinal& index) const override { //получить элемент по индексу
            if (!index.IsFinite())
                throw std::out_of_range("InterleaveGenerator: index must be finite");
            size_t i = index.GetFinitePart();
            while (cache.GetLength() <= i) {
                if (!a.HasNext() || !b.HasNext() || !c.HasNext()) break;
                cache.Append(a.GetNext());
                cache.Append(b.GetNext());
                cache.Append(c.GetNext());
            }
            if (i < cache.GetLength()) return cache.Get(i);
            throw std::out_of_range("InterleaveGenerator: index out of range");
        }

        Ordinal GetLength() const override {
            return Ordinal::Omega();   // все три бесконечны -> результат бесконечен
        }

        std::shared_ptr<IGenerator<T>> Clone() const override { //копирование с сохранением текущего состояния кэша
            auto copy = std::make_shared<InterleaveGenerator<T>>(a, b, c);
            for (size_t i = 0; i < cache.GetLength(); ++i)
                copy->cache.Append(cache.Get(i));
            return copy;
        }
    };

} // namespace lab2

#endif