#include <iostream>
#include <fstream>
#include <vector>
#include <queue>
#include <string>
using namespace std;

struct PCB
{
    string pid;
    int AT;
    int P;
    vector<string> Btype;
    vector<int> Btime;
    int cur_B;
    int RT;
    int ST;
    int CT;
    int WT;
    int TAT;
    bool started;
    int cpuC;
    int ioDev;
};

struct CPU
{
    PCB* proc;
    int Rt;
    bool occ;
};

struct IO
{
    PCB* proc;
    int Rt;
    bool occ;
};

struct cmp
{
    bool operator()(PCB* a, PCB* b)
    {
        return a->RT > b->RT;
    }
};

struct cmpP
{
    bool operator()(PCB* a, PCB* b)
    {
        return a->P > b->P;
    }
};

class CPU_S
{
private:
    vector<PCB> proc;
    vector<CPU> cpu_C;
    vector<IO> io_Dev;
    vector< queue<PCB*> > RQ;
    vector< queue<PCB*> > IOQ;
    int cur_T;
    int T_CPUC;
    int T_IODEV;
    ofstream logs;
    int context_S;
    vector<int> cpu_B_time;
    int TQ = 4;
    int algo_choice;

    void parseBurst(PCB& proc, string seq)
    {
        string type = "";
        string num = "";
        for (int i = 0; i < seq.length(); i++)
        {
            char c = seq[i];
            if (c == ' ')
            {
                if (type != "" && num != "")
                {
                    proc.Btype.push_back(type);
                    proc.Btime.push_back(stoi(num));
                }
                type = "";
                num = "";
            }
            else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))
            {
                type += c;
            }
            else if (c >= '0' && c <= '9')
            {
                num += c;
            }
        }
        if (type != "" && num != "")
        {
            proc.Btype.push_back(type);
            proc.Btime.push_back(stoi(num));
        }
    }

    int FreeCPU()
    {
        for (int i = 0; i < T_CPUC; i++)
        {
            if (!cpu_C[i].occ)
            {
                return i;
            }
        }
        return -1;
    }

    int FreeIO()
    {
        for (int i = 0; i < T_IODEV; i++)
        {
            if (!io_Dev[i].occ)
            {
                return i;
            }
        }
        return -1;
    }

    void updateWT()
    {
        for (int i = 0; i < T_CPUC; i++)
        {
            queue<PCB*> tempQ = RQ[i];
            while (!tempQ.empty())
            {
                PCB* proc = tempQ.front();
                tempQ.pop();
                if (proc->CT == -1)
                {
                    proc->WT++;
                }
            }
        }
    }

    void markProc_comp(PCB* proc)
    {
        proc->CT = cur_T;
        proc->TAT = proc->CT - proc->AT;
        logs << "[" << cur_T << "] " << proc->pid << " completed execution" << endl;
    }

    void assignResources()
    {
        bool assigned;
        do
        {
            assigned = false;
            for (int i = 0; i < T_CPUC; i++)
            {
                if (algo_choice == 1)
                {
                    if (!cpu_C[i].occ && !RQ[i].empty())
                    {
                        PCB* next_proc = RQ[i].front();
                        RQ[i].pop();
                        cpu_C[i].proc = next_proc;
                        cpu_C[i].occ = true;
                        cpu_C[i].Rt = next_proc->RT;
                        if (!next_proc->started)
                        {
                            next_proc->started = true;
                            next_proc->ST = cur_T;
                        }
                        next_proc->cpuC = i;
                        context_S++;
                        logs << "[" << cur_T << "] CPU" << i << " <- " << next_proc->pid << " (CPU BURST " << next_proc->RT << ")" << endl;
                        assigned = true;
                    }
                }
                else if (algo_choice == 2)
                {
                    priority_queue<PCB*, vector<PCB*>, cmp> pq;
                    if (!RQ[i].empty())
                    {
                        while (!RQ[i].empty())
                        {
                            pq.push(RQ[i].front());
                            RQ[i].pop();
                        }
                        if (!pq.empty())
                        {
                            PCB* best = pq.top();
                            pq.pop();
                            while (!pq.empty())
                            {
                                RQ[i].push(pq.top());
                                pq.pop();
                            }
                            if (cpu_C[i].occ)
                            {
                                if (cpu_C[i].proc->RT > best->RT)
                                {
                                    RQ[i].push(cpu_C[i].proc);
                                    cpu_C[i].proc = best;
                                    cpu_C[i].Rt = best->RT;
                                    best->cpuC = i;
                                    if (!best->started)
                                    {
                                        best->started = true;
                                        best->ST = cur_T;
                                    }
                                    context_S++;
                                    logs << "[" << cur_T << "] CPU" << i << " <- " << best->pid << " (remaining " << best->RT << ")" << endl;
                                    assigned = true;
                                }
                                else
                                {
                                    RQ[i].push(best);
                                }
                            }
                            else
                            {
                                cpu_C[i].proc = best;
                                cpu_C[i].occ = true;
                                cpu_C[i].Rt = best->RT;
                                best->cpuC = i;
                                if (!best->started)
                                {
                                    best->started = true;
                                    best->ST = cur_T;
                                }
                                context_S++;
                                logs << "[" << cur_T << "] CPU" << i << " <- " << best->pid << " (remaining " << best->RT << ")" << endl;
                                assigned = true;
                            }
                        }
                    }
                }
                else if (algo_choice == 3)
                {
                    priority_queue<PCB*, vector<PCB*>, cmpP> pq;
                    if (!RQ[i].empty())
                    {
                        while (!RQ[i].empty())
                        {
                            pq.push(RQ[i].front());
                            RQ[i].pop();
                        }
                        if (!pq.empty())
                        {
                            PCB* best = pq.top();
                            pq.pop();
                            while (!pq.empty())
                            {
                                RQ[i].push(pq.top());
                                pq.pop();
                            }
                            if (cpu_C[i].occ)
                            {
                                if (cpu_C[i].proc->P > best->P)
                                {
                                    RQ[i].push(cpu_C[i].proc);
                                    cpu_C[i].proc = best;
                                    cpu_C[i].Rt = best->RT;
                                    best->cpuC = i;
                                    if (!best->started)
                                    {
                                        best->started = true;
                                        best->ST = cur_T;
                                    }
                                    context_S++;
                                    logs << "[" << cur_T << "] CPU" << i << " <- " << best->pid << " (priority " << best->P << ")" << endl;
                                    assigned = true;
                                }
                                else
                                {
                                    RQ[i].push(best);
                                }
                            }
                            else
                            {
                                cpu_C[i].proc = best;
                                cpu_C[i].occ = true;
                                cpu_C[i].Rt = best->RT;
                                best->cpuC = i;
                                if (!best->started)
                                {
                                    best->started = true;
                                    best->ST = cur_T;
                                }
                                context_S++;
                                logs << "[" << cur_T << "] CPU" << i << " <- " << best->pid << " (priority " << best->P << ")" << endl;
                                assigned = true;
                            }
                        }
                    }
                }
                else if (algo_choice == 4)
                {
                    if (!cpu_C[i].occ && !RQ[i].empty())
                    {
                        PCB* next_proc = RQ[i].front();
                        RQ[i].pop();
                        cpu_C[i].proc = next_proc;
                        cpu_C[i].occ = true;
                        if (next_proc->RT < TQ) 
                        {
                            cpu_C[i].Rt = next_proc->RT;
                        }
                        else 
                        {
                            cpu_C[i].Rt = TQ;
                        }
                        if (!next_proc->started){
                            next_proc->started = true;
                            next_proc->ST = cur_T;
                        }
                        next_proc->cpuC = i;
                        context_S++;
                        logs << "[" << cur_T << "] CPU" << i << " <- " << next_proc->pid << endl;
                        assigned = true;
                    }
                }
            }

            for (int i = 0; i < T_IODEV; i++)
            {
                if (!io_Dev[i].occ && !IOQ[i].empty())
                {
                    PCB* nextIO = IOQ[i].front();
                    IOQ[i].pop();
                    io_Dev[i].proc = nextIO;
                    io_Dev[i].occ = true;
                    io_Dev[i].Rt = nextIO->RT;
                    nextIO->ioDev = i;
                    logs << "[" << cur_T << "] IO" << i << " <- " << nextIO->pid << endl;
                    assigned = true;
                }
            }

        } while (assigned);
    }

public:
    CPU_S(int cores = 13, int ioDevs = 6)
    {
        T_CPUC = cores;
        T_IODEV = ioDevs;
        cur_T = 0;
        context_S = 0;
        algo_choice = 1;
        cpu_C.resize(T_CPUC);
        io_Dev.resize(T_IODEV);
        RQ.resize(T_CPUC);
        IOQ.resize(T_IODEV);
        cpu_B_time.resize(T_CPUC, 0);
        for (int i = 0; i < T_CPUC; i++)
        {
            cpu_C[i].occ = false;
            cpu_C[i].Rt = 0;
            cpu_C[i].proc = nullptr;
        }
        for (int i = 0; i < T_IODEV; i++)
        {
            io_Dev[i].occ = false;
            io_Dev[i].Rt = 0;
            io_Dev[i].proc = nullptr;
        }
        logs.open("log.txt");
    }

    ~CPU_S()
    {
        logs.close();
    }

    void read_proc_from_file(string fname)
    {
        ifstream file(fname);
        string line;
        getline(file, line);
        while (getline(file, line))
        {
            string pid, arrStr, pStr, bSeq;
            int c_count = 0;
            string cur = "";
            for (int i = 0; i < line.length(); i++)
            {
                if (line[i] == ',')
                {
                    if (c_count == 0)
                        pid = cur;
                    else if (c_count == 1)
                        arrStr = cur;
                    else if (c_count == 2)
                        pStr = cur;
                    c_count++;
                    cur = "";
                }
                else
                    cur += line[i];
            }
            bSeq = cur;
            if (pid != "" && arrStr != "" && pStr != "" && bSeq != "")
            {
                PCB process;
                process.pid = pid;
                process.AT = stoi(arrStr);
                process.P = stoi(pStr);
                process.cur_B = 0;
                process.started = false;
                process.ST = -1;
                process.CT = -1;
                process.WT = 0;
                process.TAT = 0;
                process.cpuC = -1;
                process.ioDev = -1;
                parseBurst(process, bSeq);
                if (!process.Btime.empty())
                    process.RT = process.Btime[0];
                proc.push_back(process);
            }
        }
        file.close();
    }

    void run_simulation()
    {
        cout << "Enter 1 for FCFS, 2 for SRTF, 3 for Priority, 4 for RR: ";
        cin >> algo_choice;

        int nextRQ = 0;
        bool sim_Run = true;

        while (sim_Run)
        {
            sim_Run = false;
            updateWT();
            for (int i = 0; i < proc.size(); i++)
            {
                if (proc[i].AT == cur_T)
                {
                    PCB* p = &proc[i];
                    string ft = p->Btype[0];
                    int ftm = p->Btime[0];
                    p->RT = ftm;

                    if (ft == "IO" || ft == "io")
                    {
                        int freeIO = FreeIO();
                        if (freeIO != -1)
                        {
                            io_Dev[freeIO].proc = p;
                            io_Dev[freeIO].occ = true;
                            io_Dev[freeIO].Rt = ftm;
                            p->ioDev = freeIO;
                            logs << "[" << cur_T << "] " << p->pid << " arrived and assigned to IO" << freeIO << endl;
                        }
                        else
                        {
                            int dev = i % T_IODEV;
                            IOQ[dev].push(p);
                            logs << "[" << cur_T << "] " << p->pid << " arrived and added to IOQ[" << dev << "]" << endl;
                        }
                    }
                    else
                    {
                        RQ[nextRQ].push(p);
                        logs << "[" << cur_T << "] " << p->pid << " arrived and added to RQ[" << nextRQ << "]" << endl;
                        nextRQ = (nextRQ + 1) % T_CPUC;

                    }
                }

                if (proc[i].CT == -1)
                {
                    sim_Run = true;
                }
            }
            assignResources();
            for (int i = 0; i < T_CPUC; i++)
            {
                if (cpu_C[i].occ)
                {
                    cpu_B_time[i]++;
                    cpu_C[i].Rt--;
                    cpu_C[i].proc->RT--;

                    if (algo_choice == 4 && cpu_C[i].Rt == 0 && cpu_C[i].proc->RT > 0) // RR quantum expired
                    {
                        PCB* rr_proc = cpu_C[i].proc;
                        RQ[nextRQ].push(rr_proc);
                        logs << "[" << cur_T << "] " << rr_proc->pid << " quantum finished, back to RQ[" << nextRQ << "]" << endl;
                        nextRQ = (nextRQ + 1) % T_CPUC;

                        cpu_C[i].occ = false;
                        cpu_C[i].proc = nullptr;
                    }

                    if (cpu_C[i].Rt == 0 && cpu_C[i].proc != nullptr && cpu_C[i].proc->RT == 0) // process finished CPU burst
                    {
                        PCB* fin_proc = cpu_C[i].proc;
                        fin_proc->cur_B++;

                        if (fin_proc->cur_B >= fin_proc->Btype.size())
                        {
                            markProc_comp(fin_proc);
                        }
                        else
                        {
                            string next_type = fin_proc->Btype[fin_proc->cur_B];
                            int next_time = fin_proc->Btime[fin_proc->cur_B];
                            fin_proc->RT = next_time;

                            if (next_type == "IO" || next_type == "io")
                            {
                                int freeIO = FreeIO();
                                if (freeIO != -1)
                                {
                                    io_Dev[freeIO].proc = fin_proc;
                                    io_Dev[freeIO].occ = true;
                                    io_Dev[freeIO].Rt = next_time;
                                    fin_proc->ioDev = freeIO;
                                    logs << "[" << cur_T << "] " << fin_proc->pid << " moved to IO" << freeIO << endl;
                                }
                                else
                                {
                                    int minQueue = 0;
                                    int minSize = IOQ[0].size();
                                    for (int q = 1; q < T_IODEV; q++)
                                    {
                                        int sz = IOQ[q].size();
                                        if (sz < minSize)
                                        {
                                            minSize = sz;
                                            minQueue = q;
                                        }
                                    }
                                    IOQ[minQueue].push(fin_proc);
                                    logs << "[" << cur_T << "] " << fin_proc->pid << " added to IOQ[" << minQueue << "]" << endl;
                                }
                            }
                            else
                            {
                                RQ[nextRQ].push(fin_proc);
                                logs << "[" << cur_T << "] " << fin_proc->pid << " added back to RQ[" << nextRQ << "]" << endl;
                                nextRQ = (nextRQ + 1) % T_CPUC;
                            }
                        }

                        cpu_C[i].occ = false;
                        cpu_C[i].proc = nullptr;
                        assignResources();
                    }
                }

            }

            for (int i = 0; i < T_IODEV; i++)
            {
                if (io_Dev[i].occ)
                {
                    io_Dev[i].Rt--;

                    if (io_Dev[i].Rt == 0)
                    {
                        PCB* fin_proc = io_Dev[i].proc;
                        fin_proc->cur_B++;

                        if (fin_proc->cur_B >= fin_proc->Btype.size())
                        {
                            markProc_comp(fin_proc);
                        }
                        else
                        {
                            string nextType = fin_proc->Btype[fin_proc->cur_B];
                            int nextTime = fin_proc->Btime[fin_proc->cur_B];
                            fin_proc->RT = nextTime;

                            if (nextType == "CPU" || nextType == "cpu")
                            {
                                RQ[nextRQ].push(fin_proc);
                                logs << "[" << cur_T << "] " << fin_proc->pid << " moved to RQ[" << nextRQ << "]" << endl;
                                nextRQ = (nextRQ + 1) % T_CPUC;
                            }
                            else
                            {
                                int freeIO = FreeIO();
                                if (freeIO != -1)
                                {
                                    io_Dev[freeIO].proc = fin_proc;
                                    io_Dev[freeIO].occ = true;
                                    io_Dev[freeIO].Rt = nextTime;
                                    fin_proc->ioDev = freeIO;
                                    logs << "[" << cur_T << "] " << fin_proc->pid << " moved to IO" << freeIO << endl;
                                }
                                else
                                {
                                    int minQueue = 0;
                                    int minSize = IOQ[0].size();
                                    for (int q = 1; q < T_IODEV; q++)
                                    {
                                        int sz = IOQ[q].size();
                                        if (sz < minSize)
                                        {
                                            minSize = sz;
                                            minQueue = q;
                                        }
                                    }
                                    IOQ[minQueue].push(fin_proc);
                                    logs << "[" << cur_T << "] " << fin_proc->pid << " added to IOQ[" << minQueue << "]" << endl;
                                }
                            }
                        }

                        io_Dev[i].occ = false;
                        io_Dev[i].proc = nullptr;
                        assignResources();
                    }
                }
            }


            cur_T++;

            bool all_comp = true;
            for (int i = 0; i < proc.size(); i++)
            {
                if (proc[i].CT == -1)
                {
                    all_comp = false;
                    break;
                }
            }
            if (all_comp)
            {
                sim_Run = false;
            }
        }

        generate_sum();
    }

    void generate_sum()
    {
        cout << "\n CPU Scheduling Simulation Summary " << endl;
        cout << "Total Sim time: " << cur_T << endl;

        int comp_proc = 0, TWT = 0, TTAT = 0;
        for (int i = 0; i < proc.size(); i++)
        {
            if (proc[i].CT != -1)
            {
                comp_proc++;
                TWT += proc[i].WT;
                TTAT += proc[i].TAT;
            }
        }

        cout << "Processes completed: " << comp_proc << endl;
        cout << "Context switches: " << context_S << endl;

        int TCPU_occ = 0;
        for (int i = 0; i < T_CPUC; i++)
        {
            TCPU_occ += cpu_B_time[i];
        }

        float cpuUtilization = ((float)TCPU_occ / (float)(cur_T * T_CPUC)) * 100;
        cout << "CPU utilization: " << cpuUtilization << "%" << endl;

        if (comp_proc > 0)
        {
            cout << "Average Waiting Time: " << (float)TWT / comp_proc << endl;
            cout << "Average Turnaround Time: " << (float)TTAT / comp_proc << endl;
        }

        cout << "\nPer-Core Utilization:" << endl;
        for (int i = 0; i < T_CPUC; i++)
        {
            float coreUtil = (float)cpu_B_time[i] / cur_T * 100;
            cout << "CPU" << i << ": " << coreUtil << "%" << endl;
        }
    }
};

void read_specs(string fname, int& cores, int& ioDevs)
{
    ifstream file(fname);
    string line;
    while (getline(file, line))

    {
        string key = "";
        string value = "";
        bool equal_found = false;
        for (int i = 0; i < line.length(); i++)
        {
            if (line[i] == '=')
            {
                equal_found = true;
                continue;
            }
            if (!equal_found)
            {
                key += line[i];
            }
            else
            {
                value += line[i];
            }
        }
        int val = stoi(value);
        if (key == "CORES")
        {
            cores = val;
        }
        else if (key == "IO_DEVICES")
        {
            ioDevs = val;
        }
    }
    file.close();
}

int main()
{
    int cores = 13, ioDevs = 6;
    read_specs("specs.txt", cores, ioDevs);
    CPU_S scheduler(cores, ioDevs);
    scheduler.read_proc_from_file("processes.csv");
    scheduler.run_simulation();
    return 0;
}
