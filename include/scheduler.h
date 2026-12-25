#pragma once
#include <string>
#include <vector>

struct Process {
    int id;
    std::string name;
    int arrival;
    int burst;
    int priority; // 1 is highest
};

struct Result {
    Process process;
    int start;
    int completion;
    int waiting;
    int turnaround;
};

struct Segment {
    int processId; // 0 denotes an idle interval
    std::string name;
    int start;
    int end;
};

struct Schedule {
    std::string algorithm;
    std::vector<Result> results;
    std::vector<Segment> segments;
    double averageWaiting = 0;
    double averageTurnaround = 0;
    double utilization = 0;
    double throughput = 0;
    int finish = 0;
};

// Non-preemptive, single CPU simulation. Equal choices use arrival then ID.
Schedule scheduleProcesses(const std::vector<Process>& processes, const std::string& algorithm);
std::string scheduleJson(const Schedule& schedule);
std::string jsonString(const std::string& value);
