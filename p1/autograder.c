#include "include/utility.h"


void create_executables() {
    write_filepath_to_submissions("test", "submissions.txt");
}


int main(int argc, char *argv[]) {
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
    int B = atoi(cpu_count);
    printf("Running autograder with %d batch size.\n", B);

    // Read the executables from submissions.txt
    // Store the executable file names in a cstring array
    int num_execs = system("cat submissions.txt | wc -l");
    FILE *f = fopen("submissions.txt", "r");
    if (f == NULL) {
        perror("There was an error opening the file: ");
        return 1;
    }
    // How could pointers be implemented here????
    // char execs[num_execs][30]; // we will use 30 characters as the max size for executable file name
    // for (int i = 0; i < num_execs; i++) {
    //     if (fgets(execs[i], 30, f) == NULL) {
    //         perror("There was an error reading the file");
    //         return 1;
    //     }
    // }
    char execs[PATH_MAX];
    while (!fgets(execs, PATH_MAX, f)) {
        printf("%s\n", execs);
    }

}     
