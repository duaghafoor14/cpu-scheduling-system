#include "database.h"
#include "sqlite3.h"
#include <memory>
#include <stdexcept>

namespace {
struct Statement {
    sqlite3_stmt* value = nullptr;
    Statement(sqlite3* db, const char* sql) {
        if (sqlite3_prepare_v2(db, sql, -1, &value, nullptr) != SQLITE_OK)
            throw std::runtime_error(sqlite3_errmsg(db));
    }
    ~Statement() { sqlite3_finalize(value); }
    void text(int index, const std::string& valueText) {
        if (sqlite3_bind_text(value, index, valueText.c_str(), -1, SQLITE_TRANSIENT) != SQLITE_OK)
            throw std::runtime_error("Could not bind database value.");
    }
    void number(int index, int n) { sqlite3_bind_int(value, index, n); }
    void finish(sqlite3* db) {
        if (sqlite3_step(value) != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
    }
};
std::string columnText(sqlite3_stmt* s, int n) {
    const auto* value = sqlite3_column_text(s, n);
    return value ? reinterpret_cast<const char*>(value) : "";
}
}

Database::Database(const std::string& path) {
    if (sqlite3_open(path.c_str(), &db) != SQLITE_OK) {
        std::string error = db ? sqlite3_errmsg(db) : "Cannot open database.";
        if (db) sqlite3_close(db);
        db = nullptr;
        throw std::runtime_error(error);
    }
    try {
        execute("PRAGMA journal_mode=WAL;");
        execute("CREATE TABLE IF NOT EXISTS processes (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                "name TEXT NOT NULL, arrival INTEGER NOT NULL, burst INTEGER NOT NULL, priority INTEGER NOT NULL);");
        execute("CREATE TABLE IF NOT EXISTS runs (id INTEGER PRIMARY KEY AUTOINCREMENT, "
                "created TEXT NOT NULL DEFAULT (strftime('%Y-%m-%dT%H:%M:%fZ','now')), result TEXT NOT NULL);");
        execute("CREATE TABLE IF NOT EXISTS settings (key TEXT PRIMARY KEY, value TEXT NOT NULL);");
        Statement initialized(db, "SELECT value FROM settings WHERE key='initialized'");
        if (sqlite3_step(initialized.value) != SQLITE_ROW) {
            loadSample();
            execute("INSERT INTO settings VALUES ('initialized','1');");
        }
    } catch (...) {
        sqlite3_close(db);
        db = nullptr;
        throw;
    }
}
Database::~Database() { if (db) sqlite3_close(db); }
void Database::execute(const std::string& sql) {
    char* error = nullptr;
    if (sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &error) != SQLITE_OK) {
        std::string message = error ? error : "Database error.";
        sqlite3_free(error);
        throw std::runtime_error(message);
    }
}
std::vector<Process> Database::processes() {
    Statement q(db, "SELECT id,name,arrival,burst,priority FROM processes ORDER BY id");
    std::vector<Process> list;
    int status;
    while ((status = sqlite3_step(q.value)) == SQLITE_ROW)
        list.push_back({sqlite3_column_int(q.value,0), columnText(q.value,1), sqlite3_column_int(q.value,2),
                        sqlite3_column_int(q.value,3), sqlite3_column_int(q.value,4)});
    if (status != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
    return list;
}
void Database::saveProcess(const Process& p) {
    if (p.id) {
        Statement q(db, "UPDATE processes SET name=?,arrival=?,burst=?,priority=? WHERE id=?");
        q.text(1,p.name); q.number(2,p.arrival); q.number(3,p.burst); q.number(4,p.priority); q.number(5,p.id);
        q.finish(db);
        if (!sqlite3_changes(db)) throw std::invalid_argument("Process not found.");
    } else {
        Statement q(db, "INSERT INTO processes(name,arrival,burst,priority) VALUES (?,?,?,?)");
        q.text(1,p.name); q.number(2,p.arrival); q.number(3,p.burst); q.number(4,p.priority); q.finish(db);
    }
}
void Database::deleteProcess(int id) {
    Statement q(db, "DELETE FROM processes WHERE id=?");
    q.number(1,id); q.finish(db);
}
void Database::clearProcesses() { execute("DELETE FROM processes;"); }
void Database::loadSample() {
    execute("BEGIN IMMEDIATE;");
    try {
        clearProcesses();
        saveProcess({0,"System Update",0,6,2});
        saveProcess({0,"File Review",1,3,3});
        saveProcess({0,"Security Scan",2,5,1});
        saveProcess({0,"Data Backup",4,4,2});
        execute("COMMIT;");
    } catch (...) { execute("ROLLBACK;"); throw; }
}
void Database::saveRun(const std::string& json) {
    Statement q(db, "INSERT INTO runs(result) VALUES (?)");
    q.text(1,json); q.finish(db);
}
std::vector<SavedRun> Database::runs() {
    Statement q(db, "SELECT id,created,result FROM runs ORDER BY id DESC LIMIT 100");
    std::vector<SavedRun> list;
    int status;
    while ((status = sqlite3_step(q.value)) == SQLITE_ROW)
        list.push_back({sqlite3_column_int(q.value,0), columnText(q.value,1), columnText(q.value,2)});
    if (status != SQLITE_DONE) throw std::runtime_error(sqlite3_errmsg(db));
    return list;
}
