// simulator.cpp
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <numeric>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

struct Process {
    std::string id;
    int arrival_time = 0;
    int burst_time = 0;
    int priority = 1;          // Lower = higher priority
    int remaining_time = 0;
    int waiting_time = 0;
    int turnaround_time = 0;
    int deadline = 0;          // Optional / EDF
    double vruntime = 0.0;     // CFS
    int queue_level = 0;       // MLFQ helper
    int io_block_until = -1;   // Optional I/O simulation
    int tickets = 1;           // Lottery helper
};

struct SimulationOptions {
    int quantum = 4;
    int num_random = 10;
    int deadline_factor = 2;
    int aging_interval = 5;
    bool enable_io = false;
    int io_every = 3;          // block every N cpu quanta/units used
    int io_duration = 2;
    unsigned int seed = 42;
};

static bool byArrivalThenId(const Process& a, const Process& b) {
    if (a.arrival_time != b.arrival_time) return a.arrival_time < b.arrival_time;
    return a.id < b.id;
}

void resetProcesses(std::vector<Process>& processes, int deadline_factor) {
    for (auto& p : processes) {
        p.remaining_time = p.burst_time;
        p.waiting_time = 0;
        p.turnaround_time = 0;
        p.vruntime = 0.0;
        p.queue_level = 0;
        p.io_block_until = -1;
        p.deadline = (p.deadline > 0) ? p.deadline : (p.arrival_time + p.burst_time * deadline_factor);
        p.tickets = std::max(1, 10 / std::max(1, p.priority));
    }
    std::sort(processes.begin(), processes.end(), byArrivalThenId);
}

void calculateMetrics(
    const std::vector<Process>& processes,
    int total_time,
    double& avg_wait,
    double& avg_turn,
    double& cpu_util,
    double& throughput
) {
    avg_wait = 0.0;
    avg_turn = 0.0;

    for (const auto& p : processes) {
        avg_wait += p.waiting_time;
        avg_turn += p.turnaround_time;
    }

    const int n = static_cast<int>(processes.size());
    if (n > 0) {
        avg_wait /= n;
        avg_turn /= n;
    }

    const int total_burst = std::accumulate(
        processes.begin(), processes.end(), 0,
        [](int sum, const Process& p) { return sum + p.burst_time; }
    );

    cpu_util = (total_time > 0) ? (100.0 * total_burst / total_time) : 0.0;
    throughput = (total_time > 0) ? (static_cast<double>(n) / total_time) : 0.0;
}

void printGantt(const std::vector<std::pair<std::string, int>>& gantt) {
    std::cout << "Gantt Chart: ";
    for (const auto& entry : gantt) {
        std::cout << entry.first << "(" << entry.second << ") ";
    }
    std::cout << "\n";
}

void printPerProcess(const std::vector<Process>& processes) {
    std::cout << "Per-process results:\n";
    for (const auto& p : processes) {
        std::cout << "  " << p.id
                  << " | arrival=" << p.arrival_time
                  << " | burst=" << p.burst_time
                  << " | priority=" << p.priority
                  << " | deadline=" << p.deadline
                  << " | waiting=" << p.waiting_time
                  << " | turnaround=" << p.turnaround_time
                  << "\n";
    }
}

void printResults(
    const std::vector<Process>& processes,
    int total_time,
    const std::vector<std::pair<std::string, int>>& gantt
) {
    double avg_wait, avg_turn, cpu_util, throughput;
    calculateMetrics(processes, total_time, avg_wait, avg_turn, cpu_util, throughput);

    printGantt(gantt);
    printPerProcess(processes);
    std::cout << "Average Waiting Time: " << avg_wait << "\n";
    std::cout << "Average Turnaround Time: " << avg_turn << "\n";
    std::cout << "CPU Utilization: " << cpu_util << "%\n";
    std::cout << "Throughput: " << throughput << " processes/unit time\n";
    std::cout << "Total Time: " << total_time << "\n";
}

std::string resultsToString(
    const std::vector<Process>& processes,
    int total_time,
    const std::vector<std::pair<std::string, int>>& gantt
) {
    std::ostringstream out;
    double avg_wait, avg_turn, cpu_util, throughput;
    calculateMetrics(processes, total_time, avg_wait, avg_turn, cpu_util, throughput);

    out << "Gantt Chart: ";
    for (const auto& entry : gantt) {
        out << entry.first << "(" << entry.second << ") ";
    }
    out << "\n";

    out << "Per-process results:\n";
    for (const auto& p : processes) {
        out << "  " << p.id
            << " | arrival=" << p.arrival_time
            << " | burst=" << p.burst_time
            << " | priority=" << p.priority
            << " | deadline=" << p.deadline
            << " | waiting=" << p.waiting_time
            << " | turnaround=" << p.turnaround_time
            << "\n";
    }

    out << "Average Waiting Time: " << avg_wait << "\n";
    out << "Average Turnaround Time: " << avg_turn << "\n";
    out << "CPU Utilization: " << cpu_util << "%\n";
    out << "Throughput: " << throughput << " processes/unit time\n";
    out << "Total Time: " << total_time << "\n";
    return out.str();
}

// ------------------------------
// Base class
// ------------------------------
class Scheduler {
public:
    virtual ~Scheduler() = default;
    virtual std::string name() const = 0;
    virtual void schedule(
        std::vector<Process>& processes,
        std::vector<std::pair<std::string, int>>& gantt,
        int& total_time,
        const SimulationOptions& options
    ) = 0;
};

// ------------------------------
// Helpers
// ------------------------------
void finalizeProcess(Process& p, int completion_time) {
    p.turnaround_time = completion_time - p.arrival_time;
    p.waiting_time = p.turnaround_time - p.burst_time;
}

bool isReady(const Process& p, int current_time) {
    return p.arrival_time <= current_time &&
           p.remaining_time > 0 &&
           (p.io_block_until == -1 || p.io_block_until <= current_time);
}

void maybeAppendGantt(
    std::vector<std::pair<std::string, int>>& gantt,
    const std::string& id
) {
    if (gantt.empty() || gantt.back().first != id) {
        gantt.emplace_back(id, 1);
    } else {
        gantt.back().second++;
    }
}

// ------------------------------
// 1. FCFS
// ------------------------------
class FCFSScheduler : public Scheduler {
public:
    std::string name() const override { return "FCFS"; }

    void schedule(std::vector<Process>& processes,
                  std::vector<std::pair<std::string, int>>& gantt,
                  int& total_time,
                  const SimulationOptions&) override {
        std::sort(processes.begin(), processes.end(), byArrivalThenId);

        int current_time = 0;
        for (auto& p : processes) {
            if (current_time < p.arrival_time) {
                current_time = p.arrival_time;
            }
            maybeAppendGantt(gantt, p.id);
            gantt.back().second = p.burst_time;

            current_time += p.burst_time;
            p.remaining_time = 0;
            finalizeProcess(p, current_time);
        }
        total_time = current_time;
    }
};

// ------------------------------
// 2. SJF Non-preemptive
// ------------------------------
class SJFScheduler : public Scheduler {
public:
    std::string name() const override { return "SJF"; }

    void schedule(std::vector<Process>& processes,
                  std::vector<std::pair<std::string, int>>& gantt,
                  int& total_time,
                  const SimulationOptions&) override {
        const int n = static_cast<int>(processes.size());
        std::vector<bool> done(n, false);
        int completed = 0;
        int current_time = 0;

        while (completed < n) {
            int best = -1;
            for (int i = 0; i < n; ++i) {
                if (!done[i] && processes[i].arrival_time <= current_time) {
                    if (best == -1 ||
                        processes[i].burst_time < processes[best].burst_time ||
                        (processes[i].burst_time == processes[best].burst_time &&
                         processes[i].arrival_time < processes[best].arrival_time)) {
                        best = i;
                    }
                }
            }

            if (best == -1) {
                current_time++;
                continue;
            }

            maybeAppendGantt(gantt, processes[best].id);
            gantt.back().second = processes[best].burst_time;

            current_time += processes[best].burst_time;
            processes[best].remaining_time = 0;
            finalizeProcess(processes[best], current_time);
            done[best] = true;
            completed++;
        }

        total_time = current_time;
    }
};

// ------------------------------
// 3. SRTF
// ------------------------------
class SRTFScheduler : public Scheduler {
public:
    std::string name() const override { return "SRTF"; }

    void schedule(std::vector<Process>& processes,
                  std::vector<std::pair<std::string, int>>& gantt,
                  int& total_time,
                  const SimulationOptions& options) override {
        int completed = 0;
        int current_time = 0;
        const int n = static_cast<int>(processes.size());
        std::vector<int> cpu_used(n, 0);

        while (completed < n) {
            int best = -1;
            for (int i = 0; i < n; ++i) {
                if (isReady(processes[i], current_time)) {
                    if (best == -1 ||
                        processes[i].remaining_time < processes[best].remaining_time ||
                        (processes[i].remaining_time == processes[best].remaining_time &&
                         processes[i].arrival_time < processes[best].arrival_time)) {
                        best = i;
                    }
                }
            }

            if (best == -1) {
                current_time++;
                continue;
            }

            maybeAppendGantt(gantt, processes[best].id);
            processes[best].remaining_time--;
            gantt.back().second++;
            current_time++;
            cpu_used[best]++;

            if (options.enable_io && cpu_used[best] > 0 &&
                cpu_used[best] % options.io_every == 0 &&
                processes[best].remaining_time > 0) {
                processes[best].io_block_until = current_time + options.io_duration;
            }

            if (processes[best].remaining_time == 0) {
                finalizeProcess(processes[best], current_time);
                completed++;
            }
        }

        total_time = current_time;
    }
};

// ------------------------------
// 4. Priority Non-preemptive with aging
// ------------------------------
class PriorityScheduler : public Scheduler {
public:
    std::string name() const override { return "Priority"; }

    void schedule(std::vector<Process>& processes,
                  std::vector<std::pair<std::string, int>>& gantt,
                  int& total_time,
                  const SimulationOptions& options) override {
        const int n = static_cast<int>(processes.size());
        std::vector<bool> done(n, false);
        std::vector<int> dynamic_priority(n);
        for (int i = 0; i < n; ++i) dynamic_priority[i] = processes[i].priority;

        int completed = 0;
        int current_time = 0;
        int last_aging = 0;

        while (completed < n) {
            if (current_time - last_aging >= options.aging_interval) {
                for (int i = 0; i < n; ++i) {
                    if (!done[i] && processes[i].arrival_time <= current_time) {
                        dynamic_priority[i] = std::max(1, dynamic_priority[i] - 1);
                    }
                }
                last_aging = current_time;
            }

            int best = -1;
            for (int i = 0; i < n; ++i) {
                if (!done[i] && processes[i].arrival_time <= current_time) {
                    if (best == -1 ||
                        dynamic_priority[i] < dynamic_priority[best] ||
                        (dynamic_priority[i] == dynamic_priority[best] &&
                         processes[i].arrival_time < processes[best].arrival_time)) {
                        best = i;
                    }
                }
            }

            if (best == -1) {
                current_time++;
                continue;
            }

            maybeAppendGantt(gantt, processes[best].id);
            gantt.back().second = processes[best].burst_time;
            current_time += processes[best].burst_time;
            processes[best].remaining_time = 0;
            finalizeProcess(processes[best], current_time);
            done[best] = true;
            completed++;
        }

        total_time = current_time;
    }
};

// ------------------------------
// 5. Round Robin
// ------------------------------
class RoundRobinScheduler : public Scheduler {
private:
    int quantum;
public:
    explicit RoundRobinScheduler(int q) : quantum(q) {}

    std::string name() const override { return "Round Robin"; }

    void schedule(std::vector<Process>& processes,
                  std::vector<std::pair<std::string, int>>& gantt,
                  int& total_time,
                  const SimulationOptions& options) override {
        std::sort(processes.begin(), processes.end(), byArrivalThenId);
        std::queue<int> ready;
        int current_time = 0;
        int completed = 0;
        int idx = 0;
        const int n = static_cast<int>(processes.size());
        std::vector<int> cpu_used(n, 0);

        while (completed < n) {
            while (idx < n && processes[idx].arrival_time <= current_time) {
                ready.push(idx++);
            }

            if (ready.empty()) {
                current_time++;
                continue;
            }

            int cur = ready.front();
            ready.pop();

            if (!isReady(processes[cur], current_time)) {
                current_time++;
                ready.push(cur);
                continue;
            }

            int run = std::min(quantum, processes[cur].remaining_time);
            maybeAppendGantt(gantt, processes[cur].id);
            gantt.back().second += run;

            processes[cur].remaining_time -= run;
            current_time += run;
            cpu_used[cur] += run;

            while (idx < n && processes[idx].arrival_time <= current_time) {
                ready.push(idx++);
            }

            if (options.enable_io && cpu_used[cur] > 0 &&
                cpu_used[cur] % options.io_every == 0 &&
                processes[cur].remaining_time > 0) {
                processes[cur].io_block_until = current_time + options.io_duration;
            }

            if (processes[cur].remaining_time > 0) {
                ready.push(cur);
            } else {
                finalizeProcess(processes[cur], current_time);
                completed++;
            }
        }

        total_time = current_time;
    }
};

// ------------------------------
// 6. Multilevel Queue
// High: RR(q=4) if priority < 3
// Low : FCFS otherwise
// ------------------------------
class MLQScheduler : public Scheduler {
public:
    std::string name() const override { return "Multilevel Queue"; }

    void schedule(std::vector<Process>& processes,
                  std::vector<std::pair<std::string, int>>& gantt,
                  int& total_time,
                  const SimulationOptions&) override {
        std::sort(processes.begin(), processes.end(), byArrivalThenId);
        std::queue<int> high, low;
        int idx = 0, current_time = 0, completed = 0;
        const int n = static_cast<int>(processes.size());
        const int quantum = 4;

        auto addArrivals = [&]() {
            while (idx < n && processes[idx].arrival_time <= current_time) {
                if (processes[idx].priority < 3) high.push(idx);
                else low.push(idx);
                idx++;
            }
        };

        while (completed < n) {
            addArrivals();

            if (!high.empty()) {
                int cur = high.front(); high.pop();
                int run = std::min(quantum, processes[cur].remaining_time);
                maybeAppendGantt(gantt, processes[cur].id);
                gantt.back().second += run;

                processes[cur].remaining_time -= run;
                current_time += run;
                addArrivals();

                if (processes[cur].remaining_time > 0) high.push(cur);
                else {
                    finalizeProcess(processes[cur], current_time);
                    completed++;
                }
            } else if (!low.empty()) {
                int cur = low.front(); low.pop();
                maybeAppendGantt(gantt, processes[cur].id);
                gantt.back().second += processes[cur].remaining_time;

                current_time += processes[cur].remaining_time;
                processes[cur].remaining_time = 0;
                finalizeProcess(processes[cur], current_time);
                completed++;
            } else {
                current_time++;
            }
        }

        total_time = current_time;
    }
};

// ------------------------------
// 7. MLFQ
// Q0 RR 2, Q1 RR 4, Q2 FCFS
// ------------------------------
class MLFQScheduler : public Scheduler {
public:
    std::string name() const override { return "MLFQ"; }

    void schedule(std::vector<Process>& processes,
                  std::vector<std::pair<std::string, int>>& gantt,
                  int& total_time,
                  const SimulationOptions&) override {
        std::sort(processes.begin(), processes.end(), byArrivalThenId);
        std::queue<int> q0, q1, q2;
        int idx = 0, current_time = 0, completed = 0;
        const int n = static_cast<int>(processes.size());

        auto addArrivals = [&]() {
            while (idx < n && processes[idx].arrival_time <= current_time) {
                q0.push(idx++);
            }
        };

        while (completed < n) {
            addArrivals();

            if (!q0.empty()) {
                int cur = q0.front(); q0.pop();
                int run = std::min(2, processes[cur].remaining_time);
                maybeAppendGantt(gantt, processes[cur].id);
                gantt.back().second += run;
                processes[cur].remaining_time -= run;
                current_time += run;
                addArrivals();

                if (processes[cur].remaining_time > 0) q1.push(cur);
                else {
                    finalizeProcess(processes[cur], current_time);
                    completed++;
                }
            } else if (!q1.empty()) {
                int cur = q1.front(); q1.pop();
                int run = std::min(4, processes[cur].remaining_time);
                maybeAppendGantt(gantt, processes[cur].id);
                gantt.back().second += run;
                processes[cur].remaining_time -= run;
                current_time += run;
                addArrivals();

                if (processes[cur].remaining_time > 0) q2.push(cur);
                else {
                    finalizeProcess(processes[cur], current_time);
                    completed++;
                }
            } else if (!q2.empty()) {
                int cur = q2.front(); q2.pop();
                maybeAppendGantt(gantt, processes[cur].id);
                gantt.back().second += processes[cur].remaining_time;
                current_time += processes[cur].remaining_time;
                processes[cur].remaining_time = 0;
                finalizeProcess(processes[cur], current_time);
                completed++;
            } else {
                current_time++;
            }
        }

        total_time = current_time;
    }
};

// ------------------------------
// 8. Lottery
// ------------------------------
class LotteryScheduler : public Scheduler {
private:
    std::mt19937 gen;
public:
    explicit LotteryScheduler(unsigned int seed) : gen(seed) {}

    std::string name() const override { return "Lottery"; }

    void schedule(std::vector<Process>& processes,
                  std::vector<std::pair<std::string, int>>& gantt,
                  int& total_time,
                  const SimulationOptions&) override {
        int current_time = 0;
        int completed = 0;
        const int n = static_cast<int>(processes.size());

        while (completed < n) {
            std::vector<int> ready;
            int total_tickets = 0;

            for (int i = 0; i < n; ++i) {
                if (processes[i].arrival_time <= current_time && processes[i].remaining_time > 0) {
                    ready.push_back(i);
                    total_tickets += std::max(1, 10 / std::max(1, processes[i].priority));
                }
            }

            if (ready.empty()) {
                current_time++;
                continue;
            }

            std::uniform_int_distribution<int> dist(1, total_tickets);
            int winner = dist(gen);

            int chosen = ready.front();
            int cumulative = 0;
            for (int idx : ready) {
                cumulative += std::max(1, 10 / std::max(1, processes[idx].priority));
                if (winner <= cumulative) {
                    chosen = idx;
                    break;
                }
            }

            maybeAppendGantt(gantt, processes[chosen].id);
            gantt.back().second++;
            processes[chosen].remaining_time--;
            current_time++;

            if (processes[chosen].remaining_time == 0) {
                finalizeProcess(processes[chosen], current_time);
                completed++;
            }
        }

        total_time = current_time;
    }
};

// ------------------------------
// 9. Simplified CFS
// ------------------------------
class CFSScheduler : public Scheduler {
public:
    std::string name() const override { return "CFS"; }

    void schedule(std::vector<Process>& processes,
                  std::vector<std::pair<std::string, int>>& gantt,
                  int& total_time,
                  const SimulationOptions&) override {
        int current_time = 0;
        int completed = 0;
        const int n = static_cast<int>(processes.size());

        while (completed < n) {
            int best = -1;
            for (int i = 0; i < n; ++i) {
                if (processes[i].arrival_time <= current_time && processes[i].remaining_time > 0) {
                    if (best == -1 ||
                        processes[i].vruntime < processes[best].vruntime - 1e-9 ||
                        (std::abs(processes[i].vruntime - processes[best].vruntime) < 1e-9 &&
                         processes[i].arrival_time < processes[best].arrival_time)) {
                        best = i;
                    }
                }
            }

            if (best == -1) {
                current_time++;
                continue;
            }

            maybeAppendGantt(gantt, processes[best].id);
            gantt.back().second++;
            processes[best].remaining_time--;
            current_time++;
            processes[best].vruntime += 1.0 / std::max(1, processes[best].priority);

            if (processes[best].remaining_time == 0) {
                finalizeProcess(processes[best], current_time);
                completed++;
            }
        }

        total_time = current_time;
    }
};

// ------------------------------
// 10. EDF
// ------------------------------
class EDFScheduler : public Scheduler {
public:
    std::string name() const override { return "EDF"; }

    void schedule(std::vector<Process>& processes,
                  std::vector<std::pair<std::string, int>>& gantt,
                  int& total_time,
                  const SimulationOptions&) override {
        const int n = static_cast<int>(processes.size());
        std::vector<bool> done(n, false);
        int completed = 0;
        int current_time = 0;

        while (completed < n) {
            int best = -1;
            for (int i = 0; i < n; ++i) {
                if (!done[i] && processes[i].arrival_time <= current_time) {
                    if (best == -1 ||
                        processes[i].deadline < processes[best].deadline ||
                        (processes[i].deadline == processes[best].deadline &&
                         processes[i].arrival_time < processes[best].arrival_time)) {
                        best = i;
                    }
                }
            }

            if (best == -1) {
                current_time++;
                continue;
            }

            maybeAppendGantt(gantt, processes[best].id);
            gantt.back().second += processes[best].remaining_time;
            current_time += processes[best].remaining_time;
            processes[best].remaining_time = 0;
            finalizeProcess(processes[best], current_time);
            done[best] = true;
            completed++;
        }

        total_time = current_time;
    }
};

// ------------------------------
// load / generate
// Input format supported:
// id arrival burst priority [deadline]
// ------------------------------
std::vector<Process> loadProcesses(const std::string& filename, int deadline_factor) {
    std::vector<Process> processes;
    std::ifstream file(filename);
    if (!file) {
        std::cerr << "Error opening file: " << filename << "\n";
        return processes;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        if (line[0] == '#') continue;

        std::istringstream iss(line);
        Process p;
        if (!(iss >> p.id >> p.arrival_time >> p.burst_time >> p.priority)) {
            continue;
        }
        if (!(iss >> p.deadline)) {
            p.deadline = p.arrival_time + p.burst_time * deadline_factor;
        }
        p.remaining_time = p.burst_time;
        p.tickets = std::max(1, 10 / std::max(1, p.priority));
        processes.push_back(p);
    }

    std::sort(processes.begin(), processes.end(), byArrivalThenId);
    return processes;
}

std::vector<Process> generateRandomProcesses(int num, int deadline_factor, unsigned int seed) {
    std::vector<Process> processes;
    std::mt19937 gen(seed);
    std::uniform_int_distribution<int> at_dist(0, 19);
    std::uniform_int_distribution<int> bt_dist(1, 10);
    std::uniform_int_distribution<int> pri_dist(1, 5);

    for (int i = 0; i < num; ++i) {
        Process p;
        p.id = "P" + std::to_string(i + 1);
        p.arrival_time = at_dist(gen);
        p.burst_time = bt_dist(gen);
        p.priority = pri_dist(gen);
        p.remaining_time = p.burst_time;
        p.deadline = p.arrival_time + p.burst_time * deadline_factor;
        p.tickets = std::max(1, 10 / std::max(1, p.priority));
        processes.push_back(p);
    }

    std::sort(processes.begin(), processes.end(), byArrivalThenId);
    return processes;
}

void printUsage() {
    std::cout
        << "Usage:\n"
        << "  ./simulator --scheduler <name> [options]\n\n"
        << "Schedulers:\n"
        << "  fcfs sjf srtf priority rr mlq mlfq lottery cfs edf\n\n"
        << "Options:\n"
        << "  --input tasks.txt\n"
        << "  --random 1\n"
        << "  --num 20\n"
        << "  --quantum 4\n"
        << "  --output log.txt\n"
        << "  --deadline-factor 2\n"
        << "  --aging 5\n"
        << "  --io 1\n"
        << "  --io-every 3\n"
        << "  --io-duration 2\n"
        << "  --seed 42\n";
}

int main(int argc, char* argv[]) {
    std::map<std::string, std::string> args;
    for (int i = 1; i < argc; i += 2) {
        args[argv[i]] = (i + 1 < argc) ? argv[i + 1] : "";
    }

    if (!args.count("--scheduler")) {
        printUsage();
        return 1;
    }

    SimulationOptions options;
    options.quantum = args.count("--quantum") ? std::stoi(args["--quantum"]) : 4;
    options.num_random = args.count("--num") ? std::stoi(args["--num"]) : 10;
    options.deadline_factor = args.count("--deadline-factor") ? std::stoi(args["--deadline-factor"]) : 2;
    options.aging_interval = args.count("--aging") ? std::stoi(args["--aging"]) : 5;
    options.enable_io = args.count("--io") ? (args["--io"] == "1") : false;
    options.io_every = args.count("--io-every") ? std::stoi(args["--io-every"]) : 3;
    options.io_duration = args.count("--io-duration") ? std::stoi(args["--io-duration"]) : 2;
    options.seed = args.count("--seed") ? static_cast<unsigned int>(std::stoul(args["--seed"])) : 42U;

    const std::string scheduler_type = args["--scheduler"];
    const bool use_random = args.count("--random") && args["--random"] == "1";
    const std::string input_file = args.count("--input") ? args["--input"] : "";
    const std::string output_file = args.count("--output") ? args["--output"] : "";

    std::vector<Process> processes;
    if (use_random) {
        processes = generateRandomProcesses(options.num_random, options.deadline_factor, options.seed);
    } else if (!input_file.empty()) {
        processes = loadProcesses(input_file, options.deadline_factor);
    } else {
        processes = {
            {"P1", 0, 8, 2, 8},
            {"P2", 1, 4, 1, 4},
            {"P3", 2, 9, 3, 9},
            {"P4", 3, 5, 4, 5}
        };
        resetProcesses(processes, options.deadline_factor);
    }

    if (processes.empty()) {
        std::cerr << "No processes loaded.\n";
        return 1;
    }

    resetProcesses(processes, options.deadline_factor);

    std::unique_ptr<Scheduler> scheduler;

    if (scheduler_type == "fcfs") {
        scheduler = std::make_unique<FCFSScheduler>();
    } else if (scheduler_type == "sjf") {
        scheduler = std::make_unique<SJFScheduler>();
    } else if (scheduler_type == "srtf") {
        scheduler = std::make_unique<SRTFScheduler>();
    } else if (scheduler_type == "priority") {
        scheduler = std::make_unique<PriorityScheduler>();
    } else if (scheduler_type == "rr") {
        scheduler = std::make_unique<RoundRobinScheduler>(options.quantum);
    } else if (scheduler_type == "mlq") {
        scheduler = std::make_unique<MLQScheduler>();
    } else if (scheduler_type == "mlfq") {
        scheduler = std::make_unique<MLFQScheduler>();
    } else if (scheduler_type == "lottery") {
        scheduler = std::make_unique<LotteryScheduler>(options.seed);
    } else if (scheduler_type == "cfs") {
        scheduler = std::make_unique<CFSScheduler>();
    } else if (scheduler_type == "edf") {
        scheduler = std::make_unique<EDFScheduler>();
    } else {
        std::cerr << "Unknown scheduler: " << scheduler_type << "\n";
        printUsage();
        return 1;
    }

    std::vector<std::pair<std::string, int>> gantt;
    int total_time = 0;

    scheduler->schedule(processes, gantt, total_time, options);

    std::cout << "Scheduler: " << scheduler->name() << "\n";
    printResults(processes, total_time, gantt);

    if (!output_file.empty()) {
        std::ofstream log(output_file);
        if (log) {
            log << "Scheduler: " << scheduler->name() << "\n";
            log << resultsToString(processes, total_time, gantt);
            std::cout << "Results written to " << output_file << "\n";
        } else {
            std::cerr << "Could not write to " << output_file << "\n";
        }
    }

    return 0;
}