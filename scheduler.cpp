// CSE323 - Operating Systems
// K M Ahsan Orab 2222630042
// Project: CPU Scheduling Algorithms
// Algorithms: FCFS, SJF (non-preemptive), SRTF (preemptive SJF),
//             Priority (non-preemptive & preemptive), Round Robin
// Convention: smaller priority number = higher priority.
//
// Build:  g++ -std=c++17 -O2 -o scheduler scheduler.cpp
// Run:    ./scheduler            (interactive)
//         ./scheduler < input.txt

#include <algorithm>
#include <climits>
#include <iomanip>
#include <iostream>
#include <queue>
#include <string>
#include <vector>
using namespace std;

struct Process {
    int id;
    int at;   // arrival time
    int bt;   // burst time
    int pr;   // priority
    int rem;  // remaining time
    int ct = 0, tat = 0, wt = 0, rt = -1;  // completion, turnaround, waiting, response
};

struct Segment { int pid; int start; int end; };  // pid = -1 means CPU idle

enum Policy { FCFS, SJF, SRTF, PRIO_NP, PRIO_P };

static void addSegment(vector<Segment>& g, int pid, int s, int e) {
    if (!g.empty() && g.back().pid == pid && g.back().end == s) g.back().end = e;
    else g.push_back({pid, s, e});
}

// Tick-based simulator for FCFS, SJF, SRTF and Priority (both modes)
vector<Segment> simulate(vector<Process>& p, Policy pol) {
    int n = p.size(), time = 0, done = 0, cur = -1;
    bool preemptive = (pol == SRTF || pol == PRIO_P);
    vector<Segment> gantt;

    auto better = [&](int a, int b) {  // is process a better than b?
        if (b == -1) return true;
        long ka, kb;
        if (pol == FCFS)                        { ka = p[a].at;  kb = p[b].at; }
        else if (pol == SJF || pol == SRTF)     { ka = p[a].rem; kb = p[b].rem; }
        else                                    { ka = p[a].pr;  kb = p[b].pr; }
        if (ka != kb) return ka < kb;
        if (p[a].at != p[b].at) return p[a].at < p[b].at;
        return p[a].id < p[b].id;
    };

    while (done < n) {
        if (cur == -1 || preemptive) {
            int best = (cur == -1) ? -1 : cur;
            for (int i = 0; i < n; i++)
                if (p[i].at <= time && p[i].rem > 0 && better(i, best)) best = i;
            cur = best;
        }
        if (cur == -1) {               // CPU idle
            addSegment(gantt, -1, time, time + 1);
            time++;
            continue;
        }
        if (p[cur].rt == -1) p[cur].rt = time - p[cur].at;
        addSegment(gantt, p[cur].id, time, time + 1);
        p[cur].rem--;
        time++;
        if (p[cur].rem == 0) {
            p[cur].ct = time;
            done++;
            cur = -1;
        }
    }
    return gantt;
}

vector<Segment> roundRobin(vector<Process>& p, int quantum) {
    int n = p.size(), time = 0, done = 0, next = 0;
    vector<int> order(n);
    for (int i = 0; i < n; i++) order[i] = i;
    sort(order.begin(), order.end(), [&](int a, int b) {
        return p[a].at != p[b].at ? p[a].at < p[b].at : p[a].id < p[b].id;
    });

    queue<int> rq;
    vector<Segment> gantt;

    while (done < n) {
        while (next < n && p[order[next]].at <= time) rq.push(order[next++]);
        if (rq.empty()) {              // idle until next arrival
            int t = p[order[next]].at;
            addSegment(gantt, -1, time, t);
            time = t;
            continue;
        }
        int i = rq.front(); rq.pop();
        if (p[i].rt == -1) p[i].rt = time - p[i].at;
        int run = min(quantum, p[i].rem);
        addSegment(gantt, p[i].id, time, time + run);
        time += run;
        p[i].rem -= run;
        while (next < n && p[order[next]].at <= time) rq.push(order[next++]);  // arrivals first
        if (p[i].rem > 0) rq.push(i);
        else { p[i].ct = time; done++; }
    }
    return gantt;
}

void report(const string& name, vector<Process>& p, const vector<Segment>& g) {
    double sw = 0, st = 0, sr = 0;
    int n = p.size(), busy = 0, total = g.empty() ? 0 : g.back().end;
    for (auto& x : p) {
        x.tat = x.ct - x.at;
        x.wt = x.tat - x.bt;
        sw += x.wt; st += x.tat; sr += x.rt;
    }
    for (auto& s : g) if (s.pid != -1) busy += s.end - s.start;

    cout << "\n===== " << name << " =====\nGantt chart:\n|";
    for (auto& s : g) {
        if (s.pid == -1) cout << " idle |";
        else cout << " P" << s.pid << " |";
    }
    cout << "\n";
    if (!g.empty()) cout << g[0].start;
    for (auto& s : g) {
        string cell = (s.pid == -1) ? " idle |" : " P" + to_string(s.pid) + " |";
        cout << setw(cell.size()) << s.end;
    }
    cout << "\n\n";

    cout << left << setw(6) << "PID" << setw(6) << "AT" << setw(6) << "BT" << setw(6) << "PR"
         << setw(6) << "CT" << setw(6) << "TAT" << setw(6) << "WT" << setw(6) << "RT" << "\n";
    vector<Process> sorted = p;
    sort(sorted.begin(), sorted.end(), [](auto& a, auto& b) { return a.id < b.id; });
    for (auto& x : sorted)
        cout << left << setw(6) << x.id << setw(6) << x.at << setw(6) << x.bt << setw(6) << x.pr
             << setw(6) << x.ct << setw(6) << x.tat << setw(6) << x.wt << setw(6) << x.rt << "\n";

    cout << fixed << setprecision(2)
         << "\nAverage waiting time    : " << sw / n
         << "\nAverage turnaround time : " << st / n
         << "\nAverage response time   : " << sr / n
         << "\nCPU utilization         : " << (total ? 100.0 * busy / total : 0) << "%"
         << "\nThroughput              : " << (total ? (double)n / total : 0) << " processes/unit\n";
}

int main() {
    int n;
    cout << "Number of processes: ";
    if (!(cin >> n) || n <= 0) return 1;
    vector<Process> orig(n);
    cout << "Enter for each process: arrival_time burst_time priority\n";
    for (int i = 0; i < n; i++) {
        orig[i].id = i + 1;
        cout << "P" << orig[i].id << ": ";
        cin >> orig[i].at >> orig[i].bt >> orig[i].pr;
        orig[i].rem = orig[i].bt;
    }

    while (true) {
        cout << "\n--- CPU Scheduling Simulator ---\n"
                "1. FCFS\n2. SJF (non-preemptive)\n3. SRTF (preemptive SJF)\n"
                "4. Priority (non-preemptive)\n5. Priority (preemptive)\n"
                "6. Round Robin\n7. Run ALL and compare\n0. Exit\nChoice: ";
        int c;
        if (!(cin >> c) || c == 0) break;

        struct Run { string name; Policy pol; };
        vector<Run> runs;
        int quantum = 0;
        if (c >= 1 && c <= 5) {
            static const char* names[] = {"FCFS", "SJF (Non-preemptive)", "SRTF (Preemptive SJF)",
                                          "Priority (Non-preemptive)", "Priority (Preemptive)"};
            runs.push_back({names[c - 1], (Policy)(c - 1)});
        } else if (c == 6 || c == 7) {
            cout << "Time quantum: ";
            cin >> quantum;
            if (quantum <= 0) { cout << "Quantum must be positive.\n"; continue; }
            if (c == 7)
                runs = {{"FCFS", FCFS}, {"SJF (Non-preemptive)", SJF}, {"SRTF (Preemptive SJF)", SRTF},
                        {"Priority (Non-preemptive)", PRIO_NP}, {"Priority (Preemptive)", PRIO_P}};
        } else { cout << "Invalid choice.\n"; continue; }

        for (auto& r : runs) {
            vector<Process> p = orig;
            auto g = simulate(p, r.pol);
            report(r.name, p, g);
        }
        if (c == 6 || c == 7) {
            vector<Process> p = orig;
            auto g = roundRobin(p, quantum);
            report("Round Robin (q=" + to_string(quantum) + ")", p, g);
        }
    }
    return 0;
}
