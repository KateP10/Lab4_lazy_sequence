#ifndef STREAM_HPP
#define STREAM_HPP

#include "Sequence.h"
#include "LazySequence.h"
#include <fstream> //работа с файлами
#include <functional> //std::function
#include <stdexcept> //std::runtime_error, std::out_of_range
#include <string>

namespace lab2 {

    template <typename T>
    class ReadOnlyStream {
    public:
        using Deserializer = std::function<T(const std::string&)>; //функция, которая принимает строку и возвращает объект T

        enum class StringKind { File, Data }; //позволяет различать, передали нам имя файла или готовые данные в виде строки

        //конструкторы 
        explicit ReadOnlyStream(const Sequence<T>* seq); //explicit запрещает неявно создать поток из указателя (из константной Sequence)
        explicit ReadOnlyStream(LazySequence<T>* lazy); //из не-константной LazySequence                      
        explicit ReadOnlyStream(const std::string& str, Deserializer deser, StringKind kind); //из строки 
        ReadOnlyStream(ReadOnlyStream&& other) noexcept; //перемещающий конструктор
        ~ReadOnlyStream(); //деструктор

        bool IsEndOfStream() const;
        T Read();
        size_t GetPosition() const;
        bool IsCanSeek() const;
        size_t Seek(size_t index);
        bool IsCanGoBack() const;

        void Open();
        void Close();

    private:
        enum class Source { None, Sequence, LazySeq, File };
        Source sourceType_ = Source::None; //тип источника

        const Sequence<T>* seq_ = nullptr;
        size_t seqPos_ = 0; //индекс следующего элемента для чтения

        LazySequence<T>* lazy_ = nullptr; //неконстантный указатель, потому что чтение может модифицировать кэш последовательности        
        size_t lazyPos_ = 0;

        std::ifstream fileStream_; //объект потока ввода для чтения из файла
        Deserializer deserializer_; //функция, преобразующая строку в T
        std::string filename_; //имя файла
        std::string stringData_; //данные
        size_t strPos_ = 0; //текущая позиция внутри строки
        StringKind stringKind_ = StringKind::File; //запоминает, что мы передали в конструкторе

        bool opened_ = false; //вызван ли Open()
        size_t position_ = 0; //сколько элементов уже прочитано 
    };

    template <typename T>
    class WriteOnlyStream {
    public:
        using Serializer = std::function<std::string(const T&)>; //функция, которая превращает элемент T в строку

        //конструкторы
        explicit WriteOnlyStream(Sequence<T>* initialSeq); //из существующей Sequence
        explicit WriteOnlyStream(const std::string& filename, Serializer ser); //из файла
        WriteOnlyStream(WriteOnlyStream&& other) noexcept; //перемещающий
        ~WriteOnlyStream(); //деструктор

        size_t GetPosition() const;
        size_t Write(const T& item);
        Sequence<T>* GetResult();
        void Open();
        void Close();

    private:
        enum class Target { None, Sequence, File }; //тип данных
        Target targetType_ = Target::None;

        Sequence<T>* seq_ = nullptr; //текущая последовательность
        size_t seqPos_ = 0; //счетчик записанных
        bool ownsSeq_ = false; //флаг владения: если true, деструктор должен удалить seq_. Нужен из-за того, что Append может вернуть новый объект

        std::ofstream fileStream_; //поток вывода
        Serializer serializer_;
        std::string filename_; //имя файла
        bool opened_ = false; //флаг открытия
        size_t position_ = 0; //счетчик записанных элементов

        void AppendToSeq(const T& item); //добавление элемента в последовательность
    };

    //ReadOnlyStream реализация 
    template <typename T>
    //конструкторы
    ReadOnlyStream<T>::ReadOnlyStream(const Sequence<T>* seq) : sourceType_(Source::Sequence), seq_(seq) {}

    template <typename T>
    ReadOnlyStream<T>::ReadOnlyStream(LazySequence<T>* lazy) : sourceType_(Source::LazySeq), lazy_(lazy) {}

    template <typename T>
    ReadOnlyStream<T>::ReadOnlyStream(const std::string& str, Deserializer deser, StringKind kind) : sourceType_(Source::File), deserializer_(deser), stringKind_(kind) {
        if (kind == StringKind::File)
            filename_ = str;
        else
            stringData_ = str;
    }

    template <typename T>
    //конструктор перемещения
    //файловый поток перемещается через std::move
    ReadOnlyStream<T>::ReadOnlyStream(ReadOnlyStream&& other) noexcept
        : sourceType_(other.sourceType_), seq_(other.seq_), seqPos_(other.seqPos_),
        lazy_(other.lazy_), lazyPos_(other.lazyPos_),
        fileStream_(std::move(other.fileStream_)), deserializer_(other.deserializer_),
        filename_(std::move(other.filename_)), stringData_(std::move(other.stringData_)),
        strPos_(other.strPos_), stringKind_(other.stringKind_),
        opened_(other.opened_), position_(other.position_) {
        other.sourceType_ = Source::None;
        other.opened_ = false;
    }
    //деструктор
    template <typename T>
    ReadOnlyStream<T>::~ReadOnlyStream() {
        Close(); //для освобождения файлового потока
    }

    template <typename T>
    void ReadOnlyStream<T>::Open() { //открыть файл
        if (opened_) return;
        if (sourceType_ == Source::File && stringKind_ == StringKind::File && !filename_.empty()) {
            fileStream_.open(filename_);
            if (!fileStream_.is_open())
                throw std::runtime_error("Cannot open file: " + filename_);
        }
        opened_ = true;
    }

    template <typename T>
    void ReadOnlyStream<T>::Close() { //закрывает файловый поток
        if (fileStream_.is_open())
            fileStream_.close();
        opened_ = false;
    }

    template <typename T>
    bool ReadOnlyStream<T>::IsEndOfStream() const {
        if (!opened_) throw std::runtime_error("Stream not opened");
        switch (sourceType_) {
        case Source::Sequence:
            return seqPos_ >= seq_->GetLength();
            //конец, когда сама последовательность конечна (isEnded()) и позиция достигла количества материализованных элементов
        case Source::LazySeq:
            return lazy_->isEnded() && lazyPos_ >= lazy_->materializedCount();
        case Source::File:
            if (stringKind_ == StringKind::File) return fileStream_.eof();
            else return strPos_ >= stringData_.size();
        default:
            return true;
        }
    }

    template <typename T>
    T ReadOnlyStream<T>::Read() {
        if (!opened_) throw std::runtime_error("Stream not opened");
        if (IsEndOfStream()) throw std::runtime_error("EndOfStream");
        T value;
        switch (sourceType_) {
        case Source::Sequence:
            value = seq_->Get(seqPos_++);
            break;
        case Source::LazySeq:
            value = lazy_->get(lazyPos_++); //может вычислить
            break;
        case Source::File:
            if (stringKind_ == StringKind::File) {
                std::string line;
                if (!std::getline(fileStream_, line))
                    throw std::runtime_error("EndOfStream");
                value = deserializer_(line); //приводим к Т
            }
            else {
                if (strPos_ >= stringData_.size())
                    throw std::runtime_error("EndOfStream");
                value = static_cast<T>(stringData_[strPos_++]);
            }
            break;
        default:
            throw std::runtime_error("Invalid source");
        }
        ++position_;
        return value;
    }

    template <typename T>
    size_t ReadOnlyStream<T>::GetPosition() const { //количество прочитанных элементов
        return position_;
    }

    template <typename T>
    bool ReadOnlyStream<T>::IsCanSeek() const { //перемещаться можно только по последовательностям
        return sourceType_ == Source::Sequence || sourceType_ == Source::LazySeq;
    }

    template <typename T>
    size_t ReadOnlyStream<T>::Seek(size_t index) {
        if (!IsCanSeek())
            throw std::runtime_error("Seek not supported");
        if (sourceType_ == Source::Sequence) {
            if (index >= seq_->GetLength())
                throw std::out_of_range("Seek index out of range");
            seqPos_ = index;
            position_ = index;
        }
        else { //LazySeq
            lazy_->get(index);        // материализация до index
            lazyPos_ = index;
            position_ = index;
        }
        return position_;
    }

    template <typename T>
    bool ReadOnlyStream<T>::IsCanGoBack() const { //пока нет
        return false;
    }

    //WriteOnlyStream реализация 
    //конструкторы
    template <typename T>
    //ownsSeq_ = false, потому что объект пришёл извне
    WriteOnlyStream<T>::WriteOnlyStream(Sequence<T>* initialSeq) : targetType_(Target::Sequence), seq_(initialSeq), ownsSeq_(false) {
    }

    template <typename T>
    WriteOnlyStream<T>::WriteOnlyStream(const std::string& filename, Serializer ser) : targetType_(Target::File), serializer_(ser), filename_(filename) {
    }

    template <typename T>
    WriteOnlyStream<T>::WriteOnlyStream(WriteOnlyStream&& other) noexcept
        : targetType_(other.targetType_), seq_(other.seq_), seqPos_(other.seqPos_),
        ownsSeq_(other.ownsSeq_),
        fileStream_(std::move(other.fileStream_)), serializer_(other.serializer_),
        filename_(std::move(other.filename_)), opened_(other.opened_),
        position_(other.position_) {
        other.targetType_ = Target::None;
        other.seq_ = nullptr;
        other.ownsSeq_ = false;
        other.opened_ = false;
    }

    template <typename T>
    WriteOnlyStream<T>::~WriteOnlyStream() {
        Close();
        if (ownsSeq_ && seq_ != nullptr) {
            delete seq_;
        }
    }

    template <typename T>
    void WriteOnlyStream<T>::Open() {
        if (opened_) return;
        if (targetType_ == Target::File && !filename_.empty()) {
            fileStream_.open(filename_);
            if (!fileStream_.is_open())
                throw std::runtime_error("Cannot open file for writing: " + filename_);
        }
        opened_ = true;
    }

    template <typename T>
    void WriteOnlyStream<T>::Close() {
        if (fileStream_.is_open())
            fileStream_.close();
        opened_ = false;
    }

    template <typename T>
    size_t WriteOnlyStream<T>::GetPosition() const {
        return position_;
    }

    template <typename T>
    void WriteOnlyStream<T>::AppendToSeq(const T& item) {
        Sequence<T>* newSeq = seq_->Append(item);
        //если вернулся другой указатель (т.е. была создана новая копия): если мы владели старой – удаляем, запоминаем новую, устанавливаем ownsSeq_ = true 
        if (newSeq != seq_) {
            if (ownsSeq_) delete seq_;
            seq_ = newSeq;
            ownsSeq_ = true;
        }
    }

    template <typename T>
    size_t WriteOnlyStream<T>::Write(const T& item) {
        if (!opened_) throw std::runtime_error("Stream not opened");
        switch (targetType_) {
        case Target::Sequence:
            AppendToSeq(item);
            break;
        case Target::File:
            fileStream_ << serializer_(item) << "\n";
            break;
        default:
            throw std::runtime_error("Invalid target");
        }
        return ++position_;
    }

    template <typename T>
    Sequence<T>* WriteOnlyStream<T>::GetResult() {
        if (opened_) Close();
        if (targetType_ == Target::Sequence) {
            ownsSeq_ = false; //вызывающий код должен сам удалить результат
            return seq_;
        }
        return nullptr;
    }

} // namespace lab2

#endif
