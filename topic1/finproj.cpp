// Event-driven Round Robin CPU scheduling simulator (Topic 1).
//
// Build:  g++ -std=c++17 -O2 -o rr_simulator rr_simulator.cpp
// Run:    ./rr_simulator input.txt [output.txt]
//
// Input:
//   number_of_processes
//   process_number arrival_time cpu_time
//   ...
//
// Runs RR three times (quantum 10, 50, 100), one output block per run.
//
// Model
//  - Single CPU, FIFO ready queue, switch time = 2.
//  - Event queue (min-heap by time) holds future events:
//      COMPLETE     running process terminates
//      ARRIVAL      process joins the ready queue
//      SWITCH_DONE  context switch finishes; target process starts running
//      TIMER        timer interrupt; running process -> back of ready queue
//    The clock jumps to the time of the next event (next-event model).
//  - The timer interrupt is only armed when the process cannot finish within
//    its quantum; otherwise a COMPLETE event is scheduled instead.
//  - A context switch (cost 2) is charged whenever the CPU is given to a
//    different process than the one that ran last. Not charged when the same
//    process continues, nor for the very first dispatch.
//  - Tie-break at equal times: COMPLETE, ARRIVAL, SWITCH_DONE, TIMER.

#include <cstdio>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <queue>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

static const int SWITCH_TIME = 2;
static const int QUANTA[] = {10, 50, 100};

// Event types double as tie-break priority (lower = earlier).
enum EventType { COMPLETE = 0, ARRIVAL = 1, SWITCH_DONE = 2, TIMER = 3 };

struct Process {
    int pid, arrival, cpu;
};

struct Event {
    long long time;
    int type;
    long long seq;
    int pid;
    bool operator>(const Event &o) const {
        if (time != o.time) return time > o.time;
        if (type != o.type) return type > o.type;
        return seq > o.seq;
    }
};

struct Result {
    long long totalTime = 0;
    double avgWait = 0;
    double efficiency = 0;
    vector<int> order;
    map<int, int> service;
    map<int, long long> turnaround;
};

class RRSimulator {
public:
    RRSimulator(const vector<Process> &procs, int quantum)
        : procs_(procs), quantum_(quantum) {}

    Result run() {
        for (const auto &p : procs_) {
            remaining_[p.pid] = p.cpu;
            arrival_[p.pid] = p.arrival;
            push(p.arrival, ARRIVAL, p.pid);
        }

        while (!events_.empty() && finish_.size() < procs_.size()) {
            Event e = events_.top();
            events_.pop();
            clock_ = e.time;  // next-event time advance

            switch (e.type) {
            case ARRIVAL:
                ready_.push_back(e.pid);
                break;
            case SWITCH_DONE:
                switching_ = -1;
                start(e.pid, clock_);
                break;
            case TIMER:
                remaining_[e.pid] -= quantum_;
                ready_.push_back(e.pid);
                running_ = -1;
                lastPid_ = e.pid;
                break;
            case COMPLETE:
                remaining_[e.pid] = 0;
                finish_[e.pid] = clock_;
                running_ = -1;
                lastPid_ = e.pid;
                break;
            }
            dispatch(clock_);
        }

        Result r;
        long long totalExec = 0, waitSum = 0;
        for (const auto &p : procs_) {
            totalExec += p.cpu;
            long long ta = finish_[p.pid] - p.arrival;
            r.order.push_back(p.pid);
            r.service[p.pid] = p.cpu;
            r.turnaround[p.pid] = ta;
            waitSum += ta - p.cpu;
        }
        r.totalTime = clock_;
        r.avgWait = (double)waitSum / procs_.size();
        r.efficiency = 100.0 * totalExec / (totalExec + totalSwitch_);
        return r;
    }

private:
    void push(long long t, int type, int pid) {
        events_.push(Event{t, type, seq_++, pid});
    }

    void start(int pid, long long t) {
        running_ = pid;
        if (remaining_[pid] <= quantum_)
            push(t + remaining_[pid], COMPLETE, pid);
        else
            push(t + quantum_, TIMER, pid);
    }

    void dispatch(long long t) {
        if (running_ != -1 || switching_ != -1 || ready_.empty()) return;
        int pid = ready_.front();
        ready_.pop_front();
        if (lastPid_ != -1 && lastPid_ != pid) {
            switching_ = pid;
            totalSwitch_ += SWITCH_TIME;
            push(t + SWITCH_TIME, SWITCH_DONE, pid);
        } else {
            start(pid, t);
        }
    }

    const vector<Process> &procs_;
    int quantum_;
    priority_queue<Event, vector<Event>, greater<Event>> events_;
    deque<int> ready_;
    map<int, int> remaining_, arrival_;
    map<int, long long> finish_;
    int running_ = -1, switching_ = -1, lastPid_ = -1;
    long long clock_ = 0, totalSwitch_ = 0, seq_ = 0;
};

static string formatResult(const Result &r, int quantum) {
    char buf[128];
    ostringstream os;
    os << "Round Robin (RR) \xE2\x80\x94 Quantum = " << quantum << ":\n";
    os << "  Total Time: " << r.totalTime << " time units\n";
    snprintf(buf, sizeof buf, "  Average Waiting Time: %.2f time units\n", r.avgWait);
    os << buf;
    snprintf(buf, sizeof buf, "  CPU Efficiency: %.2f%%\n", r.efficiency);
    os << buf;
    for (int pid : r.order) {
        os << "  Process " << pid << ":\n";
        os << "    Service time = " << r.service.at(pid) << "\n";
        os << "    Turnaround time = " << r.turnaround.at(pid) << "\n";
    }
    return os.str();
}

int main(int argc, char **argv) {
    if (argc < 2) {
        cerr << "usage: " << argv[0] << " input.txt [output.txt]\n";
        return 1;
    }
    ifstream file(argv[1]);
    if (!file) {
        cerr << "cannot open " << argv[1] << "\n";
        return 1;
    }
    // Read the whole file. If it is HTML (e.g. the course's input page),
    // replace every <tag ...> with a space so only the numbers remain.
    string raw((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    string clean;
    bool inTag = false;
    for (char c : raw) {
        if (c == '<') { inTag = true; clean += ' '; }
        else if (c == '>') inTag = false;
        else if (!inTag) clean += c;
    }
    istringstream in(clean);
    int n;
    in >> n;
    vector<Process> procs;
    if (!in || n <= 0) {
        cerr << "Could not read the process count from " << argv[1]
             << ". Check the file contents.\n";
        return 1;
    }
    procs.resize(n);
    for (auto &p : procs) {
        if (!(in >> p.pid >> p.arrival >> p.cpu)) {
            cerr << "Input ended early: expected " << n
                 << " processes with 3 numbers each.\n";
            return 1;
        }
    }

    cout << "[v3] Read " << procs.size() << " processes from " << argv[1] << "\n\n";

    string text;
    bool first = true;
    for (int q : QUANTA) {
        RRSimulator sim(procs, q);
        if (!first) text += "\n";
        first = false;
        text += formatResult(sim.run(), q);
    }
    cout << text << "\n";
    if (argc > 2) {
        ofstream out(argv[2]);
        out << text;
    }
    return 0;
}
