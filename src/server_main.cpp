#include <iostream>
#include "../include/args.h"
#include "../include/server.h"

int main(int argc, char *argv[])
{
    ServerOptions options;

    if (!parse_args(argc, argv, options.address, options.port))
    {
        std::cerr << "Usage: server [address] [port]\n";
        return 1;
    }

    try
    {
        Server server(options);
        std::cout << "Server is listening on " << options.address
                  << " port " << server.port() << "..." << std::endl;
        server.run();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Server error: " << e.what() << "\n";
        return 1;
    }
}
