#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <linux/limits.h>
#include <fcntl.h>

struct Command {
    char* argv[64];
    char* output_file;
    char* input_file;
    int append;
};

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

int isOperator(const char *token) {
    if (token == NULL)
        return 0;

    return strcmp(token, "<")  == 0 ||
           strcmp(token, ">")  == 0 ||
           strcmp(token, ">>") == 0 ||
           strcmp(token, "|")  == 0;
}

int parse(char* line, struct Command* cmd) {
    
    char* token = strtok(line, " \t\n");

    int i = 0;
    while (token != NULL) {
        //output redirection
        if (strcmp(token, ">") == 0) {
            //multiple output redirections
            if (cmd->output_file != NULL) {printf("multiple output redirection.\n"); return 1;}
            token = strtok(NULL, " \t\n");

            if (token == NULL) {
                printf("syntax error: expected filename.\n");
                return 1;
            }
            if (isOperator(token)) {
                printf("syntax error: expected filename.\n");
                return 1;
            }
            cmd->output_file = token;

            printf("Output redirected to: %s\n", cmd->output_file);
        }
        //input redirection
        else if(strcmp(token, "<") == 0) {
            //multiple input redirections
            if (cmd->input_file != NULL) {printf("multiple input redirection.\n"); return 1;}
            token = strtok(NULL, " \t\n");
            
            if (token == NULL) {
                printf("syntax error: expected filename.\n");
                return 1;
            }
            if (isOperator(token)) {
                printf("syntax error: expected filename.\n");
                return 1;
            }
            cmd->input_file = token;

            printf("Input redirected to: %s\n", cmd->input_file);
        }
        //append redirection
        else if (strcmp(token, ">>") == 0) {
            //multiple output redirections
            if (cmd->output_file != NULL) {printf("multiple output redirection.\n"); return 1;}
            token = strtok(NULL, " \t\n");
            
            if (token == NULL) {
                printf("syntax error: expected filename.\n");
                return 1;
            }
            if (isOperator(token)) {
                printf("invalid syntax: expected filename.\n");
                return 1;
            }
            cmd->output_file = token;
            cmd->append = 1;

            printf("Output redirected to: %s\n", cmd->output_file);
        }

        else {
            cmd->argv[i] = token;
            i++;
        }

        token = strtok(NULL, " \t\n");
    }

    cmd->argv[i] = NULL;
    return 0;
}

void writeToFile(struct Command* cmd) {
    int fd;
    if (cmd->append == 1)
        fd = open(cmd->output_file, O_WRONLY | O_CREAT | O_APPEND, 0644);
    else
        fd = open(cmd->output_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1)   {perror("open");    exit(1);}
    
    if (dup2(fd, 1) == -1) {perror("dup2");     exit(1);}
    if (close(fd) == -1)    {perror("close"); exit(1);}
}

void readFromFile(struct Command* cmd) {
    int fd = open(cmd->input_file, O_RDONLY);
    if (fd == -1) {perror("open");  exit(1);}

    if (dup2(fd, 0) == -1) {perror("dup2"); exit(1);}
    if (close(fd) == -1)    {perror("close");   exit(1);}
}

void forkAndExec(struct Command* cmd) {
    pid_t pid = fork();

    if (pid == 0) {
        //child
        if (cmd->input_file)    readFromFile(cmd);
        if (cmd->output_file)   writeToFile(cmd);

        if (execvp(cmd->argv[0], cmd->argv) == -1) {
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

void execCmd(struct Command* cmd) {

    if (strcmp(cmd->argv[0], "exit") == 0) {
        exit(EXIT_SUCCESS);
    }
    else if (strcmp(cmd->argv[0], "pwd") == 0) {
        char cwd[PATH_MAX];
        
        if (getcwd(cwd, sizeof(cwd)) != NULL)
            printf("%s\n", cwd);
        else
            perror("getcwd");
    }
    else if (strcmp(cmd->argv[0], "cd") == 0) {
        const char* path;
        if (cmd->argv[1] == NULL)
            path = getenv("HOME");
        else 
            path = cmd->argv[1]; 

        if (path == NULL || chdir(path) != 0) {
            perror("chdir");
        }
    }
    else 
        forkAndExec(cmd);
}

int main(void) {

    do {
        char* line = readInput();

        //EOF
        if (line == NULL)   break; 

        struct Command cmd = {0};   //initialize  to NULL/0  
        if (parse(line, &cmd) == 1) { free(line); continue; }

        if(cmd.argv[0] == NULL) {free(line); continue; }
        execCmd(&cmd);

        //allocated by getline
        free(line); 
 
    } while (1);

    return 0;
}
