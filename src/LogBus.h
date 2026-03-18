#pragma once
#include <Arduino.h>
#include "LogConfig.h"

using LogSink = void (*)(const String &);

class LogBus {
public:
    static void setSink(LogSink cb);

    static void push(const String &msg);

private:
    static LogSink sink;
};
