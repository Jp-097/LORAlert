#pragma once
// Sustitutos mínimos para compilar el enrutador en escritorio.
#include <cstdint>
#include <cstdio>
inline uint32_t nowMs = 0;
inline uint32_t millis() { return nowMs; }
inline uint32_t esp_random() { return 0; }
inline struct FakeEsp {
    uint64_t getEfuseMac() const { return 0x02123456789AULL; }
} ESP;
inline struct FakeSerial {
    template<typename... T> void printf(const char *, T...) {}
} Serial;
