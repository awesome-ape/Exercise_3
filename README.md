Focus Mode & CPU Scheduler
📖 Project Overview

This project simulates focus mode and a CPU scheduler using Unix signals and process control in C.
It was implemented as part of an Operating Systems course, practicing:

Signal handling (sigaction, sigprocmask, sigpending, sigismember)

Process management (fork(), kill(), alarm())

Scheduling algorithms: FCFS, SJF, Priority, Round Robin

The project is split into two main components:

Focus Mode Simulator – Models distraction handling during focused work.

CPU Scheduler Simulator – Simulates process execution with different scheduling algorithms.

🎯 Features
1️⃣ Focus Mode Simulator

Handles 3 types of distractions via Unix signals:

Email notification

Reminder to pick up delivery

Doorbell ringing

Blocks signals during each focus round.

Checks pending distractions after each round.

Allows early exit from a round using q.

Tracks outcomes for each distraction.

Example Input & Output:

Simulate a distraction:
  1 = Email notification
  2 = Reminder to pick up delivery
  3 = Doorbell Ringing
  q = Quit
>> 1
...
──────────────────────────────
Checking pending distractions...
 - Email notification is waiting.
[Outcome:] The TA announced: Everyone get 100 on the exercise!

2️⃣ CPU Scheduler Simulator

Reads processes from a CSV file:

Name,Description,Arrival Time,Burst Time,Priority
P1,System Bootloader,0,3,5
P2,Kernel Initialization,5,4,4


Implements 4 scheduling algorithms:

FCFS – First Come First Served (non-preemptive)

SJF – Shortest Job First (non-preemptive)

Priority – Lower number = higher priority (non-preemptive)

Round Robin – Preemptive with a configurable time quantum

Displays a timeline of execution and calculates:

Average waiting time (FCFS, SJF, Priority)

Total turnaround time (Round Robin)

Example Timeline:

0 → 3: P1 Running System Bootloader.
3 → 4: Idle.
4 → 8: P3 Running Device Driver Loading.

⚙️ Usage
Compile
gcc ex3.c -o ex3

Run Focus Mode
./ex3 Focus-Mode <Num-Rounds> <Round-Duration>


Example:

./ex3 Focus-Mode 5 3

Run CPU Scheduler
./ex3 CPU-Scheduler <Processes.csv> <Time-Quantum>


Example:

./ex3 CPU-Scheduler processes.csv 2�🏻 Happy coding, and may your waiting times be minimal!
