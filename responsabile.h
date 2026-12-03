//responsabile.h

#ifndef _RESPONSABILE_H_
#define _RESPONSABILE_H_

#include "header_in_common.h"
#include "config_files.h"
#include "menu.h"
#include <sys/shm.h>

#define WORKDAY_LENGTH(x) ((x)*60) //length of shift/day in hours is passed and it calculates how many minutes that is
#define NR_WORKERS_IN_STATION(tot_workers,role) ((tot_workers)/((NOF_WORKER_ROLES)+1)+((((tot_workers)%((NOF_WORKER_ROLES)+1))-1>=(role)) ? 1 : 0)) //given a total number of workers, it calculates how many can be assigned to the specified role
#define min(a,b) ((a)<(b) ? (a) : (b)) //finds the smallest value of the two

void createCassiere();
void createWorkerStazioneCibo(enum _station op_role);
void createUser();

void resetSemWorkerStation(enum _station op_role, int limit_worker_breaks);
void resetSem(enum _station max);
void feedResources();
void handleAlarm(int signal);
void handleIntTermSignal(int signal);
void changeTermHandlerFeeder();
void printEODData();
void changeHandlers();

void deleteIPC();
void changeHandlers();
void calculateTimespecVar(struct timespec *tempo, long long nsecs);
void createIPCs();
enum _station biggestValueIndex();

void endOfSimulation();
void endOfDay();

void blockSignal(int signal, sigset_t *orig_mask);
void unblockSignal(int signal);

//globali
extern int NR_DAY;
extern int semid_postazione_p, semid_postazione_s, semid_postazione_d_c, semid_postazione_c;
extern int semid_tables, semid_inizializzazione, semid_shm;
extern int msqid_p,msqid_s,msqid_d_c,msqid_c;
extern int shmid;

extern volatile sig_atomic_t terminate_sim, end_day;

extern pid_t *kids_p;

extern struct _data_simulation *data_simulation;

#endif