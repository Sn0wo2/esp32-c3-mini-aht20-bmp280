#include "LogBus.h"

LogSink LogBus::sink = nullptr;

void LogBus::setSink(const LogSink cb) {
    sink = cb;
}

void LogBus::push(const String &msg) {
    Serial.println(msg);
    if (sink) {
        sink(msg);
    }
}

