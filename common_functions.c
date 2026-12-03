//common_functions.c
#define _NO_IPC_
#include "header_in_common.h"

//reads int value in string and checks for mistakes
int readInt(char *linea){
	long value;
	char *end;

	errno=0;
	value = strtol(linea, &end, 10);
	TEST_ERROR;

	if(linea==end){
		printf("Error reading config values: No digits found in address %p\n", linea);
	} else if(value<0){
		printf("Error reading config values: negative value read in long variable %ld\n", value);
	} else if(*end=='\0' || strcmp(end,"\n")==0){
		if(value<=(long int)INT_MAX && value>=(long int)INT_MIN) {
			return (int)value;
		}
		printf("Error reading config values: negative value read in int variable (og value=%ld)\n", value);
	} else{
		printf("Error reading config values: Invalid character(s) in string in address %p\n", linea);
	}

	exit(EXIT_FAILURE);
}

//reads float value in string and checks for mistakes
float readFloat(char *linea){
	float value;
	char *end;

	errno=0;
	value = strtof(linea, &end);
	TEST_ERROR;

	if(linea==end){
		printf("Error reading config values: No digits found in address %p\n", linea);
	} else if(value<0){
		printf("Error reading config values: negative value read in long variable %f\n", value);
	} else if(*end=='\0' || strcmp(end,"\n")==0){
		return value;
	} else{
		printf("Error reading config values: Invalid character(s) in string in address %p\n", linea);
	}

	exit(EXIT_FAILURE);
}

