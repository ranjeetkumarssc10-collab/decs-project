#include "httplib.h"
#include <iostream>

int main() {
    httplib::Client cli("127.0.0.1", 5000);

    std::cout << "Create foo=bar\n";
    if (auto res = cli.Post("/create", httplib::Params{{"key", "foo"}, {"value", "bar"}})) {
        std::cout << res->status << ": " << res->body << "\n\n";
    }

    std::cout << "Read foo\n";
    if (auto res = cli.Get("/read?key=foo")) {
        std::cout << res->status << ": " << res->body << "\n\n";
    }

    std::cout << "Create hello=world\n";
    if (auto res = cli.Post("/create",  httplib::Params{{"key", "hello"}, {"value", "world"}})) {
        std::cout << res->status << ": " << res->body << "\n\n";
    }

    std::cout << "Read hello\n";
    if (auto res = cli.Get("/read?key=hello")) {
        std::cout << res->status << ": " << res->body << "\n\n";
    }

    std::cout << "Delete foo\n";
    if (auto res = cli.Post("/delete",  httplib::Params{{"key", "foo"}})) {
        std::cout << res->status << ": " << res->body << "\n\n";
    }

    std::cout << "Read foo (should 404)\n";
    if (auto res = cli.Get("/read?key=foo")) {
        std::cout << res->status << ": " << res->body << "\n\n";
    }

    std::cout << "Create myname=Ranjeet Kumar\n";
    if (auto res = cli.Post("/create",  httplib::Params{{"key", "myname"}, {"value", "Ranjeet Kumar"}})){
        std::cout << res->status << ": " << res->body << "\n\n";
    }

    return 0;
}
