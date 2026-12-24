
#include "httplib.h"
#include <iostream>
#include <string>
#include <mysql.h>
#include <cstdlib>

using namespace httplib;
using namespace std;

int main()
{
    // MySQL Connection
    MYSQL* conn = mysql_init(NULL);

    if (conn == NULL) {
        cout << "MySQL Initialization Failed!" << endl;
        return 1;
    }

    if (mysql_real_connect(
        conn,
        "localhost",
        "healthcare_user",
        "HealthCare@123",
        "healthcare_db",
        3306,
        NULL,
        0
    ) == NULL) {

        cout << "MySQL Connection Failed: "
             << mysql_error(conn) << endl;

        mysql_close(conn);
        return 1;
    }

    cout << "HealthCare+ MySQL Connected Successfully!" << endl;
    cout << "Database: healthcare_db" << endl;

    Server server;

    // CORS Settings
    server.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, POST, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type"}
    });

    // Backend Home
    server.Get("/", [](const Request& req, Response& res) {

        res.set_content(
            "HealthCare+ Backend Connected Successfully!",
            "text/plain"
        );

    });

    // API Status
    server.Get("/api/status", [](const Request& req, Response& res) {

        res.set_content(
            R"({"success":true,"message":"HealthCare+ API Connected"})",
            "application/json"
        );

    });

    // MySQL Status
    server.Get("/api/db-status", [](const Request& req, Response& res) {

        res.set_content(
            R"({"success":true,"message":"MySQL Database Connected Successfully!"})",
            "application/json"
        );

    });

    // Frontend Test API
    server.Post("/api/test", [](const Request& req, Response& res) {

        cout << "Frontend Data Received: "
             << req.body << endl;

        res.set_content(
            R"({"success":true,"message":"Data received by C++ Backend!"})",
            "application/json"
        );

    });

    // Save Patient Health Data to MySQL
    server.Post("/api/save-health", [&](const Request& req, Response& res) {

        auto get = [&](const string& key) {
            return req.get_param_value(key);
        };

        string name = get("name");
        string age = get("age");
        string gender = get("gender");
        string weight = get("weight");
        string height = get("height");
        string bmi = get("bmi");
        string glucoseBefore = get("glucoseBefore");
        string glucoseAfter = get("glucoseAfter");
        string spo2 = get("spo2");
        string notes = get("notes");

        if (name.empty() || age.empty() ||
            gender.empty() || weight.empty() ||
            height.empty() || bmi.empty()) {

            res.status = 400;
            res.set_content(
                R"({"success":false,"message":"Required fields missing"})",
                "application/json"
            );
            return;
        }

        // Escape text values
        auto escape = [&](const string& value) {
            string output(value.size() * 2 + 1, '\0');

            unsigned long length = mysql_real_escape_string(
                conn, &output[0], value.c_str(), value.length()
            );

            output.resize(length);
            return output;
        };

        // Validate numeric values before SQL insertion
        auto validNumber = [](const string& value) {
            if (value.empty()) return false;

            char* end = nullptr;
            strtod(value.c_str(), &end);

            return end != value.c_str() && *end == '\0';
        };

        if (!validNumber(age) ||
            !validNumber(weight) ||
            !validNumber(height) ||
            !validNumber(bmi) ||
            (!glucoseBefore.empty() && !validNumber(glucoseBefore)) ||
            (!glucoseAfter.empty() && !validNumber(glucoseAfter)) ||
            (!spo2.empty() && !validNumber(spo2))) {

            res.status = 400;
            res.set_content(
                R"({"success":false,"message":"Invalid numeric data"})",
                "application/json"
            );
            return;
        }

        string patientQuery =
            "INSERT INTO patients (full_name, age, gender) VALUES ('" +
            escape(name) + "', " + age + ", '" + escape(gender) + "')";

        if (mysql_query(conn, patientQuery.c_str())) {
            cout << mysql_error(conn) << endl;

            res.status = 500;
            res.set_content(
                R"({"success":false,"message":"Patient save failed"})",
                "application/json"
            );
            return;
        }

        unsigned long long patientId = mysql_insert_id(conn);

        string healthQuery =
            "INSERT INTO health_records "
            "(patient_id, weight_kg, height_cm, bmi, glucose_before, "
            "glucose_after, spo2, notes) VALUES (" +
            to_string(patientId) + ", " +
            weight + ", " + height + ", " + bmi + ", " +
            (glucoseBefore.empty() ? "NULL" : glucoseBefore) + ", " +
            (glucoseAfter.empty() ? "NULL" : glucoseAfter) + ", " +
            (spo2.empty() ? "NULL" : spo2) + ", '" +
            escape(notes) + "')";

        if (mysql_query(conn, healthQuery.c_str())) {
            cout << mysql_error(conn) << endl;

            res.status = 500;
            res.set_content(
                R"({"success":false,"message":"Health record save failed"})",
                "application/json"
            );
            return;
        }
        // Get newly created health record ID
unsigned long long healthRecordId = mysql_insert_id(conn);

// Get number of BP readings
string bpCountText = get("bpCount");
int bpCount = 0;

if (!bpCountText.empty()) {
    if (!validNumber(bpCountText)) {
        res.status = 400;
        res.set_content(
            R"({"success":false,"message":"Invalid BP count"})",
            "application/json"
        );
        return;
    }

    bpCount = stoi(bpCountText);

    if (bpCount < 0 || bpCount > 100) {
        res.status = 400;
        res.set_content(
            R"({"success":false,"message":"Invalid BP count"})",
            "application/json"
        );
        return;
    }
}

// Save each BP reading
for (int i = 0; i < bpCount; i++) {

    string systolic = get("bpSystolic" + to_string(i));
    string diastolic = get("bpDiastolic" + to_string(i));

    if (!validNumber(systolic) || !validNumber(diastolic)) {
        res.status = 400;
        res.set_content(
            R"({"success":false,"message":"Invalid BP reading"})",
            "application/json"
        );
        return;
    }

    string bpQuery =
        "INSERT INTO bp_readings "
        "(health_record_id, reading_time, systolic, diastolic) "
        "VALUES (" +
        to_string(healthRecordId) +
        ", NOW(), " +
        systolic + ", " +
        diastolic + ")";

    if (mysql_query(conn, bpQuery.c_str())) {

        cout << "BP Insert Failed: "
             << mysql_error(conn) << endl;

        res.status = 500;
        res.set_content(
            R"({"success":false,"message":"BP reading save failed"})",
            "application/json"
        );
        return;
    }
}

cout << "BP Readings Saved Successfully!" << endl;

        cout << "Patient Health Data Saved Successfully!" << endl;

        res.set_content(
            R"({"success":true,"message":"Patient data saved successfully!"})",
            "application/json"
        );

    });


    // Chatbot API
    server.Post("/api/chat", [](const Request& req, Response& res) {

        string question = req.body;

        cout << "Chatbot Question: " << question << endl;

        string reply =
            "Your question received by HealthCare+ C++ Backend.";

        res.set_content(
            "{\"success\":true,\"message\":\"" + reply + "\"}",
            "application/json"
        );

    });

    cout << "\nHealthCare+ Server Started!" << endl;
    cout << "Server: http://localhost:8080" << endl;
    cout << "API: http://localhost:8080/api/status" << endl;
    cout << "Database: http://localhost:8080/api/db-status" << endl;

    server.listen("localhost", 8080);

    mysql_close(conn);

    return 0;
}
