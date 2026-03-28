// fcfs.cpp

#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <string>

struct Process {
    std::string id;
    int arrival_time;
    int burst_time;
    int priority;      // Lower number = higher priority
    int remaining_time;
    int waiting_time;
    int turnaround_time;
};

void calculateMetrics(std::vector<Process>& processes, int total_time) {
    double avg_wait = 0, avg_turn = 0;

    for (auto& p : processes) {
        avg_wait += p.waiting_time;
        avg_turn += p.turnaround_time;
    }

    avg_wait /= processes.size();
    avg_turn /= processes.size();

    double cpu_util = (double)total_time / total_time * 100;  // 100% here, no idle time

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
        std::cout << gantt[i].second << " ";
        std::cout << gantt[i].first << " ";
    }
    std::cout << gantt.back().second << "\n";
}

int main() {
    std::vector<Process> processes = {
        {"P1", 0, 8, 2, 8, 0, 0},
        {"P2", 1, 4, 1, 4, 0, 0},
        {"P3", 2, 9, 3, 9, 0, 0},
        {"P4", 3, 5, 4, 5, 0, 0}
    };

    // Sort by arrival time
    std::sort(processes.begin(), processes.end(),
        [](const Process& a, const Process& b) {
            return a.arrival_time < b.arrival_time;
        });

    std::vector<std::pair<std::string, int>> gantt;
    int current_time = 0;

    // FCFS scheduling loop
    for (auto& p : processes) {
        // If CPU is idle, jump forward to the process arrival time
        if (current_time < p.arrival_time) {
            current_time = p.arrival_time;
        }

        int start_time = current_time;

        // Waiting time = time process starts - arrival time
        p.waiting_time = start_time - p.arrival_time;

        // Add process to Gantt chart with its start time
        gantt.push_back({p.id, start_time});

        // Run process to completion
        current_time += p.burst_time;

        // Turnaround time = finish time - arrival time
        p.turnaround_time = current_time - p.arrival_time;
    }

    // Add final ending time marker
    gantt.push_back({"END", current_time});

    calculateMetrics(processes, current_time);
    printGantt(gantt);

    return 0;
}