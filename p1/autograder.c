#include "include/utility.h"
#include <math.h>

#define NOT_DONE 0
#define CORRECT 1
#define SLOW 2
#define INCORRECT 3
#define CRASH 4
#define INF_LOOP 5
#define BLOCKED 6
//variables for reading the name of the executables.
#define MAX_LINES 256
#define MAX_CHARS 256
#define MAX_TESTS 20

int cal_core_count();
char get_process_state(const pid_t pid);
char **get_executables(char *file_name, int *num_executables);
void free_executables(char **lines, int total_lines);
char* num_to_result(int result);
void print_output_status(int **status, char **inputs, int num_inputs, char **executables, int num_execs);
int **create_status_array(int rows, int cols);
void free_status_array(int **status, int rows, int cols);
char **create_input_parameters(int num, char *argv[]);
void free_input_parameters(int num, char **inputs);
void store_status(int **status, int temp_status, pid_t *pids, pid_t pid, int ip, int num_pids);

int main(int argc, char *argv[]) {
    // Create submissions.txt
    char *path = "test_solutions";
    char *file_name = "submissions.txt";
    write_filepath_to_submissions(path, file_name);
    
    // Check that the number of arguments and calculate batch size
    int batch_size;
    if (argc >= 2) {
        batch_size = atoi(argv[1]);
    } else {
        batch_size = cal_core_count();
    }
    printf("Running autograder with %d batch size.\n", batch_size);
    printf("Autograder is running on process #%d\n", getpid());

    // Get and print the executable names
    int num_executables = 0;
    char **executables = get_executables(file_name, &num_executables);
    printf("Num Executables: %d\n",num_executables);
    for (size_t i = 0; i< num_executables; i++){
        printf("%s\n",executables[i]);
    }

    // Assign the inputs
    int num_inputs = argc - 2;
    char **inputs = create_input_parameters(num_inputs, argv);

    // Create the status array
    int **status = create_status_array(num_executables, num_inputs);

    // PID_T arary
    pid_t *pids = malloc(num_executables * sizeof(pid_t));

    // int num_batches = (int) (ceil(num_executables/((double)batch_size)));
    int num_batches = num_executables/batch_size;
    char *input;
    int temp_batch_size;
    // Running executables with input parameters
    // For each input parameter:
    for (int ip = 0; ip < num_inputs; ip++) {
        // For each batch we need to do
        input = inputs[ip];
        for (int btc = 0; btc < num_batches; btc++) {
            printf("Batch %d:\n", btc);
            // adjust the batch size if we are on the last iteration and
            // the number of executables is not an even multiple of batch size
            temp_batch_size = batch_size;
            if (btc == num_batches - 1 && (num_executables % batch_size != 0)) {
                temp_batch_size = num_executables % batch_size;
            }
            // Fork the childs for each batch:
            for (int i = 0; i < temp_batch_size; i++) {
                printf("Starting up process %d to run executable %s\n", i, executables[i]);
                pid_t pid = fork();

                if (pid > 0) { // PARENT
                    pids[btc*batch_size + i] = pid;
                } else if (pid == 0) { // CHILD
                    execl(executables[btc*batch_size + i], executables[btc*batch_size + i], input, (char *)NULL); 
                } else {
                    perror("There was an error forking: ");
                    exit(EXIT_FAILURE);
                }
            }
            // while loop
            // S and L are *20 because we sleep in useconds.
            pid_t finished_pid = 0;
            int loop_iterations = 0;
            int temp_status;
            int finished = 0;
            while (finished < temp_batch_size && loop_iterations <= L*20) {
                finished_pid = waitpid(-1, &temp_status, WNOHANG);
                // executable finished
                if (finished_pid > 0) {
                    finished++;
                    if (WIFEXITED(temp_status)) { // Process finished with no error
                        if (loop_iterations > S*20) {
                            store_status(status, SLOW, pids, finished_pid, ip, num_executables); // slow
                            // printf("Slow\n");
                        } else if (WEXITSTATUS(temp_status) == 0) {
                            store_status(status, CORRECT, pids, finished_pid, ip, num_executables); // correct
                            // printf("correct\n");
                        } else {
                            store_status(status, INCORRECT, pids, finished_pid, ip, num_executables); // incorrect
                            // printf("Incorrect\n");
                        }
                    } else { // process finished with error - crashed
                        store_status(status, CRASH, pids, finished_pid, ip, num_executables); // Crashed
                        // printf("Crashed\n");
                    }
                }
                usleep(50000);
                loop_iterations++;
            }
            // Here we check the remaining not yet finished pids for this batch. We read the status in /proc.
            // If its blocked, mark as block, else it must be infinite loop. We know which pids have not yet finished
            // because their status will be NOT_DONE in the status array
            int start_pid = btc*batch_size; // Start position in the pid array
            int end_pid = btc*batch_size + temp_batch_size; // end position in the pid array
            for (int i = start_pid; i < end_pid; i++) {
                if (status[i][ip] == NOT_DONE) {
                    char temp = get_process_state(pids[i]);
                    if (temp == 'D' || temp == 'S') {
                        status[i][ip] = BLOCKED;
                    } else {
                        status[i][ip] = INF_LOOP;
                    }
                }
                kill(pids[i], SIGKILL);
            }
        }
    }
    //Print output status
    print_output_status(status, inputs, num_inputs, executables, num_executables);
    // Free memory
    free(pids);
    free_executables(executables, num_executables);
    free_status_array(status, num_executables, num_inputs);
    free_input_parameters(num_inputs, inputs);
    return 0;
}

void store_status(int **status, int temp_status, pid_t *pids, pid_t pid, int ip, int num_pids) {
    // find the index of the pid in the pids array and assign the same
    // position in the status array with the status and input
    for (int p = 0; p < num_pids; p++) {
        if (pids[p] == pid) {
            status[p][ip] = temp_status;
        }
    }
}

/*
 * Returns an array of strings of the executables. each element will not have a \n at the end of it
 * 
*/
char **get_executables(char *file_name, int *num_executables) {
    // Reading the executable file names
    FILE *f = fopen(file_name, "r");
    if (f == NULL) {
        perror("There was an error opening the file: ");
        exit(1);
    }
    char **lines;
    lines = malloc(sizeof(char *) * MAX_LINES);

    size_t total_lines = 0;
    size_t total_chars = 0;
    char c;
    do{
        c = fgetc(f);
        if (ferror(f)){
            perror("There was an error reading the file: ");
            exit(1);
        }
        if (feof(f)){
            if (total_chars != 0){
                lines[total_lines] = realloc(lines[total_lines], total_chars);
                lines[total_lines][total_chars-1] = '\0';
                total_lines++;
            }
            break;
        }
        if (total_chars == 0){
            lines[total_lines] = malloc(MAX_CHARS);
        }
        lines[total_lines][total_chars] = c;
        total_chars ++;
        if (c == '\n'){
            lines[total_lines] = realloc(lines[total_lines], total_chars);
            lines[total_lines][total_chars-1] = '\0';

            total_lines++;
            total_chars = 0;
            if (total_lines % MAX_LINES ==0){
                size_t new_size = total_lines + MAX_LINES;
                lines = realloc(lines, sizeof(char*) * new_size);
            }
        } else if (total_chars % MAX_CHARS == 0){
            size_t new_size = total_chars + MAX_CHARS;
            lines[total_lines] = realloc(lines[total_lines], new_size);
        }
        
    } while(true);
    fclose(f);
    lines = realloc(lines, sizeof(char *) * total_lines);
    *num_executables = total_lines;
    // for (size_t i = 0; i< total_lines; i++){
    //     printf("%s\n",lines[i]);
    // }
    // for (size_t i = 0; i< total_lines; i++){
    //     free(lines[i]);
    // }
    // free(lines);
    return lines;

}

void free_executables(char **lines, int total_lines){
    for (size_t i = 0; i< total_lines; i++){
        free(lines[i]);
    }
    free(lines);
}


char get_process_state(const pid_t pid) {
    char pid_str[45];
    sprintf(pid_str, "cat /proc/%d/status | grep State", pid);
    FILE *pipe = popen(pid_str, "r");
    if (!pipe) {
        perror("Pipe to /proc/<pid>/status directory failed");
        exit(EXIT_FAILURE);
    }
    char state[20];
    if (fgets(state, 20, pipe) == NULL) {
        perror("Reading PID status");
    }
    pclose(pipe);
    state[19] = 0;
    printf("%s\n", state);
    return state[7];
}

char* num_to_result(int result){
    switch (result) {
        case CORRECT:
            return "Correct";
        case SLOW:
            return "Slow";
        case INCORRECT:
            return "Incorrect";
        case CRASH:
            return "Crashed";
        case INF_LOOP:
            return "Infinite Loop";
        case BLOCKED:
            return "Blocked";
        default:
            return "undefined";   
    }
    return "undefined";
}

void print_output_status(int **status, char **inputs, int num_inputs, char **executables, int num_execs) {
    for (int row = 0; row < num_execs; row++) {
        printf("%s: ", executables[row]);
        for (int col = 0; col < num_inputs; col++) {
            // printf("row: %d col: %d ", row, col);
            printf("%d (%s)", atoi(inputs[col]), num_to_result(status[row][col])); // example: 1 (success)
            if (col != num_inputs - 1) {
                printf(",  ");
            }
        }
        printf("\n");
    }
}

int **create_status_array(int rows, int cols) {
    int **status;
    status = malloc(rows * sizeof(int *));
    for (int i = 0; i < rows; i++) {
        status[i] = calloc(cols, sizeof(*status[i]));
    }
    return status;
}

void free_status_array(int **status, int rows, int cols) {
    for (int i = 0; i < rows; i++) {
        free(status[i]);
    }
    free(status);
}

void free_input_parameters(int num, char **inputs) {
    // We don't need to free inputs[i] because that memory has already been assigned by argv and not by malloc()
    // for (int i = 0; i < num; i++) {
    //     free(inputs[i]);
    // }
    free(inputs);
}

char **create_input_parameters(int num, char *argv[]) {
    char **inputs;
    inputs = malloc(num*sizeof(char *));
    for (int i = 0; i < num; i++) {
        inputs[i] = argv[i+2];
    }
    return inputs;
}

int cal_core_count() {
    // Finding the B value
    FILE *pipe = popen("cat /proc/cpuinfo | grep processor | wc -l", "r");
    if (!pipe) {
        perror("Fetching CPU core count failed: ");
        exit(EXIT_FAILURE);
    }
    char cpu_count[3];
    if (!fgets(cpu_count, 3, pipe)) {
        perror("Error reading the cpu core count from command: ");
    }
    pclose(pipe);
    int batch_size = atoi(cpu_count);
    return batch_size;
}