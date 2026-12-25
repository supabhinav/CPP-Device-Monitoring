#include "../include/args.h"
#include "check.h"
#include <vector>

struct Args
{
    bool ok = false;
    std::string address = "default";
    unsigned short port = 1234;
};

Args parse(std::vector<std::string> words)
{
    std::vector<char *> argv;
    for (std::string &word : words)
    {
        argv.push_back(word.data());
    }

    Args args;
    args.ok = parse_args(static_cast<int>(argv.size()), argv.data(), args.address, args.port);
    return args;
}

int main()
{
    Args args = parse({"server"});
    CHECK(args.ok && args.address == "default" && args.port == 1234);

    args = parse({"server", "0.0.0.0"});
    CHECK(args.ok && args.address == "0.0.0.0" && args.port == 1234);

    args = parse({"server", "0.0.0.0", "9000"});
    CHECK(args.ok && args.port == 9000);

    CHECK(parse({"server", "0.0.0.0", "65535"}).ok);
    CHECK(!parse({"server", "0.0.0.0", "65536"}).ok);
    CHECK(!parse({"server", "0.0.0.0", "0"}).ok);
    CHECK(!parse({"server", "0.0.0.0", "80abc"}).ok);
    CHECK(!parse({"server", "0.0.0.0", ""}).ok);
    CHECK(!parse({"server", "0.0.0.0", "99999999999"}).ok);
    CHECK(!parse({"server", "0.0.0.0", "9000", "extra"}).ok);

    return finish_tests("argument");
}
