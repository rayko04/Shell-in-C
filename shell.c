#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>

char* readInput() {
    char* line = NULL;
    size_t bufsize = 0; 
    ssize_t characters;

    printf("myshell>");
    fflush(stdout);

    characters = getline(&line, &bufsize, stdin);
    if (characters == -1) { printf("\n"); return NULL; }//EOF ctrl-d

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
            perror("execvp failed.");
            exit(1);
        }
    }
    else if (pid > 0) {
        //parent
        waitpid(pid, 0, 0);
    }
    else {
        perror("Fork failed.");
        exit(1);
    }
}

int main(void) {

    do {
        char* line = readInput();
        if (line == NULL)   break;  //EOF
        char* argv[64];
        parse(line, argv);

        if(argv[0] == NULL) {free(line); continue; }
        forkAndExec(argv);
        
        free(line);
 
    } while (1);

    return 0;
}
