#pragma once
#include "scheduler.h"
#include <string>
#include <vector>
struct sqlite3;

struct SavedRun {
    int id;
    std::string created;
    std::string resultJson;
};

// The server serializes access to this connection with a mutex.
class Database {
public:
    explicit Database(const std::string& path);
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    std::vector<Process> processes();
    void saveProcess(const Process& process);
    void deleteProcess(int id);
    void clearProcesses();
    void loadSample();
    void saveRun(const std::string& json);
    std::vector<SavedRun> runs();
private:
    sqlite3* db = nullptr;
    void execute(const std::string& sql);
};
