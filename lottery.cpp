// lottery.cpp

#include <iostream>
#include <vector>
#include <queue>
#include <algorithm>
#include <string>
#include <cstdlib>
#include <ctime>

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
        std::cout << gantt[i].second << " " << gantt[i].first << " ";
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

    int current_time = 0;
    int completed = 0;
    int n = processes.size();

    std::vector<std::pair<std::string, int>> gantt;
    std::string last_process = "";

    // Fixed seed so output is repeatable for testing/screenshots
    srand(42);

    while (completed < n) {
        std::vector<int> ready;
        int total_tickets = 0;

        // Build ready list and count tickets
        for (int i = 0; i < n; i++) {
            if (processes[i].arrival_time <= current_time &&
                processes[i].remaining_time > 0) {
                ready.push_back(i);

                int tickets = 10 / processes[i].priority;
                if (tickets < 1) tickets = 1;
                total_tickets += tickets;
            }
        }

        // If no process is ready yet, advance time
        if (ready.empty()) {
            current_time++;
            continue;
        }

        // Pick winning ticket
        int winning_ticket = (rand() % total_tickets) + 1;

        int chosen_index = -1;
        int ticket_sum = 0;

        for (int idx : ready) {
            int tickets = 10 / processes[idx].priority;
            if (tickets < 1) tickets = 1;

            ticket_sum += tickets;
            if (winning_ticket <= ticket_sum) {
                chosen_index = idx;
                break;
            }
        }

        // Record context switch in Gantt chart
        if (last_process != processes[chosen_index].id) {
            gantt.push_back({processes[chosen_index].id, current_time});
            last_process = processes[chosen_index].id;
        }

        // Run selected process for 1 time unit
        processes[chosen_index].remaining_time--;
        current_time++;

        // If it finishes, compute metrics
        if (processes[chosen_index].remaining_time == 0) {
            completed++;

            int completion_time = current_time;
            processes[chosen_index].turnaround_time =
                completion_time - processes[chosen_index].arrival_time;

            processes[chosen_index].waiting_time =
                processes[chosen_index].turnaround_time - processes[chosen_index].burst_time;
        }
    }

    gantt.push_back({"END", current_time});

    calculateMetrics(processes, current_time);
    printGantt(gantt);

    return 0;
}