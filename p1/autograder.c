#include "include/utility.h"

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
char* number_to_error(int error);
void print_output_status(const int **status, int num_inputs, char **executables, int num_execs);

int main(int argc, char *argv[]) {
    // Create submissions.txt
    char *path = "test";
    char *file_name = "submissions.txt";
    write_filepath_to_submissions(path, file_name);
    int num_executables = 0;
    char **executables = get_executables(file_name, &num_executables);
    printf("Num Executables: %d\n",num_executables);
    for (size_t i = 0; i< num_executables; i++){
        printf("%s\n",executables[i]);
    }
    free_executables(executables, num_executables);
    // int matrix[2][3];
    // printf("%d\n", matrix[0][0]); this is just trials on how to implement the results.

    

    // Check that the number of arguments and calculate batch size
    // int batch_size;
    // if (argc > 2) {
    //     printf("This program takes 1 or 0 arguments for the batch size");
    //     return 1; // unsuccessful
    // } else if (argc == 2) {
    //     batch_size = atoi(argv[1]);
    // } else {
    //     batch_size = cal_core_count();
    // }
    // printf("Running autograder with %d batch size.\n", batch_size);
    // printf("Autograder is running on process #%d\n", getpid());

    // // Go until the end of the file, so until every executable has been run
    // // While (not eof)
    //     // run a batch size of B (this will be a for loop)
    //         // for each batch size, fork into a new process and exec the next executable
    //         // if the parent, wait until all childs have finished. 
    //         // catch the return values
    // int status[batch_size];
    // for (int i = 0; i < batch_size; i++) {
        
    //     //printf("Starting up process %d to run executable %s\n", i, exec_name);
    //     pid_t pid = fork();

    //     if (pid > 0) { // PARENT
    //         waitpid(-1, &status[i], WNOHANG);
    //         //if (WIFEXITED(status)) { // States whether the child returned normally or not
    //         //         printf("Child process exited normally\n.");
    //         //}
    //     } else if (pid == 0) { // CHILD
    //         //execl(exec_name, exec_name, "3", (char *)NULL); 

    //     } else {
    //         // error in forking
    //         perror("There was an error forking: ");
    //         exit(EXIT_FAILURE);
    //     }
    // }
    
}

/*
 * Returns an array of strings. each element will not have a \n at the end of it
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

char* number_to_error(int error){
    switch (error) {
        case CORRECT:
            return "correct";
        case SLOW:
            return "slow";
        case INCORRECT:
            return "incorrect";
        case CRASH:
            return "crashes";
        case INF_LOOP:
            return "infinite loop";
        case BLOCKED:
            return "blocked";
        default:
            return "undefined";   
    }
    return "undefined";
}


char get_process_state(const pid_t pid) {
    char pid_str[45];
    sprintf(pid_str, "cat /proc/%d/status | grep Status", pid);
    FILE *pipe = popen(pid_str, "r");
    if (!pipe) {
        perror("Pipe to /proc/<pid>/status directory failed");
        exit(EXIT_FAILURE);
    }
    char state[25];
    if (!fgets(state, 25, pipe)) {
        perror("Error reading pid status failed");
    }
    pclose(pipe);
    return state[8];
}


void print_output_status(const int **status, int num_inputs, char **executables, int num_execs) {
    for (int i = 0; i < num_inputs; i++) {
        printf("Status of %d executable: ", i);
        switch (0) {
            case CORRECT:
                printf("correct\n");
                break;
            case SLOW:
                printf("slow\n");
                break;
            case INCORRECT:
                printf("incorrect\n");
                break;
            case CRASH:
                printf("Crashes\n");
                break;
            case INF_LOOP:
                printf("infinite loop\n");
                break;
            case BLOCKED:
                printf("Blocked");
                break;
            default:
                break;
        }
    }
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