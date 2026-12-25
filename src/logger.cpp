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

std::string escape_unprintable(const std::string &text)
{
    const char *hex = "0123456789ABCDEF";
    std::string escaped;

    for (unsigned char c : text)
    {
        if (c == '\\')
        {
            escaped += "\\\\";
        }
        else if (c >= 32 && c <= 126)
        {
            escaped += static_cast<char>(c);
        }
        else
        {
            escaped += "\\x";
            escaped += hex[c >> 4];
            escaped += hex[c & 0x0F];
        }
    }

    return escaped;
}

bool write_log(const std::string &log_path,
               const std::string &raw_message,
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
             << "RAW: " << escape_unprintable(raw_message) << "\n";

    if (result.valid)
    {
        log_file << "  Parsed -> "
                 << "DEVICE: " << escape_unprintable(result.data.at("DEVICE")) << ", "
                 << "TEMP: " << result.data.at("TEMP") << ", "
                 << "PRESSURE: " << result.data.at("PRESSURE") << ", "
                 << "STATUS: " << escape_unprintable(result.data.at("STATUS")) << "\n";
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
