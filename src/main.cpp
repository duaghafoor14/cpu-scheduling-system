#include "scheduler.h"
#include "database.h"
#include "httplib.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string>

namespace {
int number(const httplib::Request& req, const std::string& key, int min, int max) {
    if (!req.has_param(key)) throw std::invalid_argument("Missing " + key + ".");
    const auto value = req.get_param_value(key);
    size_t consumed = 0;
    int n;
    try { n = std::stoi(value, &consumed); }
    catch (...) { throw std::invalid_argument("Invalid " + key + "."); }
    if (consumed != value.size() || n < min || n > max)
        throw std::invalid_argument(key + " is outside the allowed range.");
    return n;
}
std::string stateJson(Database& db) {
    std::string out = "{\"processes\":[";
    bool first = true;
    for (const auto& p : db.processes()) {
        if (!first) out += ',';
        first = false;
        out += "{\"id\":" + std::to_string(p.id) + ",\"name\":" + jsonString(p.name)
            + ",\"arrival\":" + std::to_string(p.arrival) + ",\"burst\":" + std::to_string(p.burst)
            + ",\"priority\":" + std::to_string(p.priority) + "}";
    }
    out += "],\"runs\":[";
    first = true;
    for (const auto& run : db.runs()) {
        if (!first) out += ',';
        first = false;
        out += "{\"id\":" + std::to_string(run.id) + ",\"created\":" + jsonString(run.created)
            + ",\"schedule\":" + run.resultJson + "}";
    }
    return out + "]}";
}
template<class F> void respond(httplib::Response& res, F action) {
    try { res.set_content(action(), "application/json"); }
    catch (const std::invalid_argument& e) {
        res.status = 400;
        res.set_content("{\"error\":" + jsonString(e.what()) + "}", "application/json");
    } catch (const std::exception& e) {
        std::cerr << "Request failed: " << e.what() << '\n';
        res.status = 500;
        res.set_content("{\"error\":\"The server could not complete the request.\"}", "application/json");
    }
    res.set_header("Cache-Control", "no-store");
}
}

int main(int argc, char** argv) {
    try {
        std::string host = "127.0.0.1";
        int port = 8080;
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--host" && i + 1 < argc) host = argv[++i];
            else if (arg == "--port" && i + 1 < argc) port = std::stoi(argv[++i]);
            else throw std::invalid_argument("Usage: job_queue [--host ADDRESS] [--port NUMBER]");
        }
        if (port < 1 || port > 65535) throw std::invalid_argument("Invalid port.");
        std::filesystem::create_directories("data");
        Database db("data/scheduling.db");
        std::mutex mutex;
        httplib::Server server;
        server.set_payload_max_length(16384);
        if (!server.set_mount_point("/", WEB_DIR))
            throw std::runtime_error("Web assets directory was not found. Rebuild the project.");

        server.Get("/api/state", [&](const auto&, auto& res) {
            respond(res, [&] { std::lock_guard<std::mutex> lock(mutex); return stateJson(db); });
        });
        server.Get("/api/compare", [&](const auto& req, auto& res) {
            respond(res, [&] {
                int quantum = req.has_param("quantum") ? number(req, "quantum", 1, 10000) : 2;
                std::lock_guard<std::mutex> lock(mutex);
                auto processes = db.processes();
                std::string result = "{\"schedules\":[" + scheduleJson(scheduleProcesses(processes, "FCFS")) + ","
                    + scheduleJson(scheduleProcesses(processes, "SJF")) + ","
                    + scheduleJson(scheduleProcesses(processes, "Priority"));
                try {
                    return result + "," + scheduleJson(scheduleProcesses(processes, "RR", quantum)) + "]}";
                } catch (const std::invalid_argument& e) {
                    return result + "],\"rrError\":" + jsonString(e.what()) + "}";
                }
            });
        });
        server.Post("/api/process", [&](const auto& req, auto& res) {
            respond(res, [&] {
                Process p;
                p.id = number(req, "id", 0, 2000000000);
                p.name = req.get_param_value("name");
                if (p.name.empty() || p.name.size() > 80 ||
                    std::any_of(p.name.begin(), p.name.end(), [](unsigned char c) { return c < 32; }))
                    throw std::invalid_argument("Enter a name of 1–80 characters.");
                p.arrival = number(req, "arrival", 0, 10000);
                p.burst = number(req, "burst", 1, 10000);
                p.priority = number(req, "priority", 1, 3);
                std::lock_guard<std::mutex> lock(mutex);
                auto list = db.processes();
                if (!p.id && list.size() >= 100) throw std::invalid_argument("Maximum 100 processes.");
                db.saveProcess(p);
                return stateJson(db);
            });
        });
        server.Post("/api/delete", [&](const auto& req, auto& res) {
            respond(res, [&] {
                int id = number(req, "id", 1, 2000000000);
                std::lock_guard<std::mutex> lock(mutex);
                db.deleteProcess(id);
                return stateJson(db);
            });
        });
        server.Post("/api/clear", [&](const auto&, auto& res) {
            respond(res, [&] {
                std::lock_guard<std::mutex> lock(mutex);
                db.clearProcesses();
                return stateJson(db);
            });
        });
        server.Post("/api/sample", [&](const auto&, auto& res) {
            respond(res, [&] {
                std::lock_guard<std::mutex> lock(mutex);
                db.loadSample();
                return stateJson(db);
            });
        });
        server.Post("/api/run", [&](const auto& req, auto& res) {
            respond(res, [&] {
                std::lock_guard<std::mutex> lock(mutex);
                auto processes = db.processes();
                if (processes.empty()) throw std::invalid_argument("Add at least one process first.");
                auto algo = req.get_param_value("algorithm");
                int quantum = algo == "RR" ? number(req, "quantum", 1, 10000) : 2;
                auto schedule = scheduleProcesses(processes, algo, quantum);
                db.saveRun(scheduleJson(schedule));
                return stateJson(db);
            });
        });
        std::cout << "Scheduling Studio listening on http://" << host << ":" << port << std::endl;
        if (!server.listen(host, port)) throw std::runtime_error("Could not bind the server port.");
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
