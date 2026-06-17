#ifndef TESTS_H
#define TESTS_H

#include <cassert>
#include <iostream>
#include <vector>
#include <string>
#include "LazySequence.h"   // Generator, LazySequence, все генераторы
#include "Stream.h"           // потоки
#include "Sequence.h"         // Sequence + MutableArraySequence
#include "linked_list.h"
#include "RLEEncoder.h"  
#include "tests.h" 


inline int addOne(int x) { return x + 1; }
inline int mulTwo(int x) { return x * 2; }
inline int sum(int a, int b) { return a + b; }
// ---------- функции тестов ----------
inline void TestOrdinal() {
    using namespace lab2;
    Ordinal zero;
    assert(zero.IsFinite());
    assert(!zero.IsInfinite());

    Ordinal five(5);
    assert(five.IsFinite());
    assert(five.GetFinitePart() == 5);
    assert(zero < five);
    assert(!(five < zero));

    Ordinal omega = Ordinal::Omega();
    assert(omega.IsInfinite());
}

inline void TestFunctionGenerator() {
    using namespace lab2;
    auto gen = std::make_shared<FunctionGenerator<int>>(addOne);
    assert(gen->Get(Ordinal(0)) == 1);
    assert(gen->Get(Ordinal(1)) == 2);
}

inline void TestVectorGenerator() {
    using namespace lab2;
    auto gen = std::make_shared<VectorGenerator<int>>(std::vector<int>{10, 20, 30});
    assert(gen->Get(Ordinal(0)) == 10);
    assert(gen->Get(Ordinal(2)) == 30);
    assert(gen->GetLength() == Ordinal(3));
}

inline void TestMap() {
    using namespace lab2;
    auto seq = LazySequence<int>::fromFunc(addOne);
    auto mapped = seq.map(mulTwo);
    assert(mapped.get(0) == 2);
    assert(mapped.get(2) == 6);
}

inline void TestConcat() {
    using namespace lab2;
    auto left = LazySequence<int>::FromVector({ 1, 2 });
    auto right = LazySequence<int>::FromVector({ 3, 4 });
    auto cat = left.Concat(right);
    assert(cat.get(0) == 1);
    assert(cat.get(2) == 3);
    assert(cat.GetLength() == Ordinal(4));
}

inline void TestInsertAt() {
    using namespace lab2;
    auto seq = LazySequence<int>::fromFunc(addOne);   // 1,2,3,4,...
    auto ins = seq.InsertAt(99, 2);
    assert(ins.get(2) == 99);
    assert(ins.get(3) == 3);
}

inline void TestGeneratorIterator() {
    using namespace lab2;
    auto seq = LazySequence<int>::FromVector({ 5, 6, 7 });
    Generator<int> gen(seq);
    assert(gen.HasNext());
    assert(gen.GetNext() == 5);
    assert(gen.GetNext() == 6);
    assert(gen.GetNext() == 7);
    assert(!gen.HasNext());
}

inline void TestStreams() {
    using namespace lab2;
    MutableArraySequence<int> arr;
    WriteOnlyStream<int> writer(&arr);
    writer.Open();
    writer.Write(100);
    writer.Close();
    Sequence<int>* res = writer.GetResult();
    assert(res->GetLength() == 1);
    assert(res->Get(0) == 100);
    delete res;

    ReadOnlyStream<int> reader(&arr);
    reader.Open();
    assert(reader.Read() == 100);
    reader.Close();
}

inline void TestRLE() {
    using namespace lab2;
    MutableArraySequence<char> charSeq;
    for (char c : std::string("aaab")) charSeq.Append(c);
    LazySequence<char> lazy(std::make_shared<SequenceGenerator<char>>(&charSeq));
    Generator<char> charGen(lazy);

    RLEEncoder encoder(charGen, 3);
    auto encoded = encoder.Encode();
    assert(encoded.HasNext());
    std::string first = encoded.GetNext();
    assert(first == "a3");
    assert(encoded.HasNext());
    std::string second = encoded.GetNext();
    assert(second == "b1");
}

inline int main_tests() {
    TestOrdinal();
    TestFunctionGenerator();
    TestVectorGenerator();
    TestMap();
    TestConcat();
    TestInsertAt();
    TestGeneratorIterator();
    TestStreams();
    TestRLE();

    std::cout << "All tests passed.\n";
    return 0;
}

#endif