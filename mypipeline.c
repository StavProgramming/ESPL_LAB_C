#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

int main(int argc, char **argv) {
    int p[2];
    pid_t pid1, pid2;

    if (pipe(p) == -1) {
        perror("pipe");
        exit(1);
    }

    fprintf(stderr, "(parent_process>forking...)\n");
    pid1 = fork();

    if (pid1 == 0) {
        // Child 1 (writer)
        fprintf(stderr, "(child1>redirecting stdout to the write end of the pipe...)\n");
        close(1); 
        dup(p[1]);
        close(p[1]);
        close(p[0]);

        char *cmd1[] = {"ls", "-lsa", NULL};
        fprintf(stderr, "(child1>going to execute cmd: ls -lsa)\n");
        execvp(cmd1[0], cmd1);
        perror("execvp child1");
        _exit(1);
    }

    fprintf(stderr, "(parent_process>created process with id: %d)\n", pid1);

    // Parent needs to close write end otherwise reader will hang
    fprintf(stderr, "(parent_process>closing the write end of the pipe...)\n");
    close(p[1]);

    fprintf(stderr, "(parent_process>forking...)\n");
    pid2 = fork();

    if (pid2 == 0) {
        // Child 2 (reader)
        fprintf(stderr, "(child2>redirecting stdin to the read end of the pipe...)\n");
        close(0);
        dup(p[0]);
        close(p[0]);

        char *cmd2[] = {"tail", "-n", "3", NULL};
        fprintf(stderr, "(child2>going to execute cmd: tail -n 3)\n");
        execvp(cmd2[0], cmd2);
        perror("execvp child2");
        _exit(1);
    }

    fprintf(stderr, "(parent_process>created process with id: %d)\n", pid2);

    fprintf(stderr, "(parent_process>closing the read end of the pipe...)\n");
    close(p[0]);

    fprintf(stderr, "(parent_process>waiting for child processes to terminate...)\n");
    waitpid(pid1, NULL, 0);
    waitpid(pid2, NULL, 0);

    fprintf(stderr, "(parent_process>exiting...)\n");
    return 0;
}