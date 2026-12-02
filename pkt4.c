#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <unistd.h>
#include <sys/wait.h>


typedef struct // making a stuct to store how what line the process belongs to and what it's contents are
{
//char *text;  the inital string from getline
char *download_name; // the name of the download
char *url; // the url that the user would like to download
char *secs; // how long the user would like to download the file for, it's optional and not needed
char *newline; // remove newline from getline
int line_num; // which number line is it associated with
} to_download;

to_download downloadcount[100]; // the array that we will be storing our struct in
size_t list =0; //how many lines were read

void freelist();

int main (int argc, char * argv[])
{

if (argc!=3)
{

	printf("you need to provide a file name and how many max proccess to have at the sme time\n");
	return 1;
}
	int current_child_process_count =0; //keeping track of how many child processes are alive at any single point in the program
	char * endptr;
	long p_limit;
	p_limit = strtol(argv[2],&endptr,10); // converting the number the user provided into an int
					      	
//	limit_fork(p_limit); // limiting the amount of max concert process the user would like to have
	
	FILE *fp = fopen(argv[1],"r"); // opening the file that the user provided
	if(fp==NULL)
	{
		perror("File did not open");
		return 1;
	}
	int i=0; // counter
	size_t cap=0; // initial value
	char *buff =NULL; // the buffer to store contents that getline gets
	while( i< 100 && getline(&buff,&cap,fp)>0) // so while getline does not reach EOF keep going and so long as the counter count doe not reach 100
	{	
		downloadcount[i].download_name = strdup(buff); // a copy of buff is made in the heap and that adress is bassed on to each stucts download_name
		if (downloadcount[i].download_name ==NULL) // check to make sure that it's not null
		{
			perror("Failed to duplicate string"); // if it did not copy properly end the program
			return 1;
		}
		list++; // this is how many lines there are in the text file
		downloadcount[i].line_num = i+1; // this is the number line that is assocaited with that index
			
		downloadcount[i].newline= strchr(downloadcount[i].download_name,'\n'); // this just removes the "\n" from the string from the beginning this way we won't have to 
										       // worry about removing it with url or secs
		if ((downloadcount[i].newline)!=NULL)
		{
			*downloadcount[i].newline = '\0'; // at this point our string will have a valid start and will also have a proper end that we can pass to curl
		
		}


		downloadcount[i].url= strchr(downloadcount[i].download_name,' '); // we are looking for the first space, since this will let us know what the url is
		if ((downloadcount[i].url)!=NULL) // if a ' ' is found when we can replace that space with a null terminator and we can make url downloadcount[i].url point to the url
		{
			*downloadcount[i].url = '\0'; 
			downloadcount[i].url = downloadcount[i].url+1; // we are passing the correct location of url going onwards rather than having to do url+1 everytime we want to use it


			downloadcount[i].secs = strchr(downloadcount[i].url,' '); // we know check to see if a sec argument was provided, if it was not provided it will be NULL by default
			if ((downloadcount[i].secs)!=NULL)
			{
				*downloadcount[i].secs = '\0';
				downloadcount[i].secs = downloadcount[i].secs+1;
			
				
			
			}
			
		}
		else
		{
			printf("no URL was found");
		}

		i++;
	
	}
	free(buff);
	buff =NULL;
	fclose(fp); // we no longer need to use the file at this point se we just close it
		
		pid_t pid;
		for (int j=0;j< list;j++)
		{
			pid =fork();
			if(pid<0)
			{
				perror("No child was produced");
				freelist();
				exit(1);
			}
			else if (pid==0)
			{	

				char *args[8];
				if (downloadcount[j].secs==NULL)
				{
					args[0]="curl";
					args[1]="-o";
					args[2]=downloadcount[j].download_name;
					args[3]="-s";
					args[4]=downloadcount[j].url;
					args[5]=NULL;
				}

				else
				{
					args[0]="curl";
					args[1]="-m";
					args[2]=downloadcount[j].secs;
					args[3]="-o";
					args[4]=downloadcount[j].download_name;
					args[5]="-s";
					args[6]=downloadcount[j].url;
					args[7]=NULL;


				}
			
				execvp("curl",args);
				perror("excev curl");
				return 1;
				
			}
			else // the parent process will limit how many child process are alowed to exist at one time and it will also print the information regard the task that child is doing
			{
				current_child_process_count++;
				if(current_child_process_count==p_limit) 
				{
					wait(NULL);
					current_child_process_count--;					
				}
				printf("process %d processing line #%d\n", pid,downloadcount[j].line_num);
				fflush(stdout);
			}
		
		}

		for (int z=0; z<current_child_process_count;z++) // after the parent has finished creating it's child process, if any are still live, it will wait for all of them
								 // to finish up before closing the program
		{
			wait(NULL);
		
		}
		freelist(); // making sure to free the items in the heap before closing the program

return 0;
}
void freelist()
{
	for (int k =0;k<list ;k++) // now that we are finished with downloading we need to go back and free the srings in the heap, whos address
				   // is stored in our struct
	{
		free(downloadcount[k].download_name);
		downloadcount[k].download_name=NULL;
	}
}
