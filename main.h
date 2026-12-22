/*
 *	
 *	Name		:	Abhishek Shivalingappa Mudodagi
 *
 *	Date		:	22 / 12 / 2026
 *
 *	Description	:	Minishell Project :
 *					
 *				Steps :
 *		
 *				1. clear, '\n', '\t', starting spaces :
 *
 *				-> Clear the terminal and prompt is printed, accepts inputs from user.
 *				-> For '\n' => same prompt is displayed.
 *				-> If '\t' present in input entered by user, then error message will be printed.
 *				-> Spaces which are present at the start are removed.
 *
 *
 *				2. "PS1=" and spaces checking:
 *
 *				-> If "PS1=", then remaining part of the command is checked for space.
 *				-> If remaining part consists space, then its invalid command.
 *				-> If not "PS1=", then first word of the command is extracted and checking is done.
 *
 *
 *				3. External commands:
 *
 *				-> There are 152 external commands.
 *				-> External commands are extracted from "external.txt" file and then stored in 2d array.
 *				-> If extracted input command matches the extracted external command, then child process is created.
 *				-> Stored 1d array input command is converted to 2d array, since executing command using execvp() in child process.
 *				-> If pipe is present, then one or more child process will be created depending on number of pipes.
 *				-> If pipe present in start, end or more than one pipe is present one after another then error message is printed.
 *				-> "ls -l|wc" => without space before and after pipe also executes same as in original terminal.
 *				-> Also if multiple spaces are squeezed to one space.
 *
 *
 *				4. Internal commands:
 *					
 *				-> "cd", "pwd", "exit", "echo", "fg", "bg", "jobs", "clear" => these are 8 executable internal commands.
 *				-> If extracted input command matches the any one out of 8 internal commands, then that internal command is executed.
 *				-> For "cd" : 
 *					-> User entered command between spaces are squeezed to single spaces.
 *					-> If path entered after cd is correct then it executes else print error message.
 *				-> If "pwd" => then print present working directory path starting from /home.
 *				-> If "exit" => then exits then minishell terminal after freeing all allocated memory.
 *				-> For "echo" :
 *					-> User entered command between spaces are squeezed to single spaces.
 *					-> 1). "echo $$":
 *						-> Prints pid.
 *						-> And also prints sentences if present after "$$". 
 *					-> 2). "echo $?":
 *						-> Prints exit status.
 *						-> And also prints sentence if present after "$?".
 *					-> 3). "echo $SHELL":
 *						-> Prints path of the current shell.
 *						-> If after "$SHELL" => space => sentence is present, then along with path that sentence also printed.
 *						-> If after "$SHELL" => without space sentence is present, then new line is printed same as original.
 *						-> Else if none of above is true, then prints sentences after "echo".
 *				-> For "fg" :
 *					-> If jobs is not present, then error message is printed.
 *					-> If jobs is present, then sends "SIGCONT" signal to the last stopped process using its pid.
 *					-> Then waits for that process to terminate.
 *					-> Then if exited normally or if terminated by signal, then last stopped procces is removed from jobs.
 *					-> And if stopped, then that process details is stored in list and stopped message is printed.
 *					-> And that process is added to jobs.
 *				-> For "bg" :
 *					-> If jobs is not present, then error message is printed.
 *					-> If jobs is present, then "SIGCHLD" is registered.
 *					-> Then sends "SIGCONT" signal to the last stopped process using its pid.
 *					-> Then prints last stopped process details and then last stopped process is removed from jobs.
 *				-> If "jobs" : 
 *					-> If jobs are not present, then nothing is printed.
 *					-> Else if jobs are present stopped processes are printed from first stopped to last stopped process.
 *				-> If "clear":
 *					-> User entered command between spaces are squeezed to single spaces.
 *					-> If no other than "clear" or spaces is present, then terminal is cleared.
 *					-> Else prints error message.  
 *
 *				
 *				5. Signals:
 *					1). "SIGINT" (ctrl + c) :
 *						-> If pid is zero, then prints prompt else if pid is greater than zero prints new line. 
 *					2). "SISTSTP" (ctrl + z) :
 *						-> If pid is zero, then prints prompt else if pid > 0 then creates jobs and prints stopped message.	
 * 					3). "SIGCHLD" :
 *						-> Waits for process to terminated and then restores action of the signal to default.
 *						
 *
 *				-> If any invalid command, then prints error message.  					
 *
 *					
 */




#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdio_ext.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
 

// Macro's

#define BUILTIN		1
#define EXTERNAL	2
#define NO_COMMAND  3

#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_CYAN    "\x1b[36m"
#define ANSI_COLOR_RESET   "\x1b[0m"


// structure for single linked list.

typedef struct node
{
	char cmd[50];
	int pid;
	int stop_count;
	struct node *link;
}Slist;



// function prototypes.

void extract_external_commands(char **external_commands);
void scan_input(char *prompt, char *input_string, char **ext, char **builtins);
void remove_spaces_from_start(char *str);
char *get_command(char *input_string);
int check_command_type(char *command, char **ext, char **builtins);
void execute_external_commands(char *input_string);
void implement_n_pipe(int *pipefd);
void execute_internal_commands(char *cmd, char *input_string, char **ext);
void squeeze_input_string_space(char *str);
void echo(char *input_string);
void signal_handler(int signum);
int insert_first_to_list();
void delete_first_of_list();
void print_list();
void print_list_using_recursion(Slist *temp);


#endif
