#include "scheduler.h"
#include <algorithm>
#include <iomanip>
#include <numeric>
#include <queue>
#include <set>
#include <sstream>
#include <stdexcept>

std::string jsonString(const std::string& value) {
    std::ostringstream out;
    out << '"';
    for (unsigned char c : value) {
        switch (c) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (c < 32) out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << int(c) << std::dec;
            else out << char(c);
        }
    }
    out << '"';
    return out.str();
}

Schedule scheduleProcesses(const std::vector<Process>& processes, const std::string& algorithm, int quantum) {
    if (algorithm != "FCFS" && algorithm != "SJF" && algorithm != "Priority" && algorithm != "RR")
        throw std::invalid_argument("Unknown scheduling algorithm.");
    if (processes.size() > 100) throw std::invalid_argument("At most 100 processes are allowed.");
    std::set<int> ids;
    for (const auto& p : processes) {
        if (p.id <= 0 || !ids.insert(p.id).second || p.arrival < 0 || p.arrival > 10000 ||
            p.burst < 1 || p.burst > 10000 || p.priority < 1 || p.priority > 3)
            throw std::invalid_argument("Invalid process values.");
    }
    Schedule s;
    s.algorithm = algorithm;
    if (algorithm == "RR") {
        if (quantum < 1 || quantum > 10000)
            throw std::invalid_argument("Quantum must be between 1 and 10000.");
        int slices = 0;
        for (const auto& p : processes) slices += (p.burst + quantum - 1) / quantum;
        if (slices > 20000)
            throw std::invalid_argument("Round Robin exceeds 20000 slices. Increase the quantum.");
        s.quantum = quantum;
        auto arrivals = processes;
        std::sort(arrivals.begin(), arrivals.end(), [](const Process& a, const Process& b) {
            return a.arrival != b.arrival ? a.arrival < b.arrival : a.id < b.id;
        });
        std::vector<int> remaining, firstStart(arrivals.size(), -1);
        for (const auto& p : arrivals) remaining.push_back(p.burst);
        std::queue<size_t> ready;
        size_t next = 0;
        int time = 0, busy = 0, totalWait = 0, totalTurnaround = 0;
        auto admit = [&] {
            while (next < arrivals.size() && arrivals[next].arrival <= time) ready.push(next++);
        };
        while (s.results.size() < arrivals.size()) {
            admit();
            if (ready.empty()) {
                int nextTime = arrivals[next].arrival;
                s.segments.push_back({0, "Idle", time, nextTime});
                time = nextTime;
                admit();
            }
            size_t i = ready.front(); ready.pop();
            const auto& p = arrivals[i];
            if (firstStart[i] < 0) firstStart[i] = time;
            int duration = std::min(quantum, remaining[i]);
            s.segments.push_back({p.id, p.name, time, time + duration});
            time += duration; busy += duration; remaining[i] -= duration;
            // Arrivals at the slice boundary enter before the preempted process.
            admit();
            if (remaining[i] > 0) ready.push(i);
            else {
                int turnaround = time - p.arrival;
                int wait = turnaround - p.burst;
                s.results.push_back({p, firstStart[i], time, wait, turnaround});
                totalWait += wait; totalTurnaround += turnaround;
            }
        }
        s.finish = time;
        if (!processes.empty()) {
            s.averageWaiting = double(totalWait) / processes.size();
            s.averageTurnaround = double(totalTurnaround) / processes.size();
        }
        if (time > 0) {
            s.utilization = 100.0 * busy / time;
            s.throughput = double(processes.size()) / time;
        }
        return s;
    }
    std::vector<bool> done(processes.size(), false);
    int time = 0, busy = 0, totalWaiting = 0, totalTurnaround = 0;
    auto earlier = [](const Process& a, const Process& b) {
        return a.arrival != b.arrival ? a.arrival < b.arrival : a.id < b.id;
    };
    auto preferred = [&](const Process& a, const Process& b) {
        if (algorithm == "SJF" && a.burst != b.burst) return a.burst < b.burst;
        if (algorithm == "Priority" && a.priority != b.priority) return a.priority < b.priority;
        return earlier(a, b);
    };
    while (s.results.size() < processes.size()) {
        int chosen = -1, nextArrival = -1;
        for (size_t i = 0; i < processes.size(); ++i) {
            if (done[i]) continue;
            const auto& p = processes[i];
            if (p.arrival <= time) {
                if (chosen < 0 || preferred(p, processes[chosen])) chosen = int(i);
            } else if (nextArrival < 0 || p.arrival < nextArrival) nextArrival = p.arrival;
        }
        if (chosen < 0) {
            s.segments.push_back({0, "Idle", time, nextArrival});
            time = nextArrival;
            continue;
        }
        const auto& p = processes[chosen];
        int finish = time + p.burst;
        int wait = time - p.arrival;
        int turnaround = finish - p.arrival;
        s.results.push_back({p, time, finish, wait, turnaround});
        s.segments.push_back({p.id, p.name, time, finish});
        totalWaiting += wait;
        totalTurnaround += turnaround;
        busy += p.burst;
        time = finish;
        done[chosen] = true;
    }
    s.finish = time;
    if (!processes.empty()) {
        s.averageWaiting = double(totalWaiting) / processes.size();
        s.averageTurnaround = double(totalTurnaround) / processes.size();
    }
    if (time > 0) {
        s.utilization = 100.0 * busy / time;
        s.throughput = double(processes.size()) / time;
    }
    return s;
}

std::string scheduleJson(const Schedule& s) {
    std::ostringstream o;
    o << std::fixed << std::setprecision(4);
    o << "{\"algorithm\":" << jsonString(s.algorithm) << ",\"averageWaiting\":" << s.averageWaiting
      << ",\"averageTurnaround\":" << s.averageTurnaround << ",\"utilization\":" << s.utilization
      << ",\"throughput\":" << s.throughput << ",\"finish\":" << s.finish
      << ",\"quantum\":" << s.quantum << ",\"results\":[";
    bool first = true;
    for (const auto& r : s.results) {
        if (!first) o << ',';
        first = false;
        const auto& p = r.process;
        o << "{\"id\":" << p.id << ",\"name\":" << jsonString(p.name) << ",\"arrival\":" << p.arrival
          << ",\"burst\":" << p.burst << ",\"priority\":" << p.priority << ",\"start\":" << r.start
          << ",\"completion\":" << r.completion << ",\"waiting\":" << r.waiting
          << ",\"turnaround\":" << r.turnaround << '}';
    }
    o << "],\"segments\":[";
    first = true;
    for (const auto& t : s.segments) {
        if (!first) o << ',';
        first = false;
        o << "{\"id\":" << t.processId << ",\"name\":" << jsonString(t.name)
          << ",\"start\":" << t.start << ",\"end\":" << t.end << '}';
    }
    o << "]}";
    return o.str();
}
