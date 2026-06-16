#ifndef IGENERATOR_H
#define IGENERATOR_H

#include "Ordinal.h"
#include <memory>

namespace lab2 {
    template <typename T>
    class IGenerator {
    public:
        virtual ~IGenerator() = default;
        virtual T Get(const Ordinal& index) const = 0;
        virtual Ordinal GetLength() const = 0;
        virtual bool IsInfinite() const { return !GetLength().IsFinite(); }
        virtual std::shared_ptr<IGenerator<T>> Clone() const = 0;
    };
} // namespace lab2

#endif