#pragma once

struct LogConfig {
    static constexpr bool SENSOR_VERBOSE_LOGGING = true;

    static constexpr bool NETWORK_LOGGING = true;

    // 系统事件日志 - 始终启用
    static constexpr bool SYSTEM_LOGGING = true;

    // RF模块日志 - 根据需要启用
    static constexpr bool RF_LOGGING = true;

    // 传感器数据日志级别
    // 0 = 无数据日志
    // 1 = 仅在值有显著变化时记录
    // 2 = 每次读数都记录（调试用）
    static constexpr int SENSOR_DATA_LOG_LEVEL = 1;
};
