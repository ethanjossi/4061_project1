#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>


void infinite_loop() {
    while(1){};    // Simulating an infinite loop
}


int main(int argc, char *argv[]) {
    #ifndef REDIR
        if (argc < 2) {
            // Usage for   EXEC:  argv[0] <param>    # Input is just param
            // Usage for   PIPE:  argv[0] <pipefd>   # Input is read end pipe fd
            // Usage for  REDIR:  argv[0]            # No param needed, read from stdin
            // Usage for MQUEUE:  argv[0] <param>    # Input is just param
            printf("Usage: %s <parameter | pipefd>\n", argv[0]);
            return 1;
        }
    #endif

    unsigned int seed = 0;

    for (int i = 0; argv[0][i] != '\0'; i++) {
        seed += (unsigned char)argv[0][i]; 
    }

    int param = 0;

    // TODO: Get input param from the different sources
    #ifdef EXEC

        param = atoi(argv[1]);
        

    #elif REDIR
        param = atoi(argv[1]);
       
        
    #elif PIPE
        param = atoi(argv[1]);
        


    #elif MQUEUE


    #endif

    seed += param;
    srandom(seed);
  
    int mode = random() % 5 + 1;
    pid_t pid = getpid(); 

    switch (mode) {
        case 1:

            printf("Program: %s, PID: %d, Mode: 1 - Output: Correct answer\n", argv[0], pid);

            printf("0\n");

            break;

        case 2:

            printf("Program: %s, PID: %d, Mode: 2 - Output: Incorrect answer\n", argv[0], pid);
            printf("1\n");
            break;
        case 3:
            printf("Program: %s, PID: %d, Mode: 3 - Triggering a segmentation fault\n", argv[0], pid);
            raise(SIGSEGV);
            break;
        case 4:
            printf("Program: %s, PID: %d, Mode: 4 - Entering an infinite loop\n", argv[0], pid);

            infinite_loop();
            break;
        case 5:
            printf("Program: %s, PID: %d, Mode: 5 - Simulating being stuck/blocked\n", argv[0], pid);
            getchar();
            break;
        default:
            break;
    }


    return 0;
}
