#include "include/utility.h"

int cal_core_count();

int main(int argc, char *argv[]) {
    // Create submissions.txt
    write_filepath_to_submissions("test", "submissions.txt");

    // Check that the number of arguments is proper
    if (argc != 1) {
        printf("This program takes no arguments.");
        return 1; // unsuccessful
    }
    printf("Autograder is running on process #%d\n", getpid());

    // Reading the executable file names
    FILE *f = fopen("submissions.txt", "r");
    if (f == NULL) {
        perror("There was an error opening the file: ");
        return 1;
    }

    int batch_size = cal_core_count();

    // Go until the end of the file, so until every executable has been run
    // While (not eof)
        // run a batch size of B (this will be a for loop)
            // for each batch size, fork into a new process and exec the next executable
            // if the parent, wait until all childs have finished. 
            // catch the return values
    int status[batch_size];
    char exec_name[30];
    for (int i = 0; i < batch_size; i++) {
        if (!fgets(exec_name, 30, f)) {
            // Failure or no more executables to run
            break;
        }
        exec_name[(strcspn(exec_name, "\n"))] = 0; // removes the \n off the end of the file name
        printf("Starting up process %d to run executable %s\n", i, exec_name);
        pid_t pid = fork();

        if (pid > 0) { // PARENT
            while (wait(&status) > 0) { // Waits until all child processes are done. When all done wait() returns -1.
                if (WIFEXITED(status)) { // States whether the child returned normally or not
                    printf("Child process exited normally\n.");
                } else {
                    printf("Child process exited incorrectly.");
                }
            }

        } else if (pid == 0) { // CHILD
            execl(exec_name, exec_name, "3", (char *)NULL); 

        } else {
            // error in forking
            perror("There was an error forking: ");
            exit(EXIT_FAILURE);
        }
    }

    // waitpid(-1, &status, WNOHANG);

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
    int batch_size = atoi(cpu_count);
    printf("Running autograder with %d batch size.\n", batch_size);
    return batch_size;
}
