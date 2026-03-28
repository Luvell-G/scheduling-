// sjf.cpp

#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <string>
#include <climits>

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

    double cpu_util = (double)total_time / total_time * 100; // 100% here, no idle time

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

    std::vector<std::pair<std::string, int>> gantt;
    int current_time = 0;
    int completed = 0;
    int n = processes.size();

    std::vector<bool> done(n, false);

    while (completed < n) {
        int shortest_index = -1;
        int shortest_burst = INT_MAX;

        // Find the shortest job among arrived and unfinished processes
        for (int i = 0; i < n; i++) {
            if (!done[i] && processes[i].arrival_time <= current_time) {
                if (processes[i].burst_time < shortest_burst) {
                    shortest_burst = processes[i].burst_time;
                    shortest_index = i;
                }
                // Tie-breaker: earlier arrival time
                else if (processes[i].burst_time == shortest_burst) {
                    if (processes[i].arrival_time < processes[shortest_index].arrival_time) {
                        shortest_index = i;
                    }
                }
            }
        }

        // If no process has arrived yet, move time forward
        if (shortest_index == -1) {
            current_time++;
            continue;
        }

        int start_time = current_time;

        processes[shortest_index].waiting_time =
            start_time - processes[shortest_index].arrival_time;

        gantt.push_back({processes[shortest_index].id, start_time});

        // Run selected process to completion
        current_time += processes[shortest_index].burst_time;

        processes[shortest_index].turnaround_time =
            current_time - processes[shortest_index].arrival_time;

        done[shortest_index] = true;
        completed++;
    }

    gantt.push_back({"END", current_time});

    calculateMetrics(processes, current_time);
    printGantt(gantt);

    return 0;
}
