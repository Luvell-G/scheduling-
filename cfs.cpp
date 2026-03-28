// cfs.cpp

#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <string>
#include <cmath>

struct Process {
    std::string id;
    int arrival_time;
    int burst_time;
    int priority;      // Use as simplified "nice"
    int remaining_time;
    int waiting_time;
    int turnaround_time;
    double vruntime;
};

struct HeapNode {
    double vruntime;
    int index;
};

struct CompareHeap {
    bool operator()(const HeapNode& a, const HeapNode& b) const {
        if (std::abs(a.vruntime - b.vruntime) > 1e-9) {
            return a.vruntime > b.vruntime;   // min-heap
        }
        return a.index > b.index;             // tie-breaker
    }
};

void calculateMetrics(std::vector<Process>& processes, int total_time) {
    double avg_wait = 0, avg_turn = 0;

    for (auto& p : processes) {
        avg_wait += p.waiting_time;
        avg_turn += p.turnaround_time;
    }

    avg_wait /= processes.size();
    avg_turn /= processes.size();

    double cpu_util = (double)total_time / total_time * 100; // 100% here

    std::cout << "\nProcess Metrics:\n";
    for (auto& p : processes) {
        std::cout << p.id
                  << " | Waiting Time: " << p.waiting_time
                  << " | Turnaround Time: " << p.turnaround_time
                  << "\n";
    }

    std::cout << "\nAvg Waiting Time: " << avg_wait << "\n";
    std::cout << "Avg Turnaround Time: " << avg_turn << "\n";
    std::cout << "CPU Utilization: " << cpu_util << "%\n";
}

void printGantt(const std::vector<std::pair<std::string, int>>& gantt) {
    std::cout << "\nGantt Chart:\n";
    for (size_t i = 0; i < gantt.size(); i++) {
        std::cout << gantt[i].second << " " << gantt[i].first << " ";
    }
    std::cout << "\n";
}

int main() {
    std::vector<Process> processes = {
        {"P1", 0, 8, 2, 8, 0, 0, 0.0},
        {"P2", 1, 4, 1, 4, 0, 0, 0.0},
        {"P3", 2, 9, 3, 9, 0, 0, 0.0},
        {"P4", 3, 5, 4, 5, 0, 0, 0.0}
    };

    int current_time = 0;
    int completed = 0;
    int n = processes.size();

    std::priority_queue<HeapNode, std::vector<HeapNode>, CompareHeap> min_heap;
    std::vector<bool> added(n, false);

    std::vector<std::pair<std::string, int>> gantt;
    std::string last_process = "";

    auto add_arrivals = [&](int time) {
        for (int i = 0; i < n; i++) {
            if (!added[i] && processes[i].arrival_time <= time) {
                min_heap.push({processes[i].vruntime, i});
                added[i] = true;
            }
        }
    };

    while (completed < n) {
        add_arrivals(current_time);

        if (min_heap.empty()) {
            current_time++;
            continue;
        }

        HeapNode node = min_heap.top();
        min_heap.pop();
        int idx = node.index;

        // Skip stale heap entries
        if (std::abs(node.vruntime - processes[idx].vruntime) > 1e-9 ||
            processes[idx].remaining_time <= 0) {
            continue;
        }

        // Record context switch
        if (last_process != processes[idx].id) {
            gantt.push_back({processes[idx].id, current_time});
            last_process = processes[idx].id;
        }

        // Run for 1 unit of actual time
        processes[idx].remaining_time--;
        current_time++;

        // Update vruntime using assignment's simplified formula
        processes[idx].vruntime += 1.0 / processes[idx].priority;

        add_arrivals(current_time);

        if (processes[idx].remaining_time == 0) {
            completed++;
            int completion_time = current_time;
            processes[idx].turnaround_time =
                completion_time - processes[idx].arrival_time;
            processes[idx].waiting_time =
                processes[idx].turnaround_time - processes[idx].burst_time;
        } else {
            min_heap.push({processes[idx].vruntime, idx});
        }
    }

    gantt.push_back({"END", current_time});

    calculateMetrics(processes, current_time);
    printGantt(gantt);

    return 0;
}