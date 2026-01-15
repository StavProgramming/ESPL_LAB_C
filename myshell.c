#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <linux/limits.h>
#include <fcntl.h>
#include <signal.h>
#include "LineParser.h"

#define MAX_IN 2048
#define MAX_HIST 10
#define TERM -1
#define RUN 1
#define SUSP 0

typedef struct process {
    cmdLine* cmd;
    pid_t pid;
    int status;
    struct process *next;
} process;

process* procs = NULL;
char* hist[MAX_HIST];
int h_count = 0;
int debug = 0;

void free_procs(process* list) {
    while (list) {
        process* tmp = list;
        list = list->next;
        freeCmdLines(tmp->cmd);
        free(tmp);
    }
}

void clean_hist() {
    for (int i = 0; i < h_count; i++) free(hist[i]);
}

void cleanup() {
    free_procs(procs);
    clean_hist();
}

void add_hist(const char* c) {
    if (h_count < MAX_HIST) {
        hist[h_count++] = strdup(c);
    } else {
        free(hist[0]);
        for (int i = 1; i < MAX_HIST; i++) hist[i-1] = hist[i];
        hist[MAX_HIST-1] = strdup(c);
    }
}

void show_hist() {
    for (int i = 0; i < h_count; i++) printf("%d: %s", i, hist[i]);
}

void add_proc(process** list, cmdLine* cmd, pid_t pid) {
    process* p = malloc(sizeof(process));
    p->cmd = cmd;
    p->pid = pid;
    p->status = RUN;
    p->next = *list;
    *list = p;
}

void update_list(process **list) {
    process* curr = *list;
    int s;
    while (curr) {
        pid_t ret = waitpid(curr->pid, &s, WNOHANG | WUNTRACED | WCONTINUED);
        if (ret == curr->pid) {
            if (WIFEXITED(s) || WIFSIGNALED(s)) curr->status = TERM;
            else if (WIFSTOPPED(s)) curr->status = SUSP;
            else if (WIFCONTINUED(s)) curr->status = RUN;
        } else if (ret == -1) {
            curr->status = TERM;
        }
        curr = curr->next;
    }
}

void print_procs(process** list) {
    update_list(list);
    printf("PID\tCommand\t\tSTATUS\n");
    process* curr = *list;
    process* prev = NULL;
    while (curr) {
        char* st = (curr->status == RUN) ? "Running" : (curr->status == SUSP) ? "Suspended" : "Terminated";
        printf("%d\t%s\t\t%s\n", curr->pid, curr->cmd->arguments[0], st);
        
        if (curr->status == TERM) {
            process* to_del = curr;
            if (!prev) *list = curr->next; 
            else prev->next = curr->next;
            curr = curr->next;
            freeCmdLines(to_del->cmd); 
            free(to_del);
        } else { 
            prev = curr; 
            curr = curr->next; 
        }
    }
}

void setup_redir(cmdLine *p) {
    if (p->inputRedirect) {
        int in = open(p->inputRedirect, O_RDONLY);
        if (in == -1) { perror("input open failed"); _exit(1); }
        dup2(in, STDIN_FILENO);
        close(in);
    }
    if (p->outputRedirect) {
        int out = open(p->outputRedirect, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (out == -1) { perror("output open failed"); _exit(1); }
        dup2(out, STDOUT_FILENO);
        close(out);
    }
}

void run_cmd(cmdLine *line) {
    if (line->next && line->outputRedirect) {
        fprintf(stderr, "Error: Redirection to file and pipe simultaneously\n");
        return;
    }
    if (line->next && line->next->inputRedirect) {
        fprintf(stderr, "Error: Redirection from file and pipe simultaneously\n");
        return;
    }

    // built-ins
    if (strcmp(line->arguments[0], "cd") == 0) {
        if (line->argCount > 1 && chdir(line->arguments[1]) == -1) perror("cd failed");
        freeCmdLines(line);
        return;
    }
    if (strcmp(line->arguments[0], "procs") == 0) { 
        print_procs(&procs); 
        freeCmdLines(line);
        return; 
    }
    if (strcmp(line->arguments[0], "history") == 0) { 
        show_hist(); 
        freeCmdLines(line);
        return; 
    }
    
    // custom signals
    if (strcmp(line->arguments[0], "zzzz") == 0 || strcmp(line->arguments[0], "kuku") == 0 || strcmp(line->arguments[0], "blast") == 0) {
        int sig = (line->arguments[0][0] == 'z') ? SIGSTOP : (line->arguments[0][0] == 'k') ? SIGCONT : SIGINT;
        if (line->argCount > 1) {
            pid_t pid = atoi(line->arguments[1]);
            if (kill(pid, sig) == -1) perror("kill failed");
        }
        freeCmdLines(line);
        return;
    }

    if (line->next) { // pipe handling
        int p_fd[2];
        if (pipe(p_fd) == -1) { perror("pipe"); return; }
        
        pid_t pid1 = fork();
        if (pid1 == 0) {
            dup2(p_fd[1], STDOUT_FILENO);
            close(p_fd[0]); close(p_fd[1]);
            setup_redir(line);
            execvp(line->arguments[0], line->arguments);
            perror("execvp"); _exit(1);
        }
        add_proc(&procs, line, pid1);

        pid_t pid2 = fork();
        if (pid2 == 0) {
            dup2(p_fd[0], STDIN_FILENO);
            close(p_fd[0]); close(p_fd[1]);
            setup_redir(line->next);
            execvp(line->next->arguments[0], line->next->arguments);
            perror("execvp"); _exit(1);
        }
        add_proc(&procs, line->next, pid2);

        close(p_fd[0]);
        close(p_fd[1]);

        if (line->blocking) waitpid(pid1, NULL, 0);
        if (line->next->blocking) waitpid(pid2, NULL, 0);
    } else {
        pid_t pid = fork();
        if (pid == 0) {
            setup_redir(line);
            execvp(line->arguments[0], line->arguments);
            perror("execvp"); _exit(1);
        }
        add_proc(&procs, line, pid);
        if (line->blocking) waitpid(pid, NULL, 0);
    }
}

int main(int argc, char **argv) {
    char buf[MAX_IN];
    for (int i = 1; i < argc; i++) if (strcmp(argv[i], "-d") == 0) debug = 1;

    while (1) {
        char cwd[PATH_MAX];
        if (getcwd(cwd, PATH_MAX)) printf("%s> ", cwd);

        if (!fgets(buf, MAX_IN, stdin)) break;
        if (strcmp(buf, "quit\n") == 0) break;

        // history invocation
        if (buf[0] == '!') {
            int i = (buf[1] == '!') ? h_count - 1 : atoi(&buf[1]);
            if (i >= 0 && i < h_count) {
                strcpy(buf, hist[i]);
                printf("%s", buf);
            } else {
                printf("No such history entry\n");
                continue;
            }
        }
        add_hist(buf);

        cmdLine *parsed = parseCmdLines(buf);
        if (parsed) run_cmd(parsed);
    }
    
    cleanup();
    return 0;
}