# Members:
Jose Porras, x500: porra027
Ethan Jossi, x500: jossi006
Rodrigo Bouroncle, x500: bouro004

# How to compile
The intermediate submission still does not compile, as the project is not finished. The parts implemented where tested using the Gradescope autograder.

# Tasks:
The tasks for this submission where divided and completed the following way.  
- Scoring function - Ethan 
- timeout_handler - Ethan
- Change 1 inside execute_solution() function - Rodrigo
- Change 2: - Jose
    - EXEC, same as p1
    - REDIR, 
    - PIPE

## Major changes needed within the project
This section refers to work that must be done for the final submission.  
- Template/Child now outputs to stdout, with autograder redirecting this to a file called "output/executable_name.parameter
- Passing the parameter to the template in several different ways:
    - Through Exec
    - Through STDIN
        - This will require creating files input/parameter.in
        - Redirecting STDIN for the child/template to read from this file
    - Through pipes between autograder and child
- Alarm detection for blocked/infinite processes
    - Kill the processes that are still running
    - Make sure to wait() so the processes are not zombies
- Passing executables and parameters for workers
    - First message is for setting up data structures
    - Then all workers initialize tasks and send confirmation to autograder
    - Workers run all executables, paramters and send result back to autograder
- Calculating the score of each student