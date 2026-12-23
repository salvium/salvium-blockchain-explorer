#define CROW_MAIN

#include "ext/crow_all.h"
#include "src/http_query.h"
#include "src/public_limits.h"
#include <limits>

#include <cassert>
#include <string>

namespace
{
struct handler
{
    void handle_header() {}
    void handle() { ++handled; }

    unsigned handled = 0;
};

std::string request_header(std::size_t content_length)
{
    return "POST / HTTP/1.1\r\nHost: localhost\r\nContent-Length: "
           + std::to_string(content_length) + "\r\n\r\n";
}
}

int main()
{
    const auto full = myxmr::bounded_mempool_page(1000,0,100000000);
    assert(full.limit == 100 && full.start == 0 && full.end == 100);
    const auto last = myxmr::bounded_mempool_page(125,1,100);
    assert(last.start == 100 && last.end == 125);
    const auto beyond = myxmr::bounded_mempool_page(125,std::numeric_limits<uint64_t>::max(),100);
    assert(beyond.start == 125 && beyond.end == 125);
    assert(myxmr::bounded_mempool_page(125,0,0).limit == 1);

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

    const std::string first_request =
            "GET /first HTTP/1.1\r\nHost: localhost\r\n\r\n";
    const std::string second_request =
            "GET /second HTTP/1.1\r\nHost: localhost\r\n\r\n";

    handler pipelined_handler;
    crow::HTTPParser<handler> pipelined(&pipelined_handler);
    const std::string pipelined_requests = first_request + second_request;
    assert(!pipelined.feed(
            pipelined_requests.data(), pipelined_requests.size()));
    assert(pipelined_handler.handled == 1);
    assert(pipelined.url == "/first");

    handler sequential_handler;
    crow::HTTPParser<handler> sequential(&sequential_handler);
    assert(sequential.feed(first_request.data(), first_request.size()));
    assert(sequential_handler.handled == 1);
    sequential.clear();
    assert(sequential.feed(second_request.data(), second_request.size()));
    assert(sequential_handler.handled == 2);
    assert(sequential.url == "/second");

    crow::request request;
    request.url_params = crow::query_string("/?page=12&limit=25&mode=total");
    assert(myxmr::decimal_query_value_or(request, "page", "0") == "12");
    assert(myxmr::decimal_query_value_or(request, "limit", "100") == "25");
    assert(myxmr::word_query_value_or(request, "mode", "") == "total");
    assert(myxmr::query_value_or(request, "missing", "fallback") == "fallback");

    crow::request misleading_request;
    misleading_request.url_params = crow::query_string("/?xpage=7&page=bad");
    assert(myxmr::decimal_query_value_or(
            misleading_request, "page", "0") == "0");
    assert(myxmr::decimal_query_value_or(
            misleading_request, "limit", "25") == "25");

    crow::query_string trailing_percent("/?value=%");
    const char* trailing_percent_value = trailing_percent.get("value");
    assert(trailing_percent_value != nullptr);
    assert(std::string(trailing_percent_value).empty());

    crow::query_string one_hex_digit("/?value=%2");
    const char* one_hex_digit_value = one_hex_digit.get("value");
    assert(one_hex_digit_value != nullptr);
    assert(std::string(one_hex_digit_value).empty());

    std::string many_parameters = "/?";
    for (unsigned index = 0; index < 300; ++index)
    {
        if (index != 0)
            many_parameters += '&';
        many_parameters += "p" + std::to_string(index) + "=1";
    }
    crow::query_string bounded_parameters(many_parameters);
    assert(bounded_parameters.get("p0") != nullptr);

    char scanned_value[16]{};
    assert(crow::qs_scanvalue(
            "missing", "/?page=1", scanned_value, sizeof(scanned_value))
           == nullptr);

    crow::response response_headers;
    response_headers.add_header("X-Test\r\nInjected", "safe\r\nvalue");
    assert(response_headers.get_header_value("X-TestInjected") == "safevalue");

    crow::request request_headers;
    request_headers.add_header("X-Test\r\nInjected", "safe\r\nvalue");
    assert(request_headers.get_header_value("X-TestInjected") == "safevalue");

    std::string unsafe_filename = "static/../../../etc/passwd";
    crow::utility::sanitize_filename(unsafe_filename);
    assert(unsafe_filename.find("..") == std::string::npos);
    assert(unsafe_filename.front() != '/');

    crow::response missing_static_file;
    missing_static_file.set_static_file_info("static/../../../missing-file");
    assert(missing_static_file.code == 404);
    assert(!missing_static_file.is_static_type());
}
