
#include "httplib.h"
#include <iostream>
#include <string>

using namespace httplib;
using namespace std;

int main()
{
    Server server;

    // Allow frontend to connect
    server.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, POST, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type"}
    });

    // Backend home
    server.Get("/", [](const Request& req, Response& res) {
        res.set_content(
            "HealthCare+ Backend Connected Successfully!",
            "text/plain"
        );
    });

    // Check API status
    server.Get("/api/status", [](const Request& req, Response& res) {
        res.set_content(
            R"({"success":true,"message":"HealthCare+ API Connected"})",
            "application/json"
        );
    });

    // Receive frontend data
    server.Post("/api/test", [](const Request& req, Response& res) {

        cout << "Frontend Data Received: " << req.body << endl;

        res.set_content(
            R"({"success":true,"message":"Data received by C++ Backend!"})",
            "application/json"
        );
    });
    // Chatbot API
    server.Post("/api/chat", [](const Request& req, Response& res) {

    string question = req.body;

    cout << "Chatbot Question: " << question << endl;

    string reply = "Your question received by HealthCare+ C++ Backend.";

    res.set_content(
        "{\"success\":true,\"message\":\"" + reply + "\"}",
        "application/json"
    );

});

    cout << "HealthCare+ Server Started!" << endl;
    cout << "Server: http://localhost:8080" << endl;
    cout << "API: http://localhost:8080/api/status" << endl;

    server.listen("localhost", 8080);

    return 0;
}
