#include "scheduler.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
bool close(double a, double b) { return std::abs(a-b) < 0.00001; }
int main() {
    try {
        std::vector<Process> p = {{1,"A",0,6,3},{2,"B",1,2,2},{3,"C",2,4,1},{4,"D",3,1,3}};
        auto fcfs = scheduleProcesses(p,"FCFS");
        auto sjf = scheduleProcesses(p,"SJF");
        auto priority = scheduleProcesses(p,"Priority");
        check(fcfs.results[0].process.id == 1 && fcfs.results[1].process.id == 2 &&
              fcfs.results[2].process.id == 3 && fcfs.results[3].process.id == 4,"FCFS order");
        check(sjf.results[1].process.id == 4 && sjf.results[2].process.id == 2,"SJF order");
        check(priority.results[1].process.id == 3 && priority.results[2].process.id == 2,"Priority order");
        check(close(fcfs.averageWaiting,5) && close(fcfs.averageTurnaround,8.25),"FCFS averages");
        check(close(fcfs.utilization,100) && fcfs.finish == 13,"Utilization");
        auto idle = scheduleProcesses({{1,"A",3,2,2},{2,"B",9,1,1}},"Priority");
        check(idle.segments.size() == 4 && idle.segments[0].processId == 0 &&
              idle.segments[2].start == 5 && idle.segments[2].end == 9,"Idle intervals");
        check(close(idle.utilization,30) && close(idle.throughput,0.2),"Idle metrics");
        auto ties = scheduleProcesses({{3,"C",0,2,1},{1,"A",0,2,1},{2,"B",0,2,1}},"Priority");
        check(ties.results[0].process.id == 1 && ties.results[1].process.id == 2,"Tie order");
        bool rejected = false;
        try { scheduleProcesses({{1,"Bad",0,0,1}},"FCFS"); }
        catch (const std::invalid_argument&) { rejected = true; }
        check(rejected,"Invalid burst rejected");
        check(scheduleProcesses({},"FCFS").results.empty(),"Empty input");
        std::cout << "All scheduler tests passed.\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
