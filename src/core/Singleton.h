#pragma once

#include <QObject>
#include <QMutex>
#include <QMutexLocker>
#include <memory>

template<typename T>
class Singleton
{
public:
    static T* instance()
    {
        static QMutex mutex;
        static std::unique_ptr<T> instancePtr;

        if (!instancePtr)
        {
            QMutexLocker locker(&mutex);
            if (!instancePtr)
            {
                instancePtr.reset(new T());
            }
        }

        return instancePtr.get();
    }

protected:
    Singleton() = default;
    virtual ~Singleton() = default;

    Singleton(const Singleton&) = delete;
    Singleton& operator=(const Singleton&) = delete;
    Singleton(Singleton&&) = delete;
    Singleton& operator=(Singleton&&) = delete;
};
