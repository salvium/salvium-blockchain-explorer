#define CROW_MAIN

#include "ext/crow_all.h"

#include <cassert>
#include <string>

namespace
{
struct handler
{
    void handle_header() {}
    void handle() {}
};

std::string request_header(std::size_t content_length)
{
    return "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: "
           + std::to_string(content_length) + "\r\n\r\n";
}
}

int main()
{
    handler accepted_handler;
    crow::HTTPParser<handler> accepted(&accepted_handler);
    const std::string accepted_header = request_header(CROW_HTTP_MAX_BODY_SIZE);
    assert(accepted.feed(accepted_header.data(), accepted_header.size()));
    const std::string accepted_body(CROW_HTTP_MAX_BODY_SIZE, 'a');
    assert(accepted.feed(accepted_body.data(), accepted_body.size()));
    assert(accepted.body.size() == CROW_HTTP_MAX_BODY_SIZE);

    handler rejected_handler;
    crow::HTTPParser<handler> rejected(&rejected_handler);
    const std::string rejected_header = request_header(CROW_HTTP_MAX_BODY_SIZE + 1);
    assert(rejected.feed(rejected_header.data(), rejected_header.size()));
    const std::string rejected_body(CROW_HTTP_MAX_BODY_SIZE + 1, 'b');
    assert(!rejected.feed(rejected_body.data(), rejected_body.size()));
    assert(rejected.body.size() <= CROW_HTTP_MAX_BODY_SIZE);
}
