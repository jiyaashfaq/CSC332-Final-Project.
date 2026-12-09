#include <algorithm>  // Provides min, sort, and stable_sort.
#include <cmath>      // Provides isfinite for input validation.
#include <iomanip>    // Provides setw and setprecision for formatting.
#include <iostream>   // Provides cout for output and cerr for errors.
#include <limits>     // Provides the infinity value for a double.
#include <sstream>    // Provides string streams, which this program does not use.
#include <string>     // Provides std::string, which this program does not use directly.
#include <vector>     // Provides vectors for storing jobs and indexes.
#include <fstream>    // Provides ifstream for reading input.txt.

struct Process {                  // Defines one job record.
    int pid = 0;                  // Stores the job's ID.
    double arrival = 0.0;         // Stores when the job becomes ready.
    int priority = 0;             // Stores priority, which FCFS ignores.
    double burst_time = 0.0;      // Stores the total CPU time required.
    double remaining_time = 0.0;  // Stores CPU time left. FCFS uses burst_time directly.
    double start_time = -1.0;     // Records the start time. -1 means it has yet to start.
    double completion_time = 0.0; // Records when the job finishes.
    double tat = 0.0;             // Stores completion time minus arrival time.
    bool is_completed = false;    // Becomes true when the job finishes.
};                                // Ends the structure definition.

void printResults(const std::vector<Process>& joblist, const char* title) {
    // void means there is no return value. const& reads the list without copying it.
    // title points to the text used as the heading.
    std::cout << "\n===== " << title << " =====\n"  // Print the name and a newline.
        << std::left << std::setw(8) << "PID"      // Left-align output. Give PID a minimum width of 8 characters.
        << std::setw(12) << "Start"                // Give Start a minimum width of 12 characters.
        << std::setw(18) << "Completion Time"      // Give Completion Time a minimum width of 18 characters.
        << "Turnaround Time\n";                   // Print the final heading and end the line.

    double total_tat = 0.0;                       // Start the turnaround time total at zero.
    for (const Process& job : joblist) {          // Read each job directly from the vector.
        std::cout << std::setw(8) << job.pid      // Print this job's PID.
            << std::setw(12) << job.start_time    // Print its start time.
            << std::setw(18) << job.completion_time // Print its completion time.
            << job.tat << '\n';                   // Print its turnaround time and end the row.
        total_tat += job.tat;                     // Add this job's turnaround time to the total.
    }                                            // End the output loop.

    std::cout << "Average turnaround time: "      // Print the label.
        << total_tat / joblist.size() << '\n';    // Divide the total by the number of jobs and print it.
}                                                // End printResults().

// This helper returns the earliest arrival among unfinished jobs.
// The current program defines this helper without calling it.
double nextArrival(const std::vector<Process>& joblist) { // Read the list by reference and return a double.
    double arrival = std::numeric_limits<double>::infinity(); // Begin with a value larger than any finite arrival.
    for (const Process& job : joblist) {          // Check each job.
        if (!job.is_completed) {                  // The ! means logical negation. Only consider unfinished jobs.
            arrival = std::min(arrival, job.arrival); // Keep the smaller of the two arrival times.
        }                                        // End the unfinished-job check.
    }                                            // End the scan.
    return arrival;                              // Return the earliest time, or infinity if all jobs finished.
}                                                // End nextArrival().

void fcfs(const std::vector<Process>& jobs,       // Receive the original jobs by read-only reference.
    const std::vector<int>& arrival_order) { // Receive indexes sorted by arrival time.
    std::vector<Process> joblist;                 // Create an empty working vector.
    for (int index : arrival_order) {             // Visit each index in arrival order.
        joblist.push_back(jobs[index]);           // Copy the indexed job to the end of the working vector.
    }                                            // End the copy loop.
    const int numjobs = static_cast<int>(joblist.size()); // Convert the vector's size to int.

    int jobs_completed = 0;                      // Start with zero finished jobs.
    double systemtime = 0.0;                     // Start the simulated CPU clock at zero.
    double total_switching_time = 0.0;  // Track switch time for CPU efficiency.

    while (jobs_completed < numjobs) {  // I repeat until every job finishes.
        bool ran_job = false;          // At the start of this pass, no job has run yet.
        for (int i = 0; i < numjobs; i++) {  // I check jobs in arrival order.
            // A job can run once it has arrived and is still unfinished.
            if (joblist[i].arrival <= systemtime && !joblist[i].is_completed) {
                if (jobs_completed > 0) {          // I add a switch before each job after the first.
                    systemtime += 2.0;             // I advance the clock by two units. If P1 finishes at 80, P2 starts at 82.
                    total_switching_time += 2.0;   // I add those two units to the total time spent switching.
                }                                  // The switch is accounted for.
                joblist[i].start_time = systemtime;      // I record the clock time when this job starts.
                systemtime += joblist[i].burst_time;     // FCFS runs the job to completion, so I add its full CPU burst.
                joblist[i].completion_time = systemtime; // I record the updated clock time as the job's finish time.
                joblist[i].tat =                         // I save the job's turnaround time.
                joblist[i].completion_time - joblist[i].arrival; // I subtract arrival time from finish tim
                joblist[i].is_completed = true;  // This specific job is done, so future passes skip it.
                jobs_completed++;                // I add one to the number of jobs that have finished.
                ran_job = true;                  // At least one job ran on this pass, so I skip the idle advance.
            }                                    // I finish processing this job.
        }                                        // I finish checking the list for this pass.
        if (!ran_job) {          // If no job ran during this entire pass, the CPU was idle.
            systemtime += 1.0;  // I advance one time unit, then check again for arrivals.
        }                        // I finish the idle check.
    }         



    std::sort(joblist.begin(), joblist.end(),      // Sort the finished jobs for display.
        [](const Process& a, const Process& b) {  // Compare two jobs by reference. [] captures no outside variables.
            return a.pid < b.pid;                 // Place the smaller PID first.
        });                                      // Close the comparison function and the sort call.
    printResults(joblist, "First Come, First Served"); // Display the table and average.
}                                                // End fcfs().

int main() {                                     // Program execution starts here.
    std::ifstream input("input.txt");             // Open the file in the program's working directory.
    if (!input) {                                // Check whether opening the file failed.
        std::cerr << "Could not open input.txt.\n"; // Print the error and start a new line.
        return 1;                                // Exit with an error status.
    }                                            // End the file check.
       int numjobs;                                 // Declare a variable for the job count.
    if (!(input >> numjobs) || numjobs <= 0) {     // Read the count and reject a failed read or nonpositive count.
        std::cerr << "Enter a positive process count in input.txt.\n"; // Tell the user what the file needs.
        return 1;                                // Exit with an error status.
    }                                            // End the job-count check.
    std::vector<Process> joblist(numjobs);         // Create numjobs process records.
    std::vector<int> arrival_order(numjobs);       // Create one index slot per job.

    for (int i = 0; i < numjobs; ++i) {            // Read each record, starting at index zero.
        Process& job = joblist[i];                // Make job a reference so changes update the vector entry.
        arrival_order[i] = i;                     // Record the job's position in the original list.

        if (!(input >> job.pid >> job.arrival >> job.burst_time) || // Reject a failed read of any of the three values.
            !std::isfinite(job.arrival) || !std::isfinite(job.burst_time) || // Reject infinity or NaN.
            job.arrival < 0.0 || job.burst_time <= 0.0) { // Allow arrival at zero and require a positive burst.
            std::cerr << "Invalid process data on line " << i + 2 << ".\n"; // With one job per line, job zero is on line two.
            return 1;                            // Exit when any validation check fails.
        }                                        // End the validation block.

        job.remaining_time = job.burst_time;      // The job initially needs its full CPU burst.
    }                                            // End the input loop.

    std::stable_sort(arrival_order.begin(), arrival_order.end(), // Sort the indexes and preserve file order for ties.
        [&joblist](int a, int b) {                // Read joblist by reference. a and b are the indexes being compared.
            return joblist[a].arrival < joblist[b].arrival; // Place the index of the earlier arrival first.
        });                                      // Close the comparison function and the sort call.

    std::cout << std::fixed << std::setprecision(2); // Show two digits after the decimal point.
    fcfs(joblist, arrival_order);                    // Schedule the jobs using their sorted indexes.
}                                                   // Reaching the end of main returns 0 for success.
