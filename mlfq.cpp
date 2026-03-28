// mlfq.cpp

#include <iostream>
#include <vector>
#include <queue>
#include <string>
#include <algorithm>

struct Process {
    std::string id;
    int arrival_time;
    int burst_time;
    int priority;      // not used for queue placement in this exercise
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

    const int q0_quantum = 2;
    const int q1_quantum = 4;

    int current_time = 0;
    int completed = 0;
    int n = processes.size();

    std::queue<int> q0, q1, q2;
    std::vector<bool> in_queue(n, false);
    std::vector<bool> finished(n, false);

    std::vector<std::pair<std::string, int>> gantt;

    auto add_arrivals = [&](int time) {
        for (int i = 0; i < n; i++) {
            if (!finished[i] &&
                !in_queue[i] &&
                processes[i].arrival_time <= time &&
                processes[i].remaining_time > 0) {
                q0.push(i);              // all new jobs start at top queue
                in_queue[i] = true;
            }
        }
    };

    add_arrivals(current_time);

    while (completed < n) {
        add_arrivals(current_time);

        if (!q0.empty()) {
            int idx = q0.front();
            q0.pop();
            in_queue[idx] = false;

            gantt.push_back({processes[idx].id, current_time});

            int run_time = std::min(q0_quantum, processes[idx].remaining_time);
            current_time += run_time;
            processes[idx].remaining_time -= run_time;

            add_arrivals(current_time);

            if (processes[idx].remaining_time == 0) {
                finished[idx] = true;
                completed++;
                int completion_time = current_time;
                processes[idx].turnaround_time =
                    completion_time - processes[idx].arrival_time;
                processes[idx].waiting_time =
                    processes[idx].turnaround_time - processes[idx].burst_time;
            } else {
                q1.push(idx);   // used full q0 quantum -> demote to q1
                in_queue[idx] = true;
            }
        }
        else if (!q1.empty()) {
            int idx = q1.front();
            q1.pop();
            in_queue[idx] = false;

            gantt.push_back({processes[idx].id, current_time});

            int run_time = std::min(q1_quantum, processes[idx].remaining_time);
            current_time += run_time;
            processes[idx].remaining_time -= run_time;

            add_arrivals(current_time);

            if (processes[idx].remaining_time == 0) {
                finished[idx] = true;
                completed++;
                int completion_time = current_time;
                processes[idx].turnaround_time =
                    completion_time - processes[idx].arrival_time;
                processes[idx].waiting_time =
                    processes[idx].turnaround_time - processes[idx].burst_time;
            } else {
                q2.push(idx);   // used full q1 quantum -> demote to q2
                in_queue[idx] = true;
            }
        }
        else if (!q2.empty()) {
            int idx = q2.front();
            q2.pop();
            in_queue[idx] = false;

            gantt.push_back({processes[idx].id, current_time});

            // q2 uses FCFS: run to completion
            current_time += processes[idx].remaining_time;
            processes[idx].remaining_time = 0;

            finished[idx] = true;
            completed++;

            int completion_time = current_time;
            processes[idx].turnaround_time =
                completion_time - processes[idx].arrival_time;
            processes[idx].waiting_time =
                processes[idx].turnaround_time - processes[idx].burst_time;
        }
        else {
            current_time++;
        }
    }

    gantt.push_back({"END", current_time});

    calculateMetrics(processes, current_time);
    printGantt(gantt);

    return 0;
}