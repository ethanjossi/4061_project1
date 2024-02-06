#include "include/utility.h"

int main(int argc, char *argv[]) {
    // Create submissions.txt
    write_filepath_to_submissions("test", "submissions.txt");

    // Check that the number of arguments is proper
    if (argc != 1) {
        printf("This program takes no arguments.");
        return 1; // unsuccessful
    }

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

    // Reading the executable file names
    FILE *f = fopen("submissions.txt", "r");
    if (f == NULL) {
        perror("There was an error opening the file: ");
        return 1;
    }
    // Test to print out all the executables
    char execs[30];
    // while (fgets(execs, 30, f)) {
    //     printf("%s", execs);
    // }

    // Go until the end of the file, so until every executable has been run
    // While (not eof)
        // run a batch size of B (this will be a for loop)
            // for each batch size, fork into a new process and exec the next executable
            // if the parent, wait until all childs have finished. 
            // catch the return values
    for (int i = 0; i < batch_size; i++) {
        if (!gets(execs, 30, f)) {
            // Failure or no more lines
            break;
        }
        printf("Starting up process %d to run executable %s", i, execs);
        pid_t pid = fork();
        if (pid > 0) { // PARENT

        } else if (pid == 0) { // CHILD

        } else {
            // error in forking
            perror("There was an error forking: ");
            exit(EXIT_FAILURE);
        }
    }



}     
