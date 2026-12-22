/*
 *
 *      Name            :       Abhishek Shivalingappa Mudodagi
 *
 *      Date            :       22 / 12 / 2026
 *
 *      Description     :       Minishell Project :
 *
 *                              Steps :
 *
 *                              1. clear, '\n', '\t', starting spaces :
 *
 *                              -> Clear the terminal and prompt is printed, accepts inputs from user.
 *                              -> For '\n' => same prompt is displayed.
 *                              -> If '\t' present in input entered by user, then error message will be printed.
 *                              -> Spaces which are present at the start are removed.
 *
 *
 *                              2. "PS1=" and spaces checking:
 *
 *                              -> If "PS1=", then remaining part of the command is checked for space.
 *                              -> If remaining part consists space, then its invalid command.
 *                              -> If not "PS1=", then first word of the command is extracted and checking is done.
 *
 *
 *                              3. External commands:
 *
 *                              -> There are 152 external commands.
 *                              -> External commands are extracted from "external.txt" file and then stored in 2d array.
 *                              -> If extracted input command matches the extracted external command, then child process is created.
 *                              -> Stored 1d array input command is converted to 2d array, since executing command using execvp() in child process.
 *                              -> If pipe is present, then one or more child process will be created depending on number of pipes.
 *                              -> If pipe present in start, end or more than one pipe is present one after another then error message is printed.
 *                              -> "ls -l|wc" => without space before and after pipe also executes same as in original terminal.
 *                              -> Also if multiple spaces are squeezed to one space.
 *
 *
 *                              4. Internal commands:
 *
 *                              -> "cd", "pwd", "exit", "echo", "fg", "bg", "jobs", "clear" => these are 8 executable internal commands.
 *                              -> If extracted input command matches the any one out of 8 internal commands, then that internal command is executed.
 *                              -> For "cd" :
 *                                      -> User entered command between spaces are squeezed to single spaces.
 *                                      -> If path entered after cd is correct then it executes else print error message.
 *                              -> If "pwd" => then print present working directory path starting from /home.
 *                              -> If "exit" => then exits then minishell terminal after freeing all allocated memory.
 *                              -> For "echo" :
 *                                      -> User entered command between spaces are squeezed to single spaces.
 *                                      -> 1). "echo $$":
 *                                              -> Prints pid.
 *                                              -> And also prints sentences if present after "$$".
 *                                      -> 2). "echo $?":
 *                                              -> Prints exit status.
 *                                              -> And also prints sentence if present after "$?".
 *                                      -> 3). "echo $SHELL":
 *                                              -> Prints path of the current shell.
 *                                              -> If after "$SHELL" => space => sentence is present, then along with path that sentence also printed.
 *                                              -> If after "$SHELL" => without space sentence is present, then new line is printed same as original.
 *                                              -> Else if none of above is true, then prints sentences after "echo".
 *                              -> For "fg" :
 *                                      -> If jobs is not present, then error message is printed.
 *                                      -> If jobs is present, then sends "SIGCONT" signal to the last stopped process using its pid.
 *                                      -> Then waits for that process to terminate.
 *                                      -> Then if exited normally or if terminated by signal, then last stopped procces is removed from jobs.
 *                                      -> And if stopped, then that process details is stored in list and stopped message is printed.
 *                                      -> And that process is added to jobs.
 *                              -> For "bg" :
 *                                      -> If jobs is not present, then error message is printed.
 *                                      -> If jobs is present, then "SIGCHLD" is registered.
 *                                      -> Then sends "SIGCONT" signal to the last stopped process using its pid.
 *                                      -> Then prints last stopped process details and then last stopped process is removed from jobs.
 *                              -> If "jobs" :
 *                                      -> If jobs are not present, then nothing is printed.
 *                                      -> Else if jobs are present stopped processes are printed from first stopped to last stopped process.
 *                              -> If "clear":
 *                                      -> User entered command between spaces are squeezed to single spaces.
 *                                      -> If no other than "clear" or spaces is present, then terminal is cleared.
 *                                      -> Else prints error message.
 *
 *
 *                              5. Signals:
 *                                      1). "SIGINT" (ctrl + c) :
 *                                              -> If pid is zero, then prints prompt else if pid is greater than zero prints new line.
 *                                      2). "SISTSTP" (ctrl + z) :
 *                                              -> If pid is zero, then prints prompt else if pid > 0 then creates jobs and prints stopped message.
 *                                      3). "SIGCHLD" :
 *                                              -> Waits for process to terminated and then restores action of the signal to default.
 *
 *
 *                              -> If any invalid command, then prints error message.
 *
 *
 */







#include "main.h"


// global variables.

pid_t pid = 0;
int status = 0;
char *args[50];
int len;
int ind[50];
int pipe_present = 0;
int invalid_pipe = 0;
Slist *head = NULL;
int stop_count = 0;
char *prompt_sig;
char *inp_str_sig;


// scan_input function definition.

void scan_input(char *prompt, char *input_string, char **ext, char **builtins)
{
	// clear terminal.
	system("clear");

	// prompt and input string address is copied.
	prompt_sig = prompt;
	inp_str_sig = input_string;
	
	// SIGINT and SIGTSTP signals are registered.
	signal(SIGINT, signal_handler);
	signal(SIGTSTP, signal_handler);

        while(1)
        {
		pid = 0;

		// prints prompt.
		printf("%s", ANSI_COLOR_GREEN);
       		printf("%s", prompt);
       		printf("%s", ANSI_COLOR_RESET);
		
		// clear input string memory.
		bzero(input_string, sizeof(input_string));

		// input from user and return value is stored in ret.
		int ret = scanf("%[^\n]", input_string);

		// forces prompt to appear in stdin.
       		fflush(stdin);
		
		// reads single character from stdin and return it.
		getchar();


		// if user entered '\n', then continue.
		if(ret == 0)
		{
			continue;
		}

		// if user entered tab('\t'), then print error and continue.
		if(strstr(input_string, "\t") != NULL)
		{
			perror("\'\\t\' is invalid command");
			continue;
		}
		
		// remove space from start function is called.
		remove_spaces_from_start(input_string);

		// to check "PS1=" or not.
                char st[4] = "PS1=";
                int i = 0;
                int st_flag = 0;
                while(i < 4)
                {
                        if(input_string[i] != st[i])
                        {
                                st_flag = 1;
                                break;
                        }
                        i++;
                }

		// if "PS1=", then check for space.
                if(st_flag == 0)
                {
                        while(input_string[i] != '\0')
                        {
                                if(input_string[i] == ' ' || input_string[i] == '\t')
                                {
                                        st_flag = 1;
                                        break;
                                }
                                i++;
                        }

			// if space is present after "PS1=", then print error else change default prompt to new user entered prompt.
                        if(st_flag == 1)
                        {
                                perror("Invalid Input");
                        }
                        else
                        {
                                strcpy(prompt, input_string + 4);
                        }
                }
		else	// if not "PS1=", then check if its external,internal or invalid command.
		{	
			// get command function is called.
			char *cmd = get_command(input_string);

			int ret;
			// check command type function is called.
			ret = check_command_type(cmd, ext, builtins);

			if(ret == BUILTIN)		// if builtin command.
			{
				// execute internal commands function is called. 
				execute_internal_commands(cmd, input_string, ext);
			}
			else if(ret == EXTERNAL)	// if external command.
                        {
				// execute external commands function is called.
                                execute_external_commands(input_string);
				// pipe fd declared.
                                int pipefd[2];
				// implement n pipe function is called.
                                implement_n_pipe(pipefd);
                        }
			else if(ret == NO_COMMAND)	// if invalid command.
			{
				printf("Invalid command passed.\n");
			}
			
			// if external command type, then free allocated 2d array - args.
			if(ret == 2)
			{
				for(int i = 0; i < 50; i++)
				{
					free(args[i]);
				}
			}
			// free 1d string - cmd.
			free(cmd);
		}
        }
}


// get command function definition.
char *get_command(char *input_string)
{
	int i = 0;
	
	// memory allocated.
	char *command = malloc(20 * sizeof(char));
	
	// getting first word of input string.
	while(input_string[i] != ' ' && input_string[i] != '\0')
	{
		command[i] = input_string[i];
		i++;
	}
	command[i] = '\0';
	
	// return command address.
	return command;
}


// check command type function definition.
int check_command_type(char *command, char **ext, char **builtins)
{
	int i = 0;

	// checking if builtin commands.
        while(builtins[i] != NULL)
        {
                if(strcmp(builtins[i], command) == 0)
                {
                        return BUILTIN;
                }
                i++;
        }

	// checking if external commands.
	for(int i = 0; i < 152; i++)
	{
		if(strcmp(ext[i], command) == 0)
		{
			return EXTERNAL;
		}	
	}
	
	// if no command matches.
	return NO_COMMAND;	
}


// extract external commands function definition.
void extract_external_commands(char **external_commands)
{
	// open file "external.txt" in read mode.
	FILE *fp = fopen("external.txt", "r");
	// if file not open, print error.
        if(fp == NULL)
        {
                perror("Error opening external.txt file in read mode");
        }
	else	// if file opened.
	{
        	char buf_cmd[30];
		// store commands in the file as 2d array. 
        	for(int i = 0; i < 152; i++)
        	{
        	        fscanf(fp, "%[^\n]\n", buf_cmd);
        	        external_commands[i] = malloc(sizeof(buf_cmd) * sizeof(char));
        	        strcpy(external_commands[i], buf_cmd);
        	}
	
		// at end of the 2d array stored null address indicated the end of 2d array.
	        external_commands[152] = NULL;
	}
}



// execute external commands function definition.
void execute_external_commands(char *input_string)
{
	char temp[20];
	// input string copied to temperory string.
	strcpy(temp, input_string);

	// string length of temp with null character size of memory is allocated.
	int temp_len = strlen(temp) + 1;
	for(int i = 0; i < 50; i++)
	{
		args[i] = malloc(temp_len * sizeof(char));
	}

	int i = 0;
	int j = 0;
	int k = 0;
	len = 0;
	ind[len++] = 0;
	int flag = 0;
	int pipe_count = 0;
	pipe_present = 0;
	invalid_pipe = 0;
	while(1)
	{
		if(temp[i] == ' ')		// if space.
		{
			flag = 1;
		}
		else if(temp[i] == '|')		// if pipe.
		{
			if(temp[i + 1] != '\0' && i != 0) 	// if pipe is not in first or last.
			{
				if(flag == 1)		// if before space.
				{
					flag = 0;
				}
				if(args[j] != NULL)	// if args of j is not null address.
				{
					args[j][k] = '\0';
					k = 0;
				}
				if(pipe_count == 1)	// if one pipe is present right after another pipe.  
				{
					invalid_pipe = 1;
					break;
				}
				args[++j] = NULL;
				pipe_count = 1;
				pipe_present = 1;
			}
			else				// if pipe is in first or last.
			{
				invalid_pipe = 1;
				break;
			}
		}
		else if(temp[i] != '\0')		// not null character.
		{
			if(flag == 1 || pipe_count == 1)	// if space or pipe before.
			{
				if(args[j] != NULL)		// if args of j is not null address.
				{
					args[j][k] = '\0';
				}
				j++;
				if(pipe_count == 1)		// if pipe is present before.
				{
					ind[len++] = j;
				}
				k = 0;
				flag = 0;
				pipe_count = 0;
			}
			args[j][k++] = temp[i];
		}
		else if(temp[i] == '\0')			// if its null character or end of the string.
		{
			if(pipe_count == 1)			// if before pipe is present.
			{
				invalid_pipe = 1;
			}
			if(args[j] != NULL)			// if args of j is not null address.
			{
				args[j][k] = '\0';
			}
			args[++j] = NULL;
			break;
		}
		i++;
	}
}



// implement n pipe function definition.
void implement_n_pipe(int *pipefd)
{
	for(int i = 0; i < len; i++)
	{
		// pipe is created.
		if(pipe(pipefd) == -1)
        	{
         		perror("pipe");
        	}
        	else
        	{
			// child process is created.
			pid = fork();
        		if(pid > 0)	// parent.
        		{
				int backupstdin;
				if(pipe_present == 1)
				{
					// not executed for last loop.
					if(i != (len - 1))        
                			{
						// only executed for first loop.
						if(i == 0)
						{
							backupstdin = dup(0);
						}
                    				dup2(pipefd[0], 0);     
                    				
						close(pipefd[0]);       
                    				close(pipefd[1]);      
                			}
				}
				// waiting for child to terminate.
        		   	pid = waitpid(pid, &status, WUNTRACED);

				// only executed for last loop.
				if(i == (len - 1))
				{
					dup2(backupstdin, 0);
				}
        		}
        		else if(pid == 0)	// child.
        		{
        	 		if(invalid_pipe == 1)		// if invalid pipe command.
        	        	{
                		  	printf("Invalid pipe argument.\n");
               			}
                		else if(pipe_present == 0)	// if pipe not present.
                		{
                 			execvp(args[ind[i]], &args[ind[i]]);
					perror("Invalid command : execvp");
                		}
                		else if(pipe_present == 1)	// if pipe present.
                		{
					int backupstdout;
					// not executed for last loop.
					if(i != (len - 1))        
                			{
						// only executed for first loop.
						if(i == 0)
						{
							backupstdout = dup(1);
						}
                    				close(pipefd[0]);                  

                    				dup2(pipefd[1], 1);              
                			}
					// execvp() funtion executed.
					execvp(args[ind[i]], &args[ind[i]]);

					// only executed for last loop.
					if(i == (len - 1))
					{
						dup2(backupstdout, 1);
						close(pipefd[1]);
					}
					// if command passed to execvp() function is wrong, then prints error message.
					perror("Invalid command : execvp");
                		}
                		exit(0);
    			}
        		else	// fork failed. 
        		{
         			perror("fork");
        		}
		}
	}
}



// execute internal commands function definition.
void execute_internal_commands(char *cmd, char *input_string, char **ext)
{
 	if(strcmp(cmd, "cd") == 0) 	// if command is cd.
        {
		// squeeze input string function is called.
       		squeeze_input_string_space(input_string);

		// if valid executes else prints error message.
                if(chdir(input_string + 3) == -1)
                {
                  	perror("Invalid path");
               	}
       	}
        else if(strcmp(cmd, "pwd") == 0)	// if command is pwd.
        {
           	char cwd[100];
		// prints present working directory if valid else prints error.
              	if(getcwd(cwd, sizeof(cwd)) != NULL)
                {
                  	printf("%s\n", cwd);
               	}
                else
                {
                   	perror("getcwd() error");
                }
       	}
        else if(strcmp(cmd, "exit") == 0)	// if command is exit.
        {
		// free's all allocated memory.
		for(int i = 0; i < 152; i++)
        	{
                	free(ext[i]);
        	}
		free(cmd);

		// exits the minishell terminal.
         	exit(0);
        }
        else if(strcmp(cmd, "echo") == 0)	// if command is echo.
        {
		// squeeze input string function is called.
           	squeeze_input_string_space(input_string);
		
		// echo function is called.
		echo(input_string);
	}
        else if(strcmp(cmd, "fg") == 0)		// if command is fg.
        {
		if(head == NULL)		// if jobs not present.
		{
			printf("-bash: fg: current: no such job\n");
		}
		else				// if jobs present.
		{
			// sends SIGCONT signal to last stopped process.
			kill(head->pid, SIGCONT);

			// prints stopped last process command.
			printf("%s\n", head->cmd);

			// waiting for child to terminate.
			waitpid(head->pid, &status, WUNTRACED);

			// if exited normally or exited by signal.
			if(WIFEXITED(status) || WIFSIGNALED(status))
			{
				// delete first of list function is called.
				delete_first_of_list();
			}
			else if(WIFSTOPPED(status))	// if stopped before exiting, prints stopped message.
			{
				printf("[%d]+ Stopped\t\t%s\n",head->stop_count, head->cmd);
				fflush(stdout);
			}
		}	
        }
        else if(strcmp(cmd, "bg") == 0)		// if command is bg.
        {
		if(head == NULL)		// if jobs not present.
		{
			printf("-bash: bg: current: no such job\n");
		}
		else				// if jobs present.
		{
			// SIGCHLD signal is registered.
			signal(SIGCHLD, signal_handler);

			// send SIGCONT signal to last stopped process.
			kill(head->pid, SIGCONT);

			// prints last stopped process details. 
			printf("[%d]+ %s &\n", head->stop_count, head->cmd);

			// delete first of list function is called.
			delete_first_of_list();	
		}
        }
        else if(strcmp(cmd, "jobs") == 0)	// if command is jobs.
        {
		// print list function is called.
		print_list();			
        }
        else if(strcmp(cmd, "clear") == 0)	// if command is clear.
        {
		// squeeze input string function is called.
		squeeze_input_string_space(input_string);

		// if valid clear the terminal else print error message.
               	if(strcmp(input_string, "clear") == 0)
            	{
                   	system("clear");
               	}
		else
		{
			printf("Invalid builtin command\n");
		}
        }
	else	// if not valid builtin command.
	{
		printf("Invalid builtin command\n");
	}
}



// squeeze input string function is called.
void squeeze_input_string_space(char *str)
{
	int i = 0;
	int first;
	int last;
	int sp_flag = 0;
	int sp_count = 0;
	while(str[i] != '\0')
	{
		if(str[i] == ' ')	// if space.
		{
			if(sp_flag == 0)	// if space is not present before.
			{
				first = i;
				sp_flag = 1;
			}
			sp_count++;		
		}
		else			// if not space.
		{
			if(sp_flag == 1 && sp_count > 1)	// if space is present before and space count is more than zero.
			{
				last = i;
				int k = first + 1;
				while(str[last] != '\0')
				{
					str[k] = str[last];
					last++;
					k++;
				}
				str[k] = '\0';
				i = first;
			}
			sp_flag = 0;
			sp_count = 0;
		}
		i++;
	}	
	if(sp_flag == 1 && sp_count != 0)	// if space is present and space count is not zero.
	{
		str[first] = '\0';
	}
}



// echo function definition.
void echo(char *input_string)
{
	if(strncmp(input_string, "echo $$", 7) == 0)	// if command is echo $$.
        {
		// get pid.
        	pid_t echo_dol_dol_pid = getpid();
		// print pid.
                printf("%d", echo_dol_dol_pid);

		// if extra sentence is present.
                int e_1 = strlen(input_string);
                if(e_1 > 7)
                {
                   	printf("%s\n", input_string + 7);
                }
                else
                {
                    	printf("\n");
                }
      	}
        else if(strncmp(input_string, "echo $?", 7) == 0)	// if command is echo $?.
        {
          	if(WEXITSTATUS(status))		// if exited normally.
                {
                  	printf("%d", WEXITSTATUS(status));
                }
                else				// if not exited normally.
                {
                    	printf("%d", status);
                }

		// if extra sentence is present.
               	int e_2 = strlen(input_string);
                if(e_2 > 7)
                {
                    	printf("%s\n", input_string + 7);
                }
                else
                {
                 	printf("\n");
                }
     	}
        else if(strncmp(input_string, "echo $SHELL\0", 12) == 0 || strncmp(input_string, "echo $SHELL ", 12) == 0)	// if command is echo $SHELL.
        {
		// get shell path.
          	char *path = getenv("SHELL");
	
                if(path != NULL) 	// if shell path is not null.
                {
                  	printf("%s", path);
                }
               	else			// if no shell path.
                {
                  	perror("Environment variable not set");
                }

		// if extra sentence is present.
               	int e_2 = strlen(input_string);
                if(e_2 > 11 && path != NULL)
                {
                   	printf("%s\n", input_string + 11);
                }
                else
                {
                   	printf("\n");
                }
    	}
        else if(strncmp(input_string, "echo $SHELL", 11) == 0)		// if after echo $SHELL there is no space, then new line is printed.
        {
         	printf("\n");
	}
	else								// if none of the above commands.
	{
		printf("%s\n", input_string + 5);	
	}
}



// signal handler function definition.
void signal_handler(int signum)
{
	// if SIGINT.
	if(signum == SIGINT)
	{
		if(pid == 0)	// pid is zero.
		{
			if(strlen(inp_str_sig) == 0)
			{
				printf("%s", ANSI_COLOR_GREEN);
				printf("\n%s", prompt_sig);	
                		printf("%s", ANSI_COLOR_RESET);
				fflush(stdout);
			}
			else
			{
				printf("\n");
			}
		}
		else if(pid > 0)	// pid is greater than zero.
		{
			printf("\n");
		}
	}

	// if SIGTSTP.
	if(signum == SIGTSTP)
	{
		if(pid == 0)	// pid is zero.
		{
			if(strlen(inp_str_sig) == 0)
			{
				printf("%s", ANSI_COLOR_GREEN);
				printf("\n%s", prompt_sig);	
                		printf("%s", ANSI_COLOR_RESET);
				fflush(stdout);
			}
			else
			{
				printf("\n");
			}
		}
		else if(pid > 0)	// pid is greater than zero.
		{
			// insert first to list function is called.
			insert_first_to_list();
			printf("\n[%d]+ Stopped\t\t%s\n", head->stop_count, head->cmd);
			fflush(stdout);
		}
	}

	// if SIGCHLD.
	if(signum == SIGCHLD)
	{
		// wait for child to terminate.
		waitpid(-1, &status, WNOHANG);
		// restore the signal action to default.
		signal(SIGCHLD, SIG_DFL);
	}
}


// insertt first to list function definition.
int insert_first_to_list()
{
	// memory allocation
	Slist *new = malloc(sizeof(Slist));
	// if memory not allocated.
	if(new == NULL)
	{
		return -1;
	}

	new->pid = pid;
	strcpy(new->cmd, inp_str_sig);
	new->link = NULL;

	if(head == NULL)	// jobs is empty.
	{
		stop_count = 0;
		new->stop_count = ++stop_count;
		head = new;
	}
	else			// jobs not empty.
	{
		new->stop_count = ++stop_count;
		Slist *temp = head;
		head = new;
		new->link = temp;
	}

	return 0;
}


// delete first of list function definition.
void delete_first_of_list()
{
	if(head == NULL)	// if no jobs, then return void.
	{
		return;
	}

	if(head->link == NULL)	// if one jobs is present.
	{
		free(head);
		head = NULL;
	}

	if(head != NULL)	// if more than one jobs is present.
	{
		Slist *temp = head;
		head = head->link;
		free(temp);
		stop_count--;
	}
}


// print list function definition.
void print_list()
{
	Slist *temp = head;
	
	// print list using recursion function is called.
	print_list_using_recursion(temp);
}


// print list using recursion function definition.
void print_list_using_recursion(Slist *temp)
{
	if(temp == NULL)	// if no jobs is present return void.
        {
		return;
	}

	// print list using recursion function is called.
	print_list_using_recursion(temp->link);	// recursion is done.

	
	if(temp->stop_count == (stop_count - 1))	// if last but one jobs.
        {
         	printf("[%d]- Stopped\t\t%s\n", temp->stop_count, temp->cmd);
       	}
       	else if(temp->stop_count == stop_count)		// if last jobs.
        {
        	printf("[%d]+ Stopped\t\t%s\n", temp->stop_count, temp->cmd);
       	}
        else						// if other than last or last but one jobs.
        {
       		printf("[%d]  Stopped\t\t%s\n", temp->stop_count, temp->cmd);
       	}
}


// remove spaces from start function definition.
void remove_spaces_from_start(char *str)
{
        int i = 0;
        int j = 0;
        int flag = 0;

	// checking if space present at start.
        while(str[i] != '\0')
        {
                if(str[i] == ' ')
                {
                        flag = 1;
                        i++;
                }
                else
                {
                        break;
                }
        }

	// if space is present at start, then remove space at start by swapping characters.
        if(flag == 1)
        {
                while(str[i] != '\0')
                {
                        str[j] = str[i];
                        i++;
                        j++;
                }
                str[j] = '\0';
        }
}



