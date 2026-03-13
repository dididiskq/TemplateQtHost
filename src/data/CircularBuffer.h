#pragma once

#include <QVector>
#include <QMutex>
#include <QMutexLocker>
#include <atomic>

template<typename T>
class CircularBuffer
{
public:
    explicit CircularBuffer(size_t capacity)
        : m_buffer(capacity)
        , m_capacity(capacity)
        , m_head(0)
        , m_tail(0)
        , m_size(0)
    {
    }

    bool push(const T& item)
    {
        std::lock_guard<QMutex> lock(m_mutex);
        
        if (m_size >= m_capacity) {
            m_head = (m_head + 1) % m_capacity;
            m_size--;
        }

        m_buffer[m_tail] = item;
        m_tail = (m_tail + 1) % m_capacity;
        m_size++;
        
        return true;
    }

    bool pop(T& item)
    {
        std::lock_guard<QMutex> lock(m_mutex);
        
        if (m_size == 0) {
            return false;
        }

        item = m_buffer[m_head];
        m_head = (m_head + 1) % m_capacity;
        m_size--;
        
        return true;
    }

    bool tryPush(const T& item)
    {
        std::lock_guard<QMutex> lock(m_mutex);
        
        if (m_size >= m_capacity) {
            return false;
        }

        m_buffer[m_tail] = item;
        m_tail = (m_tail + 1) % m_capacity;
        m_size++;
        
        return true;
    }

    bool tryPop(T& item)
    {
        std::lock_guard<QMutex> lock(m_mutex);
        
        if (m_size == 0) {
            return false;
        }

        item = m_buffer[m_head];
        m_head = (m_head + 1) % m_capacity;
        m_size--;
        
        return true;
    }

    size_t size() const
    {
        std::lock_guard<QMutex> lock(m_mutex);
        return m_size;
    }

    bool isEmpty() const
    {
        std::lock_guard<QMutex> lock(m_mutex);
        return m_size == 0;
    }

    bool isFull() const
    {
        std::lock_guard<QMutex> lock(m_mutex);
        return m_size >= m_capacity;
    }

    void clear()
    {
        std::lock_guard<QMutex> lock(m_mutex);
        m_head = 0;
        m_tail = 0;
        m_size = 0;
    }

    size_t capacity() const
    {
        return m_capacity;
    }

private:
    QVector<T> m_buffer;
    size_t m_capacity;
    size_t m_head;
    size_t m_tail;
    size_t m_size;
    mutable QMutex m_mutex;
};
