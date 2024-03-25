# Members:
Jose Porras, x500: porra027
Ethan Jossi, x500: jossi006
Rodrigo Bouroncle, x500: bouro004

# How to compile
- Make sure to first run "make clean" to clear out all extraneaous files
- Then run "make (compile option) N=8"
    - Here N is the number of executables to create
    - Compile option is either exec, pipe, or redir.
- Now run either ./autograder or ./mq_autograder with the following parameters, in order:
    1. the executables directory (the solutions)
    2. The testing parameters to pass into the executables

# Task Breakdown:
The tasks for this submission where divided and completed the following way.  
- Functions inside util.c - Ethan 
- timeout_handler - Jose
- Change 1 - Rodrigo
- Change 2: - Jose
    - EXEC
    - REDIR
    - PIPE
- Monitor_and_evaluate_solutions() & main() - Ethan
- Change 6: scoring function() - Ethan
- Message queue implementation - Jose
    - worker.c
    - template.c
