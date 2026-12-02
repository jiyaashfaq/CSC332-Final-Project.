#include <fstream>
#include <iostream>
#include <iomanip>
#include <queue>
#include <vector>
using namespace std;

const int switchTime = 2;

enum state { NEW, READY, RUNNING, TERMINATED };
enum EventType { ARRIVAL, TIMER_INTERRUPT, COMPLETION };

struct process {
    int pid;
    int arrival;
    int burstT;
    int remainT;
    int completeT;
    state state;
};

struct event {
    int time;
    EventType type;
    int job;
    int seq;
};

struct laterEvent {
    bool operator()(const event& a, const event& b) const {
        if (a.time != b.time) return a.time > b.time;
        if (a.type != b.type) return a.type > b.type;
        return a.seq > b.seq;
    }
};

void reset(process jobs[], process input[], int numJobs) {
    for (int i = 0; i < numJobs; i++) {
        jobs[i] = input[i];
        jobs[i].remainT = jobs[i].burstT;
        jobs[i].state = NEW;
    }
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
        int tat = jobs[i].completeT - jobs[i].arrival;
        totalWait += tat - jobs[i].burstT;
    }

    cout << "Round Robin (RR) - Quantum = " << quantum << ":\n";
    cout << fixed << setprecision(2);
    cout << "  Total Time: " << totalTime << " time units\n";
    cout << "  Average Waiting Time: " << totalWait / numJobs << " time units\n";
    cout << "  CPU Efficiency: " << 100.0 * busyTime / (busyTime + totalSwitchT) << "%\n";
    for (int i = 0; i < numJobs; i++) {
        cout << "  Process " << jobs[i].pid << ":\n";
        cout << "    Service time = " << jobs[i].burstT << "\n";
        cout << "    Turnaround time = " << jobs[i].completeT - jobs[i].arrival << "\n";
    }
    cout << "\n";
}

void roundRobin(process input[], process jobs[], int numJobs, int quantum, int& totalSwitchT) {
    reset(jobs, input, numJobs);
    sortJobs(jobs, numJobs, true);
    totalSwitchT = 0;

    priority_queue<event, vector<event>, laterEvent> eventQ;
    queue<int> readyQ;
    int systemT = 0;
    int seq = 0;
    int running = -1;
    int lastJob = -1;

    auto runJob = [&](int j, int startT) {
        jobs[j].state = RUNNING;
        running = j;
        lastJob = j;
        if (jobs[j].remainT > quantum)
            eventQ.push({ startT + quantum, TIMER_INTERRUPT, j, seq++ });
        else
            eventQ.push({ startT + jobs[j].remainT, COMPLETION, j, seq++ });
    };

    for (int i = 0; i < numJobs; i++)
        eventQ.push({ jobs[i].arrival, ARRIVAL, i, seq++ });

    runJob(0, jobs[0].arrival);

    while (!eventQ.empty()) {
        event e = eventQ.top();
        eventQ.pop();
        systemT = e.time;
        process& p = jobs[e.job];

        switch (e.type) {
        case ARRIVAL:
            if (p.state == NEW) {
                p.state = READY;
                readyQ.push(e.job);
            }
            break;
        case TIMER_INTERRUPT:
            p.remainT -= quantum;
            p.state = READY;
            readyQ.push(e.job);
            running = -1;
            break;
        case COMPLETION:
            p.state = TERMINATED;
            p.completeT = systemT;
            running = -1;
            break;
        }

        bool moreEventsNow = !eventQ.empty() && eventQ.top().time == systemT;
        if (!moreEventsNow && running == -1 && !readyQ.empty()) {
            int j = readyQ.front();
            readyQ.pop();

            int startT = systemT;
            if (lastJob != j) {
                startT += switchTime;
                totalSwitchT += switchTime;
            }
            runJob(j, startT);
        }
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
        int totalSwitchT;
        roundRobin(input, jobs, numJobs, quantums[i], totalSwitchT);
        printResults(jobs, numJobs, quantums[i], totalSwitchT);
    }
    return 0;
}
