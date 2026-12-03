//utente.h
#ifndef _USER_H_
#define _USER_H_


#define _KIDS_
#include "header_in_common.h"
#include "menu.h"


#define eating_time_primi 20
#define eating_time_secondi 30

#define RANDOM_PIATTI_OBBLIG(x) (rand()((x)-1)+1) //sceglie piatti da 1 a max permesso (da 0 a x-1, cosi' aggiungiamo 1 a entrambi estremi)

int eat_or_leave();
int getPlate(int msqid_gen, int plate, enum _station station, int nr_max_tries);

int chooseDishID(enum _station station);

int wantCoffee();
void payPlates(int msqid_gen);
void eat();
void calculateTimespecVar(struct timespec *tempo, long long nsecs);

void sigTermHandler(int signal);

void readEnvironment();
void endOfDay();
void endOfMeal();
void declareUnservedUser();
void declareServedUser();
void updateWaitingTime();

double diff_timespec_ns(struct timespec time2,struct timespec time1);

void blockSignal(int signal, sigset_t *orig_mask);
void unblockSignal(int signal);


//globali
extern struct choice_menu entire_order;
extern int semid_queue_stazione, semid_shm, shmid, not_eaten, msqid_shm, semid_inizializzazione;
extern long long N_NANO_SECS;

extern int *primi_finiti;
extern int *secondi_finiti;

extern struct _data_simulation *data_simulation;

extern double time_srvc_postazione[NOF_WORKER_ROLES+1];

extern volatile sig_atomic_t terminate_p;

#endif