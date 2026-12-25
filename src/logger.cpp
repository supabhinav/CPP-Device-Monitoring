#include "../include/logger.h"
#include <ctime>
#include <filesystem>
#include <fstream>
#include <system_error>

std::string get_current_time()
{
    std::time_t now = std::time(nullptr);
    char buf[100];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    return std::string(buf);
}

std::string to_hex(const std::vector<uint8_t> &bytes)
{
    const char *digits = "0123456789ABCDEF";
    std::string text;

    for (uint8_t byte : bytes)
    {
        if (!text.empty())
        {
            text += ' ';
        }
        text += digits[byte >> 4];
        text += digits[byte & 0x0F];
    }

    return text;
}

bool write_log(const std::string &log_path,
               const std::vector<uint8_t> &raw_bytes,
               const MessageResult &result)
{
    std::filesystem::path folder = std::filesystem::path(log_path).parent_path();
    if (!folder.empty())
    {
        // If this fails, opening the file below fails too.
        std::error_code ignored;
        std::filesystem::create_directories(folder, ignored);
    }

    std::ofstream log_file(log_path, std::ios::app);

    log_file << "[" << get_current_time() << "] "
             << "RAW: " << to_hex(raw_bytes) << "\n";

    if (result.valid)
    {
        log_file << "  Reading -> " << describe_reading(result.reading) << "\n";
    }
    else
    {
        log_file << "  REJECTED -> " << result.error << "\n";
    }

    if (!result.alerts.empty())
    {
        log_file << "  ALERT -> ";
        for (size_t i = 0; i < result.alerts.size(); i++)
        {
            log_file << (i > 0 ? "; " : "") << result.alerts[i];
        }
        log_file << "\n";
    }

    log_file << "\n";
    log_file.flush();
    return log_file.good();
}
