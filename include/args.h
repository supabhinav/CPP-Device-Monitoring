#ifndef ARGS_H
#define ARGS_H

#include <string>

// Reads the optional arguments: [address] [port]
// Returns false if there are too many or the port is not 1 to 65535.
bool parse_args(int argc, char *argv[], std::string &address, unsigned short &port);

#endif
