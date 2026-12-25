#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include "message_handler.h"

std::string get_current_time();

// Replaces line breaks and other unprintable bytes with codes such as \x0A,
// so a message cannot fake extra log lines.
std::string escape_unprintable(const std::string &text);

// Appends one entry, creating the log folder if needed.
// Returns false if the entry could not be written.
bool write_log(const std::string &log_path,
               const std::string &raw_message,
               const MessageResult &result);

#endif
