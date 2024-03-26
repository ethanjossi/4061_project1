#include "utils.h"

pid_t *workers;          // Workers determined by batch size
int *worker_done;        // 1 for done, 0 for still running

// Stores the results of the autograder (see utils.h for details)
autograder_results_t *results;

int num_executables;      // Number of executables in test directory
int total_params;         // Total number of parameters to test - (argc - 2)
int num_workers;          // Number of workers to spawn


void launch_worker(int msqid, int pairs_per_worker, int worker_id) {
    
    pid_t pid = fork();

    // Child process
    if (pid == 0) {

        // TODO: exec() the worker program and pass it the message queue id and worker id.
        //       Use ./worker as the path to the worker program.
        char msqid_str[1024];
        sprintf(msqid_str, "%d", msqid);
        char worker_id_str[1024];
        sprintf(worker_id_str, "%d", worker_id);
        if (execl("./worker", "worker.c", msqid_str, worker_id_str,  (char *)NULL) == -1){
            perror("There was an error running one of the executables.");
            exit(EXIT_FAILURE);
        }
        perror("Failed to spawn worker");
        exit(1);
    } 
    // Parent process
    else if (pid > 0) {
        // TODO: Send the total number of pairs to worker via message queue (mtype = worker_id)
        char pairs_per_worker_str[MESSAGE_SIZE];

        sprintf(pairs_per_worker_str, "%d", pairs_per_worker);
        msgbuf_t m;
        m.mtype = worker_id;
        memcpy(m.mtext,  pairs_per_worker_str, sizeof(pairs_per_worker_str));
        if(msgsnd(msqid, (void *) &m, sizeof(m), 0) == -1) {
            perror("Message send fail");
            exit(EXIT_FAILURE);
        }
        // Store the worker's pid for monitoring
        workers[worker_id - 1] = pid;
    }
    // Fork failed 
    else {
        perror("Failed to fork worker");
        exit(1);
    }
}


// TODO: Receive ACK from all workers using message queue (mtype = BROADCAST_MTYPE)
void receive_ack_from_workers(int msqid, int num_workers) {
    msgbuf_t m;
    for (int i = 0; i < num_workers; i++) {
         // msg type
        if (msgrcv(msqid, &m, sizeof(m), BROADCAST_MTYPE, 0) == -1){
            perror("Message receive failure.\n"); 
        }
        if (strcmp(m.mtext,"ACK") ==0){
            continue;
        } else {
            fprintf(stderr, "Received unexpected message from worker message: %s\n", m.mtext);
        }
    }
}


// TODO: Send SYNACK to all workers using message queue (mtype = BROADCAST_MTYPE)
void send_synack_to_workers(int msqid, int num_workers) {
    for (int i = 0; i < num_workers; i++) {
        msgbuf_t m;
        m.mtype = BROADCAST_MTYPE;
        memcpy(m.mtext,  "SYNACK", sizeof("SYNACK"));
        // msg type
        if (msgsnd(msqid, &m, BROADCAST_MTYPE, 0) == -1){
            perror("Message send failure.\n");
        }
    }
}


// Wait for all workers to finish and collect their results from message queue
void wait_for_workers(int msqid, int pairs_to_test, char **argv_params) {
    
    int received = pairs_to_test;
    worker_done = malloc(num_workers * sizeof(int));
    for (int i = 0; i < num_workers; i++) {
        worker_done[i] = 0;
    }
    char sentence[1024];
    sprintf(sentence, "pairs_to_test = %d, received = %d", pairs_to_test, received);
    perror(sentence);
    while (received > 0) {
        for (int i = 0; i < num_workers; i++) {
            if (worker_done[i] == 1) {
                continue;
            }
            
            // Check if worker has finished
            pid_t retpid = waitpid(worker_done[i], NULL, WNOHANG);
            
            int msgflg;
            if (retpid > 0)
                // Worker has finished and still has messages to receive
                msgflg = 0;
            else if (retpid == 0)
                // Worker is still running -> receive intermediate results
                msgflg = IPC_NOWAIT;
            else {
                // Error
                perror("Failed to wait for child process");
                exit(1);
            }

            // TODO: Receive results from worker and store them in the results struct.
            //       If message is "DONE", set worker_done[i] to 1 and break out of loop.
            //       Messages will have the format ("%s %d %d", executable_path, parameter, status)
            //       so consider using sscanf() to parse the message.

            while (1) {

                msgbuf_t m;
                if (msgrcv(msqid, &m, sizeof(m.mtext), i+1, msgflg |MSG_NOERROR) == -1) {
                    if(errno == ENOMSG){
                        break;
                    }
                    perror("Message receive failure while waiting.\n");
                }
                // perror(m.mtext);
                if (strcmp(m.mtext, "DONE") == 0) {
                    worker_done[i] = 1;
                    break;
                } else {
                    int param;
                    int result;
                    char exec_name[255];
                    sscanf(m.mtext, "%s %d %d", exec_name, &param, &result);
                        // fprintf(stderr, "SUCCESS!!\n");
                     

                    for (int j = 0; j < num_executables; j++){
                        if (strcmp(results[j].exe_path, exec_name) == 0) {
                            for(int k = 0; k < total_params;  k++) {
                                int argv_param = atoi(argv_params[k]);
                                if(argv_param == param) {
                                    results[j].params_tested[k] = param;
                                    results[j].status[k] = result; 
                                    break;
                                }
                            }
                            break; 
                            //not done another case
                        }
                    }
                    received--;
                }
            }
        }
    }

    free(worker_done);
}


int main(int argc, char *argv[]) {
    if (argc < 3) {
        printf("Usage: %s <testdir> <p1> <p2> ... <pn>\n", argv[0]);
        return 1;
    }

    char *testdir = argv[1];
    total_params = argc - 2;

    char **executable_paths = get_student_executables(testdir, &num_executables);

    // Construct summary struct
    results = malloc(num_executables * sizeof(autograder_results_t));
    for (int i = 0; i < num_executables; i++) {
        results[i].exe_path = executable_paths[i];
        results[i].params_tested = malloc((total_params) * sizeof(int));
        results[i].status = malloc((total_params) * sizeof(int));
    }

    num_workers = get_batch_size();
    // Check if some workers won't be used -> don't spawn them
    if (num_workers > num_executables * total_params) {
        num_workers = num_executables * total_params;
    }
    workers = malloc(num_workers * sizeof(pid_t));

    // Create a unique key for message queue
    key_t key = IPC_PRIVATE;

    // TODO: Create a message queue
    int msqid;
    msqid = msgget(key, 0666 | IPC_CREAT);

    int num_pairs_to_test = num_executables * total_params;
    
    // Spawn workers and send them the total number of (executable, parameter) pairs they will test
    for (int i = 0; i < num_workers; i++) {
        int leftover = num_pairs_to_test % num_workers - i > 0 ? 1 : 0;
        int pairs_per_worker = num_pairs_to_test / num_workers + leftover;

        // TODO: Spawn worker and send it the number of pairs it will test via message queue
        launch_worker(msqid, pairs_per_worker, i + 1);
    }
    
    // Send (executable, parameter) pairs to workers
    int sent = 0;
    for (int i = 0; i < total_params; i++) {
        for (int j = 0; j < num_executables; j++) {
            
            long worker_id = sent % num_workers + 1;
            // TODO: Send (executable, parameter) pair to worker via message queue (mtype = worker_id)
            char task[1024];
            sprintf(task, "%s %s", executable_paths[j], argv[i+2]);
            msgbuf_t msg;
            msg.mtype = worker_id;
            memcpy(msg.mtext,  task, sizeof(task));
            
            if (msgsnd(msqid, (void *)&msg, sizeof(msg), 0) == -1){
                perror("Message send failure.\n");
            }
            sent++;
        }
    }
   
    // TODO: Wait for ACK from workers to tell all workers to start testing (synchronization)
    receive_ack_from_workers(msqid, num_workers);
    
    // TODO: Send message to workers to allow them to start testing
    send_synack_to_workers(msqid, num_workers);
    
    // TODO: Wait for all workers to finish and collect their results from message queue
    
    wait_for_workers(msqid, num_pairs_to_test, argv + 2);
    // TODO: Remove ALL output files (output/<executable>.<input>)
    for (int i = 0; i < num_executables; i++) {
        for (int j = 0; j < total_params; j++) {
            char out_file[MESSAGE_SIZE];
            char *exec_name = get_exe_name(results[i].exe_path);
            sprintf(out_file, "output/%s.%d", exec_name, results[i].params_tested[j]);
            if (unlink(out_file) != 0) {
                perror("Error removing output file");
            }
        }
    }

    write_results_to_file(results, num_executables, total_params);

    // You can use this to debug your scores function
    get_score("results.txt", results[0].exe_path);

    // Print each score to scores.txt
    write_scores_to_file(results, num_executables, "results.txt");

    // TODO: Remove the message queue
    if (msgctl(msqid, IPC_RMID, 0) == -1){
        perror("Remove of queue failure");
    }
    

    // Free the results struct and its fields
    for (int i = 0; i < num_executables; i++) {
        free(results[i].exe_path);
        free(results[i].params_tested);
        free(results[i].status); // CHECK THIS LATER
    }

    free(results);
    free(executable_paths);
    free(workers);
    
    return 0;
}