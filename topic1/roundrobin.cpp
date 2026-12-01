#include <fstream>
#include <iostream>
#include <iomanip>
using namespace std;

const int switchTime = 2;

struct process {
    int pid;
    int arrival;
    int burstT;
    int remainT;
    int startT;
    int completeT;
    int tat;
    bool isComplete;
};

void reset(process jobs[], process input[], int numJobs) {
    for (int i = 0; i < numJobs; i++) {
        jobs[i] = input[i];
        jobs[i].remainT = jobs[i].burstT;
        jobs[i].startT = -1;
        jobs[i].completeT = 0;
        jobs[i].tat = 0;
        jobs[i].isComplete = false;
    }
}

void finish(process& job, int systemT) {
    job.remainT = 0;
    job.completeT = systemT;
    job.tat = job.completeT - job.arrival;
    job.isComplete = true;
}

void sortJobs(process jobs[], int numJobs, bool byArrival) {
    for (int i = 0; i < numJobs - 1; i++) {
        for (int j = 0; j < numJobs - 1 - i; j++) {
            bool swap;
            if (byArrival)
                swap = jobs[j].arrival > jobs[j + 1].arrival;
            else
                swap = jobs[j].pid > jobs[j + 1].pid;
            if (swap) {
                process temp = jobs[j];
                jobs[j] = jobs[j + 1];
                jobs[j + 1] = temp;
            }
        }
    }
}

void printResults(process jobs[], int numJobs, int quantum, int totalSwitchT) {
    int totalTime = 0;
    int busyTime = 0;
    double totalWait = 0;
    for (int i = 0; i < numJobs; i++) {
        if (jobs[i].completeT > totalTime)
            totalTime = jobs[i].completeT;
        busyTime += jobs[i].burstT;
        totalWait += jobs[i].tat - jobs[i].burstT;
    }

    cout << "Round Robin (RR) - Quantum = " << quantum << ":\n";
    cout << fixed << setprecision(2);
    cout << "  Total Time: " << totalTime << " time units\n";
    cout << "  Average Waiting Time: " << totalWait / numJobs << " time units\n";
    cout << "  CPU Efficiency: " << 100.0 * busyTime / (busyTime + totalSwitchT) << "%\n";
    for (int i = 0; i < numJobs; i++) {
        cout << "  Process " << jobs[i].pid << ":\n";
        cout << "    Service time = " << jobs[i].burstT << "\n";
        cout << "    Turnaround time = " << jobs[i].tat << "\n";
    }
    cout << "\n";
}

void roundRobin(process input[], process jobs[], int numJobs, int quantum, int& totalSwitchT) {
    reset(jobs, input, numJobs);
    int systemT = 0;
    int completed = 0;
    int lastPid = -1;
    totalSwitchT = 0;

    sortJobs(jobs, numJobs, true);

    while (completed < numJobs) {
        bool ranAJob = false;

        for (int i = 0; i < numJobs; i++) {
            if (jobs[i].arrival <= systemT && !jobs[i].isComplete) {
                ranAJob = true;
                if (lastPid != -1 && lastPid != jobs[i].pid) {
                    systemT += switchTime;
                    totalSwitchT += switchTime;
                }
                lastPid = jobs[i].pid;

                if (jobs[i].startT == -1)
                    jobs[i].startT = systemT;

                if (quantum >= jobs[i].remainT) {
                    systemT += jobs[i].remainT;
                    finish(jobs[i], systemT);
                    completed++;
                } else {
                    systemT += quantum;
                    jobs[i].remainT -= quantum;
                }
            }
        }
        if (!ranAJob)
            systemT++;
    }
    sortJobs(jobs, numJobs, false);
}

int main() {
    const int MAX_JOBS = 100;
    process input[MAX_JOBS];
    process jobs[MAX_JOBS];
    int numJobs;

    ifstream file("input.txt");
    if (!file) {
        file.clear();
        file.open("../input.txt");
    }
    if (!file) {
        cerr << "Could not open input.txt.\n";
        return 1;
    }
    if (!(file >> numJobs) || numJobs <= 0 || numJobs > MAX_JOBS) {
        cerr << "The process count must be from 1 to " << MAX_JOBS << ".\n";
        return 1;
    }
    for (int i = 0; i < numJobs; i++) {
        if (!(file >> input[i].pid >> input[i].arrival >> input[i].burstT) ||
            input[i].arrival < 0 || input[i].burstT <= 0) {
            cerr << "Invalid process data on line " << i + 2 << ".\n";
            return 1;
        }
    }

    int quantums[3] = { 10, 50, 100 };
    for (int i = 0; i < 3; i++) {
        int totalSwitchT = 0;
        roundRobin(input, jobs, numJobs, quantums[i], totalSwitchT);
        printResults(jobs, numJobs, quantums[i], totalSwitchT);
    }
    return 0;
}
