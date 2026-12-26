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
    int quantum = 0; // Used only by Round Robin.
    std::vector<Result> results;
    std::vector<Segment> segments;
    double averageWaiting = 0;
    double averageTurnaround = 0;
    double utilization = 0;
    double throughput = 0;
    int finish = 0;
};

// Single CPU simulation. Round Robin uses a positive time quantum.
Schedule scheduleProcesses(const std::vector<Process>& processes, const std::string& algorithm, int quantum = 2);
std::string scheduleJson(const Schedule& schedule);
std::string jsonString(const std::string& value);
