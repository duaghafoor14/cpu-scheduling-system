# OS Scheduling Studio

A Linux-ready CPU scheduling simulator and job queue workspace. The C++ engine models one CPU using FCFS, non-preemptive SJF, non-preemptive Priority and preemptive Round Robin scheduling. The browser interface provides process inputs, a simulator, Gantt charts and performance comparisons. SQLite stores the current workload and saved runs.

## Run in GitHub Codespaces

Open the repository with **Code → Codespaces → Create codespace**. The development container installs the compiler and CMake. In the Codespaces terminal, from the repository root, run

~~~bash
bash scripts/run.sh
~~~

Open port **8080** from the **Ports** tab. Keep the port private. Stop the server with Ctrl+C.

## Build and test on Ubuntu

~~~bash
sudo apt-get update
sudo apt-get install -y build-essential cmake
cmake -S . -B build
cmake --build build -j 2
ctest --test-dir build --output-on-failure
./build/job_queue
~~~

Open http://127.0.0.1:8080 locally. To change the port, run the executable with --port 8081.

## Using the simulator

1. Open **Processes** to edit the sample workload or add processes.
2. Open **Simulator**, select an algorithm and run it.
3. For **RR**, enter a positive time quantum before running.
4. Review **Results** for the execution timeline and calculated metrics.
5. Open **Performance** to compare all four algorithms using the current workload and a Round Robin quantum.

Arrival and burst values are simulated time units. Priority 1 is highest and 3 is lowest. SJF and Priority consider only arrived processes. Equal choices use arrival time, then process ID. FCFS, SJF and Priority run a selected process to completion. Round Robin rotates the ready queue after each quantum, placing newly arrived processes before the interrupted process at a slice boundary. Priority is ignored in Round Robin. Linux schedules the application itself independently.

Waiting = turnaround − burst, including all time spent waiting between Round Robin slices. Turnaround = completion − arrival. Utilization = busy time / elapsed time from zero to the last completion. Throughput = completed processes / elapsed time. Round Robin accepts a quantum from 1 to 10000 and limits a simulation to 20000 slices. The GUI shows the first 300 timeline segments for long schedules.

## Repository

- src/ and include/ contain the C++ scheduler, HTTP server and SQLite access.
- web/ contains the browser interface.
- tests/ contains scheduler checks.
- third_party/ contains pinned dependencies.
- data/ is created at runtime and excluded from Git.

## Third-party components

cpp-httplib v0.18.7 is distributed under the MIT license in third_party/cpp-httplib/LICENSE. SQLite 3.50.4 is public domain. The amalgamation is sourced from the sqlite3-binding files in [go-sqlite3 v1.14.32](https://github.com/mattn/go-sqlite3/tree/v1.14.32).
