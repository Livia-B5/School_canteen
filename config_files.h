//config_values.h
#ifndef _CONFIG_H
#define _CONFIG_H

#define _NO_IPC_
#include "header_in_common.h"


struct config_values{
	unsigned int AVG_SRVC[NOF_WORKER_ROLES];

	unsigned int NOF_WORKERS;
	unsigned int NOF_USERS;

	unsigned int NOF_SEATS[NOF_WORKER_ROLES+1];
	
	unsigned int SIM_DURATION;
	unsigned int N_NANO_SECS;
	unsigned int OVERLOAD_THRESHOLD;
	
	unsigned int AVG_REFILL[NOF_WORKER_ROLES-1];

	unsigned int MAX_PORZIONI_PRIMI;
	unsigned int MAX_PORZIONI_SECONDI;

	unsigned int NOF_PAUSE;
	float PRICE[NOF_WORKER_ROLES-1];

	unsigned int TIME_EXTREMES[NOF_WORKER_ROLES];

	unsigned int length_break; //in min
	unsigned int length_day; //in hours
};

void read_config_values();
void read_config_overload();
void read_config_sim();
void read_config();
void printConfigValues();


extern struct config_values cnf_values;

#endif