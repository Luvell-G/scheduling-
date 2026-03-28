// srtf.cpp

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
        std::cout << gantt[i].second << " ";
        std::cout << gantt[i].first << " ";
    }
    std::cout << "\n";
}

int main() {
    std::vector<Process> processes = {
        {"P1", 0, 8, 2, 8, 0, 0},
        {"P2", 1, 4, 1, 4, 0, 0},
        {"P3", 2, 9, 3, 9, 0, 0},
        {"P4", 3, 5, 4, 5, 0, 0}
    };

    int n = processes.size();
    int current_time = 0;
    int completed = 0;

    std::vector<std::pair<std::string, int>> gantt;
    std::string last_process = "";

    while (completed < n) {
        int shortest_index = -1;
        int shortest_remaining = INT_MAX;

        // Find the arrived process with the shortest remaining time
        for (int i = 0; i < n; i++) {
            if (processes[i].arrival_time <= current_time &&
                processes[i].remaining_time > 0) {

                if (processes[i].remaining_time < shortest_remaining) {
                    shortest_remaining = processes[i].remaining_time;
                    shortest_index = i;
                }
                // Tie-breaker: earlier arrival time
                else if (processes[i].remaining_time == shortest_remaining) {
                    if (processes[i].arrival_time < processes[shortest_index].arrival_time) {
                        shortest_index = i;
                    }
                }
            }
        }

        // No process has arrived yet
        if (shortest_index == -1) {
            current_time++;
            continue;
        }

        // Record Gantt chart only when context switch happens
        if (last_process != processes[shortest_index].id) {
            gantt.push_back({std::to_string(current_time), 0}); // placeholder not used
            gantt.pop_back();
            gantt.push_back({processes[shortest_index].id, current_time});
            last_process = processes[shortest_index].id;
        }

        // Run process for 1 unit of time
        processes[shortest_index].remaining_time--;
        current_time++;

        // If process finishes, compute metrics
        if (processes[shortest_index].remaining_time == 0) {
            completed++;

            int completion_time = current_time;
            processes[shortest_index].turnaround_time =
                completion_time - processes[shortest_index].arrival_time;

            processes[shortest_index].waiting_time =
                processes[shortest_index].turnaround_time - processes[shortest_index].burst_time;
        }
    }

    // Add final ending time marker
    gantt.push_back({"END", current_time});

    calculateMetrics(processes, current_time);
    printGantt(gantt);

    return 0;
}
