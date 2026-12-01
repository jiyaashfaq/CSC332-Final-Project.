// CSC 332 Final Project - Topic 1: CPU Scheduling
// Shortest Remaining Time Next (SRTN) - preemptive
// Wakeem Widdi
//
// Reads the processes from input.txt (or a file given on the command line)
// and simulates SRTN with an event queue. Switch time is 2.

#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>
using namespace std;

const int SWITCH_TIME = 2;

// event types
const int ARRIVAL = 0;
const int SWITCH_DONE = 1;
const int FINISH = 2;

struct Process {
    int pid;
    int arrival;
    int cpuTime;
    int remaining;
    int finishTime;
};

struct Event {
    int time;
    int type;
    int p;   // index of the process in the processes vector
};

vector<Process> processes;
vector<Event> events;     // future events, kept sorted by time
vector<int> readyQueue;

int clockTime = 0;
int running = -1;       // process using the cpu, -1 if none
int switchingTo = -1;   // process we are switching to, -1 if not switching
int lastRan = -1;       // last process that used the cpu
int numSwitches = 0;

bool readInput(string fileName) {
    ifstream file(fileName);
    if (!file) {
        cout << "Could not open " << fileName << endl;
        return false;
    }

    int n;
    file >> n;
    if (!file || n <= 0) {
        cout << "First line of " << fileName << " should be the number of processes" << endl;
        return false;
    }

    for (int i = 0; i < n; i++) {
        Process p;
        file >> p.pid >> p.arrival >> p.cpuTime;
        if (!file) {
            cout << "Error reading process " << i + 1 << " from " << fileName << endl;
            return false;
        }
        p.remaining = p.cpuTime;
        p.finishTime = 0;
        processes.push_back(p);
    }
    return true;
}

// put the event in the queue so it stays sorted by time
void addEvent(int time, int type, int p) {
    Event e = {time, type, p};
    int i = 0;
    while (i < (int)events.size() && events[i].time <= time)
        i++;
    events.insert(events.begin() + i, e);
}

// when a process gets preempted its finish event isn't valid anymore
void removeFinishEvent(int p) {
    for (int i = 0; i < (int)events.size(); i++) {
        if (events[i].type == FINISH && events[i].p == p) {
            events.erase(events.begin() + i);
            return;
        }
    }
}

// returns the spot in the ready queue of the process with the least time left
// if there's a tie the one listed first in the input wins (earlier arrival)
int shortestReady() {
    int best = -1;
    for (int i = 0; i < (int)readyQueue.size(); i++) {
        int p = readyQueue[i];
        if (best == -1 || processes[p].remaining < processes[readyQueue[best]].remaining)
            best = i;
        else if (processes[p].remaining == processes[readyQueue[best]].remaining && p < readyQueue[best])
            best = i;
    }
    return best;
}

// give the cpu to process p. if a different process used the cpu
// last time we need a context switch first
void startProcess(int p) {
    if (lastRan != -1 && lastRan != p) {
        switchingTo = p;
        numSwitches++;
        addEvent(clockTime + SWITCH_TIME, SWITCH_DONE, p);
    } else {
        running = p;
        addEvent(clockTime + processes[p].remaining, FINISH, p);
    }
}

// decide what the cpu should do now
void schedule() {
    if (switchingTo != -1 || readyQueue.empty())
        return;   // a switch can't be stopped halfway

    int best = shortestReady();
    int p = readyQueue[best];

    if (running != -1) {
        // only preempt if the waiting process needs strictly less time
        if (processes[p].remaining >= processes[running].remaining)
            return;

        removeFinishEvent(running);
        readyQueue.push_back(running);
        lastRan = running;
        running = -1;
    }

    readyQueue.erase(readyQueue.begin() + best);
    startProcess(p);
}

void runSRTN() {
    for (int i = 0; i < (int)processes.size(); i++)
        addEvent(processes[i].arrival, ARRIVAL, i);

    int done = 0;
    while (done < (int)processes.size() && !events.empty()) {
        Event e = events[0];
        events.erase(events.begin());

        // jump the clock to this event and take off the time the running process used
        if (running != -1)
            processes[running].remaining -= e.time - clockTime;
        clockTime = e.time;

        if (e.type == ARRIVAL) {
            readyQueue.push_back(e.p);
        } else if (e.type == SWITCH_DONE) {
            switchingTo = -1;
            running = e.p;
            addEvent(clockTime + processes[e.p].remaining, FINISH, e.p);
        } else if (e.type == FINISH) {
            processes[e.p].finishTime = clockTime;
            lastRan = e.p;
            running = -1;
            done++;
        }

        // handle every event at this time before deciding who runs
        if (!events.empty() && events[0].time == clockTime)
            continue;

        schedule();
    }
}

void printResults() {
    int n = processes.size();
    int totalCpu = 0;
    int totalWait = 0;

    for (int i = 0; i < n; i++) {
        int turnaround = processes[i].finishTime - processes[i].arrival;
        totalCpu += processes[i].cpuTime;
        totalWait += turnaround - processes[i].cpuTime;
    }

    double avgWait = (double)totalWait / n;
    double efficiency = 100.0 * totalCpu / (totalCpu + numSwitches * SWITCH_TIME);

    cout << fixed << setprecision(2);
    cout << "Shortest Remaining Time Next (SRTN) (preemptive):" << endl;
    cout << "  Total Time: " << clockTime << " time units" << endl;
    cout << "  Average Waiting Time: " << avgWait << " time units" << endl;
    cout << "  CPU Efficiency: " << efficiency << "%" << endl;

    for (int i = 0; i < n; i++) {
        cout << "  Process " << processes[i].pid << ":" << endl;
        cout << "    Service time = " << processes[i].cpuTime << endl;
        cout << "    Turnaround time = " << processes[i].finishTime - processes[i].arrival << endl;
    }
}

int main(int argc, char* argv[]) {
    string fileName = "input.txt";
    if (argc > 1)
        fileName = argv[1];

    if (!readInput(fileName))
        return 1;

    runSRTN();
    printResults();
    return 0;
}
