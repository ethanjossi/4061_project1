#include "utils.h"

// Run the (executable, parameter) pairs in batches of 8 to avoid timeouts due to 
// having too many child processes running at once
#define PAIRS_BATCH_SIZE 8

typedef struct {
    char *executable_path;
    int parameter;
    int status;
} pairs_t;

// Store the pairs tested by this worker and the results
pairs_t *pairs;

// Information about the child processes and their results
pid_t *pids;
int *child_status;     // Contains status of child processes (-1 for done, 1 for still running)

int curr_batch_size;   // At most PAIRS_BATCH_SIZE (executable, parameter) pairs will be run at once
long worker_id;        // Used for sending/receiving messages from the message queue


// TODO: Timeout handler for alarm signal - should be the same as the one in autograder.c
void timeout_handler(int signum) {
    if (child_status != NULL){
        for(int  i = 0 ; i< curr_batch_size;i++){
            if (child_status[i] == 1) {
                kill(pids[i], SIGKILL);
            }
        }
    }
}


// Execute the student's executable using exec()
void execute_solution(char *executable_path, int param, int batch_idx) {
 
    pid_t pid = fork();

    // Child process
    if (pid == 0) {
        char *executable_name = get_exe_name(executable_path);

        // TODO: Redirect STDOUT to output/<executable>.<input> file

        char output_filename[256];
        sprintf(output_filename, "output/%s.%d", executable_name, param);
        int file_descriptor = open(output_filename, O_WRONLY | O_CREAT | O_TRUNC, 0666);// check parameters
        if (file_descriptor < 0) {
            perror("Error opening output file");
            exit(EXIT_FAILURE);
        }
        if (dup2(file_descriptor, STDOUT_FILENO) < 0) {
            perror("Error redirecting STDOUT");
            close(file_descriptor);
            exit(EXIT_FAILURE);
        }
        close(file_descriptor);
        // TODO: Input to child program can be handled as in the EXEC case (see template.c)
        char input[256];
        sprintf(input, "%d", param);
        if (execl(executable_path, executable_name, input, (char *)NULL) == -1){
            perror("There was an error running one of the executables.");
            exit(EXIT_FAILURE);
        }
        perror("Failed to execute program in worker");
        exit(1);
    }
    // Parent process
    else if (pid > 0) {
        pids[batch_idx] = pid;
    }
    // Fork failed
    else {
        perror("Failed to fork");
        exit(1);
    }
}


// Wait for the batch to finish and check results
void monitor_and_evaluate_solutions(int finished) {
    // Keep track of finished processes for alarm handler
    child_status = malloc(curr_batch_size * sizeof(int));
    for (int j = 0; j < curr_batch_size; j++) {
        child_status[j] = 1;
    }

    // MAIN EVALUATION LOOP: Wait until each process has finished or timed out
    for (int j = 0; j < curr_batch_size; j++) {
        // char *current_exe_path = pairs[finished + j].executable_path;
        // int current_param = pairs[finished + j].parameter; VARIABLES NOT USED

        int status;
        // pid_t pid = waitpid(pids[j], &status, 0);

        // TODO: What if waitpid is interrupted by a signal?


        int exit_status = WEXITSTATUS(status);
        int exited = WIFEXITED(status);
        int signaled = WIFSIGNALED(status);

        // TODO: Check if the process finished normally, segfaulted, or timed out and update the 
        //       pairs array with the results. Use the macros defined in the enum in utils.h for 
        //       the status field of the pairs_t struct (e.g. CORRECT, INCORRECT, SEGFAULT, etc.)
        //       This should be the same as the evaluation in autograder.c, just updating `pairs` 
        //       instead of `results`.
        if (signaled) {
            status = SEGFAULT;
        } else if (exited) {
            if (exit_status) {
                status = CORRECT;
            } else {
                status = INCORRECT;
            }
        } else {
            status = STUCK_OR_INFINITE;
        }

        pairs[finished + j].executable_path = status;

        // Mark the process as finished
        child_status[j] = -1;
    }

    free(child_status);
}


// Send results for the current batch back to the autograder
void send_results(int msqid, long mtype, int finished) {
    // Format of message should be ("%s %d %d", executable_path, parameter, status)
    for (int i; i < curr_batch_size; i++){
        msgbuf_t m;
        m.mtype = mtype;
        sprintf(m.mtext, "%s %d %d", pairs[i].executable_path, pairs[i].parameter, pairs[i].status);
        msgsnd(msqid, (void *)&m, sizeof(m),0);
    }
   ;
}


// Send DONE message to autograder to indicate that the worker has finished testing
void send_done_msg(int msqid, long mtype) {
    for (int i; i < curr_batch_size; i++){
        msgbuf_t m;
        m.mtype = mtype;
        sprintf(m.mtext, "DONE");
        msgsnd(msqid, (void *)&m, sizeof(m),0);
    }
}


int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <msqid> <worker_id>\n", argv[0]);
        return 1;
    }

    int msqid = atoi(argv[1]);
    worker_id = atoi(argv[2]);

    // TODO: Receive initial message from autograder specifying the number of (executable, parameter) 
    // pairs that the worker will test (should just be an integer in the message body). (mtype = worker_id)
    msgbuf_t msg;
    if(msgrcv(msqid, &msg, MESSAGE_SIZE, worker_id, IPC_NOWAIT | MSG_NOERROR) == -1){
        printf("%d", errno);
    };

    // TODO: Parse message and set up pairs_t array
    int pairs_to_test;
    pairs_to_test = atoi(msg.mtext);
    pairs = malloc(sizeof(pairs_t) * pairs_to_test); //ALREADY DECLARED
    for (int i = 0; i < pairs_to_test; i++) { // Malloc for every executable name
        pairs[i].executable_path = malloc(MESSAGE_SIZE*sizeof(char));
    }// INCLUDED [i]

    // TODO: Receive (executable, parameter) pairs from autograder and store them in pairs_t array.
    //       Messages will have the format ("%s %d", executable_path, parameter). (mtype = worker_id)
    for (int i = 0; i < pairs_to_test; i++) {
        msgrcv(msqid, &msg, sizeof(msg.mtext), worker_id, 0);
        sscanf(msg.mtext, "%s %d", pairs[i].executable_path, &pairs[i].parameter);
    }

    // TODO: Send ACK message to mq_autograder after all pairs received (mtype = BROADCAST_MTYPE)
    msg.mtype = BROADCAST_MTYPE;
    memcpy(msg.mtext,  "ACK", sizeof("ACK")); // made clear
    if (msgsnd(msqid, &msg, sizeof(msg.mtext), 0) == -1) {
        perror("Error sending ACK signal to mq_autograder");
    }

    // TODO: Wait for SYNACK from autograder to start testing (mtype = BROADCAST_MTYPE).
    //       Be careful to account for the possibility of receiving ACK messages just sent.
    msgbuf_t synack_msg;
    while (1) {
        if (msgrcv(msqid, &synack_msg, sizeof(synack_msg), BROADCAST_MTYPE, MSG_NOERROR) == -1) { // included MSG_NOERROR so it runs
            perror("Error receiving SYNACK signal from mq_autograder");
            exit(1);//not sure
        } 
        else {
            if (strcmp(synack_msg.mtext, "SYNACK") == 0) {
                break; // We recieved exit, so break
            }
            // Received our own "ACK", so we need to send it back
            else if ((strcmp(synack_msg.mtext, "ACK") == 0)){
                msgsnd(msqid, &synack_msg, sizeof(synack_msg), 0); //changed sizeof()
            }
        }
    }
    // Run the pairs in batches of 8 and send results back to autograder
    for (int i = 0; i < pairs_to_test; i+= PAIRS_BATCH_SIZE) {
        int remaining = pairs_to_test - i;
        curr_batch_size = remaining < PAIRS_BATCH_SIZE ? remaining : PAIRS_BATCH_SIZE;
        pids = malloc(curr_batch_size * sizeof(pid_t));
        
        for (int j = 0; j < curr_batch_size; j++) {
            // TODO: Execute the student executable
            execute_solution(pairs[i + j].executable_path, pairs[i + j].parameter, j);
        }

        // TODO: Setup timer to determine if child process is stuck
        start_timer(TIMEOUT_SECS, timeout_handler);  // Implement this function (src/utils.c)

        // TODO: Wait for the batch to finish and check results
        monitor_and_evaluate_solutions(i);

        // TODO: Cancel the timer if all child processes have finished
        if (child_status == NULL) {
            cancel_timer();
        }

        // TODO: Send batch results (intermediate results) back to autograder
        send_results(msqid, worker_id, i);

        free(pids);
    }

    // TODO: Send DONE message to autograder to indicate that the worker has finished testing
    send_done_msg(msqid, worker_id);

    // Free the pairs_t array
    for (int i = 0; i < pairs_to_test; i++) {
        free(pairs[i].executable_path);
    }
    free(pairs); //free pids was already done above
}