#include "../include/args.h"
#include <exception>

namespace
{
    // Converts the whole text to a number. "80abc" is not accepted.
    bool safe_to_int(const std::string &value, int &result)
    {
        try
        {
            size_t used = 0;
            result = std::stoi(value, &used);
            return used == value.size();
        }
        catch (const std::exception &)
        {
            return false;
        }
    }
}

bool parse_args(int argc, char *argv[], std::string &address, unsigned short &port)
{
    if (argc > 3)
    {
        return false;
    }

    if (argc > 1)
    {
        address = argv[1];
    }

    if (argc > 2)
    {
        int number = 0;
        if (!safe_to_int(argv[2], number) || number < 1 || number > 65535)
        {
            return false;
        }
        port = static_cast<unsigned short>(number);
    }

    return true;
}
