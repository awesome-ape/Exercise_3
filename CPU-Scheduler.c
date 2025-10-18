#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>     
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/stat.h>
       
#define MAX_NAME_LEN 51
#define MAX_DESC_LEN 101
#define MAX_LINE_LEN 256
#define MAX_QUEUE_SIZE 1000

typedef struct {
    int data[MAX_QUEUE_SIZE];
    int front;
    int rear;
    int size;
} Queue;

typedef struct {
    char name[MAX_NAME_LEN];
    char description[MAX_DESC_LEN];
    int arrival_time;
    int burst_time;
    int remaining_time;
    int priority;
    int pid;
    int start_time;
    int end_time;
    int waiting_time;
    int finished;
    int is_ready;
    int take_a_number;
} Process;

// Helper function to convert integer to string
void int_to_string(int num, char* str) {
    if (num == 0) {
        str[0] = '0';
        str[1] = '\0';
        return;
    }
    
    int temp = num;
    int len = 0;
    int is_negative = 0;
    
    if (num < 0) {
        is_negative = 1;
        num = -num;
        temp = num;
    }
    
    // Calculate length
    while (temp > 0) {
        len++;
        temp /= 10;
    }
    
    if (is_negative) {
        str[0] = '-';
        str[len + 1] = '\0';
        for (int i = len; i > 0; i--) {
            str[i] = (num % 10) + '0';
            num /= 10;
        }
    } else {
        str[len] = '\0';
        for (int i = len - 1; i >= 0; i--) {
            str[i] = (num % 10) + '0';
            num /= 10;
        }
    }
}

// Helper function to convert double to string with 2 decimal places (mimics %.2f)
void double_to_string(double num, char* str) {
    // Round to 2 decimal places like printf's %.2f
    double rounded = (int)(num * 100 + 0.5) / 100.0;
    int whole = (int)rounded;
    int decimal = (int)((rounded - whole) * 100 + 0.5);
    
    char whole_str[20];
    
    int_to_string(whole, whole_str);
    strcpy(str, whole_str);
    strcat(str, ".");
    
    // Always show 2 decimal places
    if (decimal < 10) {
        strcat(str, "0");
        char decimal_str[20];
        int_to_string(decimal, decimal_str);
        strcat(str, decimal_str);
    } else {
        char decimal_str[20];
        int_to_string(decimal, decimal_str);
        strcat(str, decimal_str);
    }
}

// Helper function to write string to stdout
void write_string(const char* str) {
    write(STDOUT_FILENO, str, strlen(str));
}

// Helper function to write integer to stdout
void write_int(int num) {
    char str[20];
    int_to_string(num, str);
    write_string(str);
}

// Helper function to write double to stdout
void write_double(double num) {
    char str[50];
    double_to_string(num, str);
    write_string(str);
}

// Read a line from file descriptor (replacement for fgets)
int read_line(int fd, char* buffer, int max_len) {
    int bytes_read = 0;
    char c;
    
    while (bytes_read < max_len - 1) {
        int result = read(fd, &c, 1);
        if (result <= 0) {
            break; // EOF or error
        }
        
        buffer[bytes_read] = c;
        bytes_read++;
        
        if (c == '\n') {
            break;
        }
    }
    
    buffer[bytes_read] = '\0';
    return bytes_read;
}

// Initialize the queue
void initQueue(Queue* q) {
    q->front = 0;
    q->rear = 0;
    q->size = 0;
}

// Check if the queue is empty
int isEmpty(Queue* q) {
    return q->size == 0;
}

// Check if the queue is full
int isFull(Queue* q) {
    return q->size == MAX_QUEUE_SIZE;
}

// Enqueue an element
int enqueue(Queue* q, int value) {
    if (isFull(q)) {
        return 0; // Failure
    }
    q->data[q->rear] = value;
    q->rear = (q->rear + 1) % MAX_QUEUE_SIZE;
    q->size++;
    return 1; // Success
}

// Dequeue an element
int dequeue(Queue* q, int* value) {
    if (isEmpty(q)) {
        return 0; // Failure
    }
    *value = q->data[q->front];
    q->front = (q->front + 1) % MAX_QUEUE_SIZE;
    q->size--;
    return 1; // Success
}

// Peek front element
int peek(Queue* q, int* value) {
    if (isEmpty(q)) {
        return 0;
    }
    *value = q->data[q->front];
    return 1;
}

void printQueue(Queue* q, Process* processes) {
    write_string("    [Queue] ");
    int index = q->front;
    for (int i = 0; i < q->size; i++) {
        int pid = q->data[index];
        write_string(processes[pid].name);
        write_string(" ");
        index = (index + 1) % MAX_QUEUE_SIZE;
    }
    write_string("\n");
}

void printSchedulerHeader(const char* mode) {
    write_string("══════════════════════════════════════════════\n");
    write_string(">> Scheduler Mode : ");
    write_string(mode);
    write_string("\n");
    write_string(">> Engine Status  : Initialized\n");
    write_string("──────────────────────────────────────────────\n\n");
}

void print_report(Process processes[], int processCount) {
    int total_waiting_time = 0;
    for (int i = 0; i < processCount; i++) {
        total_waiting_time += processes[i].waiting_time;
    }
    double average_waiting_time = (double)total_waiting_time / processCount;

    write_string("\n──────────────────────────────────────────────\n");
    write_string(">> Engine Status  : Completed\n");
    write_string(">> Summary        :\n");
    write_string("   └─ Average Waiting Time : ");
    write_double(average_waiting_time);
    write_string(" time units\n");
    write_string(">> End of Report\n");
    write_string("══════════════════════════════════════════════\n");
}

int compareByArrivalTime(const void* a, const void* b) {
    Process* p1 = (Process*)a;
    Process* p2 = (Process*)b;
    return p1->arrival_time - p2->arrival_time;
}

int isAllFinished(Process* processes, int processCount) {
    for (int i = 0; i < processCount; i++) {
        if (!processes[i].finished) {
            return 0; // Not all processes are finished
        }
    }
    return 1; // All processes are finished
}

void signalHandler(int signum) {
    // Handle the signal
}

void runCPUScheduler(const char* processesCsvFilePath, int timeQuantum) {
    int fd = open(processesCsvFilePath, O_RDONLY);
    if (fd == -1) {
        write_string("Error opening file\n");
        exit(EXIT_FAILURE);
    }

    // REMOVED: skip the header line - now reads all lines directly
    Process processes[1000];
    int processCount = 0;
    char line[MAX_LINE_LEN];

    while (read_line(fd, line, sizeof(line)) > 0) {
        line[strcspn(line, "\n")] = 0; 

        char* token = strtok(line, ",");
        if (!token) continue;
        strncpy(processes[processCount].name, token, MAX_NAME_LEN);

        token = strtok(NULL, ",");
        if (!token) continue;
        strncpy(processes[processCount].description, token, MAX_DESC_LEN);

        token = strtok(NULL, ",");
        if (!token) continue;
        processes[processCount].arrival_time = atoi(token);

        token = strtok(NULL, ",");
        if (!token) continue;
        processes[processCount].burst_time = atoi(token);
        processes[processCount].remaining_time = processes[processCount].burst_time;

        token = strtok(NULL, ",");
        if (!token) continue;
        processes[processCount].priority = atoi(token);
        processes[processCount].pid = -1;
        processes[processCount].start_time = -1;
        processes[processCount].end_time = -1;
        processes[processCount].waiting_time = 0;
        processes[processCount].finished = 0;
        processes[processCount].is_ready = 0;
        processes[processCount].take_a_number = -1;
        processCount++;
    }

    close(fd);
    
    struct sigaction sa;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sa.sa_handler = signalHandler;
    if (sigaction(SIGALRM, &sa, NULL) == -1) {
        write_string("sigaction error\n");
        exit(EXIT_FAILURE);
    }
    
    //FCFS Scheduling Algorithm
    printSchedulerHeader("FCFS");
    int currentTime = 0;
    qsort(processes, processCount, sizeof(Process), compareByArrivalTime);
    
    for (int i = 0; i < processCount; i++) {
        if (processes[i].arrival_time > currentTime) {
            sleep(processes[i].arrival_time - currentTime);
            write_int(currentTime);
            write_string(" → ");
            write_int(processes[i].arrival_time);
            write_string(": Idle.\n");
            currentTime = processes[i].arrival_time;
        }
        
        pid_t pid = fork();
        if (pid < 0) {
            write_string("fork failed\n");
            exit(EXIT_FAILURE);
        }

        if (pid == 0) {
            sigaction(SIGALRM, &sa, NULL);
            kill(getpid(), SIGSTOP);
            alarm(processes[i].burst_time); 
            pause(); 
            exit(0);
        }

        processes[i].pid = pid;
        processes[i].start_time = currentTime;
        int status;
        waitpid(pid, &status, WUNTRACED);
        kill(pid, SIGCONT);        
        waitpid(pid, NULL, 0);    

        currentTime += processes[i].burst_time;
        processes[i].end_time = currentTime;
        processes[i].waiting_time = processes[i].start_time - processes[i].arrival_time;
        processes[i].finished = 1;
        
        write_int(processes[i].start_time);
        write_string(" → ");
        write_int(processes[i].end_time);
        write_string(": ");
        write_string(processes[i].name);
        write_string(" Running ");
        write_string(processes[i].description);
        write_string(".\n");
    }
    print_report(processes, processCount);
    
    //SJF Scheduling Algorithm
    write_string("\n");
    printSchedulerHeader("SJF");
    currentTime = 0;
    int ready_queue[1000] = {-1};
    int num_ready = 0;
    for(int i = 0; i < processCount; i++){
        processes[i].finished = 0;
    }
    int idle_duration = 0;
    
    while(!isAllFinished(processes, processCount)) {
        //finding processes that will be entered to the queue in this stage
        int index = -1;
        int min_burst_time = 10000; // A large number to ensure we find the minimum
        for(int j = 0; j < processCount; j++){
            if(processes[j].finished == 0 && processes[j].arrival_time <= currentTime && processes[j].is_ready == 0){
                processes[j].is_ready = 1;
                ready_queue[num_ready] = j;
                num_ready++;
            }
        }
        for(int k = 0; k < num_ready; k++){
            int x = ready_queue[k];
            if(processes[x].burst_time < min_burst_time && processes[x].finished == 0){
                index = x;
                min_burst_time = processes[x].burst_time;
            }
        }

        if (index == -1) {
            currentTime++;
            idle_duration++;
            continue;
        }
        
        if(idle_duration > 0){
            int t = currentTime - idle_duration;
            write_int(t);
            write_string(" → ");
            write_int(currentTime);
            write_string(": Idle.\n");
            sleep(idle_duration);
            idle_duration = 0;
        }
        
        pid_t pid = fork();
        if (pid < 0) {
            write_string("fork failed\n");
            exit(EXIT_FAILURE);
        }

        if (pid == 0) {
            sigaction(SIGALRM, &sa, NULL);
            kill(getpid(), SIGSTOP);
            alarm(processes[index].burst_time); 
            pause(); 
            exit(0);
        }

        processes[index].pid = pid;
        processes[index].start_time = currentTime;
        int status;
        waitpid(pid, &status, WUNTRACED);
        kill(pid, SIGCONT);        
        waitpid(pid, NULL, 0);    

        currentTime += processes[index].burst_time;
        processes[index].end_time = currentTime;
        processes[index].waiting_time = processes[index].start_time - processes[index].arrival_time;
        processes[index].finished = 1;
        min_burst_time = 10000; // Reset for the next iteration
        
        write_int(processes[index].start_time);
        write_string(" → ");
        write_int(processes[index].end_time);
        write_string(": ");
        write_string(processes[index].name);
        write_string(" Running ");
        write_string(processes[index].description);
        write_string(".\n");
        index = -1;
    }
    
    if(idle_duration > 0){
        int t = currentTime - idle_duration;
        write_int(t);
        write_string(" → ");
        write_int(currentTime);
        write_string(": Idle.\n");
        sleep(idle_duration);
        idle_duration = 0;
    }
    print_report(processes, processCount);
    
    //Priority Scheduling Algorithm
    write_string("\n");
    printSchedulerHeader("Priority");
    currentTime = 0;
    num_ready = 0;
    for(int i = 0; i < processCount; i++){
        processes[i].finished = 0;
        processes[i].is_ready = 0;
    }
    
    while(!isAllFinished(processes, processCount)) {
        //finding processes that will be entered to the queue in this stage
        int index = -1;
        int min_priority = 100000; // A large number to ensure we find the minimum
        for(int j = 0; j < processCount; j++){
            if(processes[j].finished == 0 && processes[j].arrival_time <= currentTime && processes[j].is_ready == 0){
                processes[j].is_ready = 1;
                ready_queue[num_ready] = j;
                num_ready++;
            }
        }
        for(int k = 0; k < num_ready; k++){
            int x = ready_queue[k];
            if(processes[x].priority == min_priority && processes[x].finished == 0){
                continue; // Skip if priority is the same because we want the first one
            }
            if(processes[x].priority < min_priority && processes[x].finished == 0){
                index = x;
                min_priority = processes[x].priority;
            }
        }
        
        if (index == -1) {
            currentTime++;
            idle_duration++;
            continue;
        }
        
        if(idle_duration > 0){
            int t = currentTime - idle_duration;
            write_int(t);
            write_string(" → ");
            write_int(currentTime);
            write_string(": Idle.\n");
            sleep(idle_duration);
            idle_duration = 0;
        }
        
        pid_t pid = fork();
        if (pid < 0) {
            write_string("fork failed\n");
            exit(EXIT_FAILURE);
        }

        if (pid == 0) {
            sigaction(SIGALRM, &sa, NULL);
            kill(getpid(), SIGSTOP);
            alarm(processes[index].burst_time); 
            pause(); 
            exit(0);
        }

        processes[index].pid = pid;
        processes[index].start_time = currentTime;
        int status;
        waitpid(pid, &status, WUNTRACED);
        kill(pid, SIGCONT);        
        waitpid(pid, NULL, 0);    

        currentTime += processes[index].burst_time;
        processes[index].end_time = currentTime;
        processes[index].waiting_time = processes[index].start_time - processes[index].arrival_time;
        processes[index].finished = 1;

        write_int(processes[index].start_time);
        write_string(" → ");
        write_int(processes[index].end_time);
        write_string(": ");
        write_string(processes[index].name);
        write_string(" Running ");
        write_string(processes[index].description);
        write_string(".\n");
        index = -1;
    }
    
    if(idle_duration > 0){
        int t = currentTime - idle_duration;
        write_int(t);
        write_string(" → ");
        write_int(currentTime);
        write_string(": Idle.\n");
        sleep(idle_duration);
        idle_duration = 0;
    }
    print_report(processes, processCount);
    
    // Round Robin Scheduling Algorithm
    write_string("\n");
    printSchedulerHeader("Round Robin");
    idle_duration = 0;
    currentTime = 0;
    num_ready = 0;
    int is_already_entered = 0;
    int running_time = 0;
    Queue readyQueue;
    initQueue(&readyQueue);
    for(int i = 0; i < processCount; i++){
        processes[i].finished = 0;
        processes[i].is_ready = 0;
    }
    
    int index2 = -1;
    while((isAllFinished(processes, processCount)) == 0) {
        is_already_entered = 0;
        running_time = timeQuantum;
        
        //finding processes that will be entered to the queue in this stage if the queue is empty
        if(isEmpty(&readyQueue)){
            for(int j = 0; j < processCount; j++){
                if(processes[j].finished == 0 && processes[j].arrival_time <= currentTime && processes[j].is_ready == 0){
                    processes[j].is_ready = 1;
                    enqueue(&readyQueue, j);
                }
            }
        }
        
        if(isEmpty(&readyQueue)){// If no process is ready, we need to wait
            currentTime++;
            idle_duration++;
            continue;
        }
        
        int s = dequeue(&readyQueue, &index2); // Get the front process index
        if (s == 0) {
            write_string("Queue is empty, cannot dequeue.\n");
            exit(EXIT_FAILURE);
        }
        
        if(idle_duration > 0){
            int t = currentTime - idle_duration;
            write_int(t);
            write_string(" → ");
            write_int(currentTime);
            write_string(": Idle.\n");
            sleep(idle_duration);
            idle_duration = 0;
        }
        
        if(processes[index2].remaining_time <= timeQuantum){
            running_time = processes[index2].remaining_time;
        }
        
        pid_t pid = fork();
        if (pid < 0) {
            write_string("fork failed\n");
            exit(EXIT_FAILURE);
        }
        
        if (pid == 0) {
            sigaction(SIGALRM, &sa, NULL);
            kill(getpid(), SIGSTOP);
            alarm(running_time); 
            pause(); 
            exit(0);
        }

        processes[index2].pid = pid;
        processes[index2].start_time = currentTime;
        int status;
        waitpid(pid, &status, WUNTRACED);
        kill(pid, SIGCONT);
        waitpid(pid, NULL, 0);
        currentTime += running_time;
        processes[index2].remaining_time -= running_time;
        int old_time = currentTime - running_time;
        
        write_int(old_time);
        write_string(" → ");
        write_int(currentTime);
        write_string(": ");
        write_string(processes[index2].name);
        write_string(" Running ");
        write_string(processes[index2].description);
        write_string(".\n");
        
        for(int j = 0; j < processCount; j++){
            if(processes[j].finished == 0 && processes[j].arrival_time < currentTime && processes[j].is_ready == 0){
                processes[j].is_ready = 1;
                enqueue(&readyQueue, j);
                is_already_entered = 1;
            }
        }
        
        if(processes[index2].remaining_time == 0) {
            processes[index2].finished = 1;
        }
        else{
            enqueue(&readyQueue, index2); // Re-enqueue the process if it still has remaining time
        }
        
        for(int j = 0; j < processCount; j++){
            if(processes[j].finished == 0 && processes[j].arrival_time <= currentTime && processes[j].is_ready == 0){
                processes[j].is_ready = 1;
                enqueue(&readyQueue, j);
                is_already_entered = 1;
            }
        }
       // printQueue(&readyQueue, processes);
    }
    
    write_string("\n──────────────────────────────────────────────\n");
    write_string(">> Engine Status  : Completed\n");
    write_string(">> Summary        :\n");
    write_string("   └─ Total Turnaround Time : ");
    write_int(currentTime);
    write_string(" time units\n\n");
    write_string(">> End of Report\n");
    write_string("══════════════════════════════════════════════\n\n");
}