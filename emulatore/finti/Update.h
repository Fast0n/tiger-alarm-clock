#pragma once
#define UPDATE_SIZE_UNKNOWN 0
struct UpdF { bool begin(int) { return false; } size_t write(uint8_t *, size_t) { return 0; } bool end(bool) { return false; } void abort() {} }; extern UpdF Update;
