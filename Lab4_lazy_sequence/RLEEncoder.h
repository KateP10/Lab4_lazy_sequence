#ifndef RLEENCODER_H
#define RLEENCODER_H

#include "LazySequence.h"   // Generator, LazySequence, RLEGenerator

namespace lab2 {

    class RLEEncoder {
    public:
        RLEEncoder(Generator<char> src, size_t bufferSize = 16) : src_(src), bufferSize_(bufferSize) {}

        Generator<std::string> Encode() {
            auto gen = std::make_shared<RLEGenerator>(src_, bufferSize_);
            return Generator<std::string>(LazySequence<std::string>(gen));
        }

    private:
        Generator<char> src_;
        size_t bufferSize_;
    };

} // namespace lab2

#endif