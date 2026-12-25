#ifndef LOGGER_H
#define LOGGER_H

#include <cstdint>
#include <string>
#include <vector>
#include "message_handler.h"

std::string get_current_time();

// Writes bytes as text, for example "AA 06 01".
std::string to_hex(const std::vector<uint8_t> &bytes);

// Appends one entry, creating the log folder if needed.
// Returns false if the entry could not be written.
bool write_log(const std::string &log_path,
               const std::vector<uint8_t> &raw_bytes,
               const MessageResult &result);

#endif
