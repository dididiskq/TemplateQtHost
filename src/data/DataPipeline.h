#pragma once

#include <QQueue>
#include <QMutex>
#include <QMutexLocker>
#include <functional>
#include <memory>

template<typename T>
class DataPipeline
{
public:
    using Processor = std::function<T(const T&)>;
    using Filter = std::function<bool(const T&)>;

    DataPipeline() = default;
    ~DataPipeline() = default;

    DataPipeline& addProcessor(Processor processor);
    DataPipeline& addFilter(Filter filter);

    T process(const T& input);
    bool tryProcess(const T& input, T& output);

    void clear();
    int getProcessorCount() const { return m_processors.size(); }
    int getFilterCount() const { return m_filters.size(); }

private:
    QQueue<Processor> m_processors;
    QQueue<Filter> m_filters;
    mutable QMutex m_mutex;
};

template<typename T>
DataPipeline<T>& DataPipeline<T>::addProcessor(Processor processor)
{
    QMutexLocker locker(&m_mutex);
    m_processors.enqueue(processor);
    return *this;
}

template<typename T>
DataPipeline<T>& DataPipeline<T>::addFilter(Filter filter)
{
    QMutexLocker locker(&m_mutex);
    m_filters.enqueue(filter);
    return *this;
}

template<typename T>
T DataPipeline<T>::process(const T& input)
{
    QMutexLocker locker(&m_mutex);
    
    T current = input;
    
    for (const auto& filter : m_filters) {
        if (!filter(current)) {
            return T();
        }
    }
    
    for (const auto& processor : m_processors) {
        try {
            current = processor(current);
        } catch (const std::exception& e) {
            qWarning() << "Processing error:" << e.what();
            return T();
        }
    }
    
    return current;
}

template<typename T>
bool DataPipeline<T>::tryProcess(const T& input, T& output)
{
    QMutexLocker locker(&m_mutex);
    
    T current = input;
    
    for (const auto& filter : m_filters) {
        if (!filter(current)) {
            return false;
        }
    }
    
    for (const auto& processor : m_processors) {
        try {
            current = processor(current);
        } catch (...) {
            return false;
        }
    }
    
    output = current;
    return true;
}

template<typename T>
void DataPipeline<T>::clear()
{
    QMutexLocker locker(&m_mutex);
    m_processors.clear();
    m_filters.clear();
}
