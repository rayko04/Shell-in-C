#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <linux/limits.h>

char* readInput() {
    char* line = NULL;
    size_t bufsize = 0; 
    ssize_t characters;

    printf("myshell>");
    fflush(stdout);

    // getline allocates on heap so must free.
    characters = getline(&line, &bufsize, stdin);   

    //EOF ctrl-d
    if (characters == -1) { printf("\n"); return NULL; }

    return line;
}

void parse(char* line, char** argv) {
    
    char* token = strtok(line, " \t\n");
    
    int i = 0;
    while (token != NULL) {
        argv[i] = token;
        token = strtok(NULL, " \t\n");

        i++;
    }
 
    argv[i] = NULL;
}

void forkAndExec(char** argv) {
    pid_t pid = fork();

    if (pid == 0) {
        //child
        if (execvp(argv[0], argv) == -1) {
            perror("execvp");
            exit(1);
        }
    }
    else if (pid > 0) {
        //parent
        waitpid(pid, 0, 0);
    }
    else {
        perror("fork");
        exit(EXIT_FAILURE);
    }
}

void execCmd(char** argv) {

    if (strcmp(argv[0], "exit") == 0) {
        exit(EXIT_SUCCESS);
    }
    else if (strcmp(argv[0], "pwd") == 0) {
        char cwd[PATH_MAX];
        
        if (getcwd(cwd, sizeof(cwd)) != NULL)
            printf("%s\n", cwd);
        else
            perror("getcwd");
    }
    else if (strcmp(argv[0], "cd") == 0) {
        const char* path;
        if (argv[1] == NULL)
            path = getenv("HOME");
        else 
            path = argv[1]; 

        if (path == NULL || chdir(path) != 0) {
            perror("chdir");
        }
    }
    else 
        forkAndExec(argv);
}

int main(void) {

    do {
        char* line = readInput();

        //EOF
        if (line == NULL)   break; 

        char* argv[64];
        parse(line, argv);

        if(argv[0] == NULL) {free(line); continue; }
        execCmd(argv);

        //allocated by getline
        free(line); 
 
    } while (1);

    return 0;
}
