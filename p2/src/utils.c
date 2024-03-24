#include "utils.h"


const char* get_status_message(int status) {
    switch (status) {
        case CORRECT: return "correct";
        case INCORRECT: return "incorrect";
        case SEGFAULT: return "crash";
        case STUCK_OR_INFINITE: return "stuck/inf";
        default: return "unknown";
    }
}


char *get_exe_name(char *path) {
    return strrchr(path, '/') + 1;
}


char **get_student_executables(char *solution_dir, int *num_executables) {
    DIR *dir;
    struct dirent *entry;
    struct stat st;

    // Open the directory
    dir = opendir(solution_dir);
    if (!dir) {
        perror("Failed to open directory");
        exit(EXIT_FAILURE);
    }

    // Count the number of executables
    *num_executables = 0;
    while ((entry = readdir(dir)) != NULL) {
        // Ignore hidden files
        char path[PATH_MAX];
        sprintf(path, "%s/%s", solution_dir, entry->d_name);
        
        if (stat(path, &st) == 0) {
            if (S_ISREG(st.st_mode) && entry->d_name[0] != '.')
                (*num_executables)++;
        } 
        else {
            perror("Failed to get file status");
            exit(EXIT_FAILURE);
        }
    }

    // Allocate memory for the array of strings
    char **executables = (char **) malloc(*num_executables * sizeof(char *));

    // Reset the directory stream
    rewinddir(dir);

    // Read the file names
    int i = 0;
    while ((entry = readdir(dir)) != NULL) {
        // Ignore hidden files
        char path[PATH_MAX];
        sprintf(path, "%s/%s", solution_dir, entry->d_name);

        if (stat(path, &st) == 0) {
            if (S_ISREG(st.st_mode) && entry->d_name[0] != '.') {
                executables[i] = (char *) malloc((strlen(solution_dir) + strlen(entry->d_name) + 2) * sizeof(char));
                sprintf(executables[i], "%s/%s", solution_dir, entry->d_name);
                i++;
            }
        }
    }

    // Close the directory
    closedir(dir);

    // Return the array of strings (remember to free the memory later)
    return executables;
}


// TODO: Implement this function
int get_batch_size() {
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


// TODO: Implement this function
void create_input_files(char **argv_params, int num_parameters) {
    char filename[15];
    // Create the files for every input parameter
    for (int i = 0; i < num_parameters; i++) {
        sprintf(filename, "input/%s.in", argv_params[i]);
        FILE* f = fopen(filename, "w");
        if (!f) {
            perror("There was an error creating input files");
            exit(EXIT_FAILURE);
        }
        if (fwrite(argv_params[i], sizeof(int), 1, f) == 0) {
            perror("There was an error writing when creating the input files");
        }
        if (fclose(f) != 0) {
            perror("There was an error closing an input file");
        }
    }
}


// TODO: Implement this function
void start_timer(int seconds, void (*timeout_handler)(int)) {
    // Set up the sigaction
    struct sigaction sa;
    sa.sa_handler = timeout_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGALRM, &sa, NULL);
    // Set up the timer
    struct itimerval interval;
    interval.it_value.tv_sec = seconds;
    interval.it_value.tv_usec = 0;
    interval.it_interval.tv_sec = 0;
    interval.it_interval.tv_usec = 0;
    if (setitimer(ITIMER_REAL, &interval, NULL) == -1) {
        perror("Timer set fail");
    }
}


// TODO: Implement this function
void cancel_timer() {
    struct itimerval interval;
    interval.it_value.tv_sec = 0;
    interval.it_value.tv_usec = 0;
    interval.it_interval.tv_sec = 0;
    interval.it_interval.tv_usec = 0;
    if (setitimer(ITIMER_REAL, &interval, NULL) == -1) {
        perror("Timer set fail");
    }
    
}


// TODO: Implement this function
void remove_input_files(char **argv_params, int num_parameters) {
   // char filename[15];
    // remove every input parameter file
    // Start at i=2 cause first two argv parameters are not inputs
    for (int i = 0; i < num_parameters; i++) {
        char filename[1028];
        int input_num = atoi(argv_params[i]);
        sprintf(filename, "input/%d.in", input_num);
        if (unlink(filename) == -1) {
            perror("Error unlinking an input file");
        }
        // memset(filename,"", 1028); NOT NECESSARY, DID NOT WORK
    }
}


// TODO: Implement this function
void remove_output_files(autograder_results_t *results, int tested, int current_batch_size, char *param) {
    // Unlink all of the output/<executable>.<param> files in the current batch
    // The value of tested will be the last <executable>.<param> to remove
    for (int i = 0; i <current_batch_size; i++) {
        char filename[256];
        char *pname = get_exe_name(results[tested-current_batch_size+i].exe_path);
        sprintf(filename, "output/%s.%s", pname, param);
        if (unlink(filename) == -1) {
            perror("Error unlinking an output file");
        }
    }
}


int get_longest_len_executable(autograder_results_t *results, int num_executables) {
    int longest_len = 0;
    for (int i = 0; i < num_executables; i++) {
        char *exe_name = get_exe_name(results[i].exe_path);
        int len = strlen(exe_name);
        if (len > longest_len) {
            longest_len = len;
        }
    }
    return longest_len;
}
 

void write_results_to_file(autograder_results_t *results, int num_executables, int total_params) {
    FILE *file = fopen("results.txt", "w");
    if (!file) {
        perror("Failed to open file");
        return;
    }

    // Find the longest executable name (for formatting purposes)
    int longest_len = 0;
    for (int i = 0; i < num_executables; i++) {
        char *exe_name = get_exe_name(results[i].exe_path);
        int len = strlen(exe_name);
        if (len > longest_len) {
            longest_len = len;
        }
    }

    // Sort the results data structure by executable name (specifically number at the end)
    for (int i = 0; i < num_executables; i++) {
        for (int j = i + 1; j < num_executables; j++) {
            char *exe_name_i = get_exe_name(results[i].exe_path);
            int num_i = atoi(strrchr(exe_name_i, '_') + 1);
            char *exe_name_j = get_exe_name(results[j].exe_path);
            int num_j = atoi(strrchr(exe_name_j, '_') + 1);
            if (num_i > num_j) {
                autograder_results_t temp = results[i];
                results[i] = results[j];
                results[j] = temp;
            }
        }
    }

    // Write results to file
    for (int i = 0; i < num_executables; i++) {
        char *exe_name = get_exe_name(results[i].exe_path);

        char format[20];
        sprintf(format, "%%-%ds:", longest_len);
        fprintf(file, format, exe_name); // Write the program path
        for (int j = 0; j < total_params; j++) {
            fprintf(file, "%5d (", results[i].params_tested[j]); // Write the pi value for the program
            const char* message = get_status_message(results[i].status[j]);
            fprintf(file, "%9s) ", message); // Write each status
        }
        fprintf(file, "\n");
    }

    fclose(file);
}


// TODO: Implement this function
double get_score(char *results_file, char *executable_name) {
    // calculate the line number needed for the executable
    int executable_number = atoi(&(get_exe_name(executable_name)[4]));
    printf("Name:%s, Number:%d\n", executable_name, executable_number);
    // open the file
    FILE *file = fopen(results_file, "r");
    if (!file) {
        perror("Failed to open file when reading score");
        exit(EXIT_FAILURE);
    }
    // calculate the line length to seek correctly by getting the first line, finding the length,
    // and then calculating the number of bytes needed to seek.
    char line[RESULTSTXT_LINE_LENGTH];
    fgets(line, RESULTSTXT_LINE_LENGTH, file);
    int line_length = strlen(line);
    // printf("Line length:%d\n", line_length);
    int num_seek_bytes = (line_length)*(executable_number-1);
    // printf("Seek_bytes:%d\n", num_seek_bytes);
    fseek(file, num_seek_bytes, SEEK_SET);
    // get that line
    fgets(line, RESULTSTXT_LINE_LENGTH, file);
    printf("%s\n", line);
    // use strstr to find the occurances and count them
    int correct_counts = 0;
    char *tmp = line;
    while((tmp = strstr(tmp, "  correct")))
    {
        correct_counts++;
        tmp++;
    }
    // printf("Correct counts:%d\n", correct_counts);
    // find total parameters tested
    // subtract 5 because for each line that's the length of the executable name, 18 is the
    // length of a parameter and result
    int total_parameters = (strlen(line) - 5)/18;
    // calculate score
    return ((double)correct_counts)/total_parameters;
}


void write_scores_to_file(autograder_results_t *results, int num_executables, char *results_file) {
    for (int i = 0; i < num_executables; i++) {
        double student_score = get_score(results_file, results[i].exe_path);
        char *student_exe = get_exe_name(results[i].exe_path);

        char score_file[] = "scores.txt";

        FILE *score_fp;
        if (i == 0)
            score_fp = fopen(score_file, "w");
        else
            score_fp = fopen(score_file, "a");

        if (!score_fp) {
            perror("Failed to open score file");
            exit(1);
        }

        int longest_len = get_longest_len_executable(results, num_executables);

        char format[20];
        sprintf(format, "%%-%ds: ", longest_len);
        fprintf(score_fp, format, student_exe);
        fprintf(score_fp, "%5.3f\n", student_score);

        fclose(score_fp);
    }
}