//operatore.h

#ifndef _WORKER_H_
#define _WORKER_H_

#define _KIDS_
#include "header_in_common.h"
#include "menu.h"


#define DISTRIB_TIME(limit,standard) ((rand()%((limit)*2*(standard)/100+1)) + ((100-(limit))*(standard)/100)) //da passargli la % e avg
#define MAX_LENGTH 128
#define NO_BREAK 0
#define GO_ON_BREAK 1
#define ALREADY_ON_BREAK 2

#define MAX_TIME_USER 2 //in sec in reality, min in simulation


struct _env{
    enum _station op_role;
    unsigned int AVG_SRVC;
    unsigned int NOF_PAUSE;
    unsigned int length_break;

    float PRICE_PRIMI;
    float PRICE_SECONDI;
    float PRICE_COFFEE;

    unsigned int EROGAZIONE_TIME_EXTREMES;
    unsigned long long N_NANO_SECS;
};


union _distributed{ //perche' o per contare distributed_plates, o contiene quanto e' stato pagato per quello distributed
    int distributed_plates;
    float money_today;
};

struct _worker_today{
    int nr_breaks;
    union _distributed distributed;
};

extern char **environ;

//var globali
extern int flg_pausa, flg_active_day, sizeDishes;//se flag-pausa=0, NON VUOLE fare pausa; se si', potrebbe fare pausa se non e' l'unico che lavora; e' il ris della probabilita' decideBreak
extern int msq_id_generale;
extern int semid_msg, semid_inizializzazione, semid_postazione,semid_shm; //per recuperare un msg(choice-ordine); per segnalare la fine dell'inizializzazione; delle risorse e racing postazione,della shmid; 
extern int shmid;
extern int day_sim;

extern struct _worker_today worker_today;

extern struct _data_simulation *data_simulation;

extern struct _env env_var;
extern volatile sig_atomic_t terminate_p, go_to_next_client;



void readEnvironment();

void serveDish();
void cassiere();
enum ansr gestisciRisorse(int id_plate);

void decideBreak();
void onBreak();
void resetShMData();
void updateShMData();
void resetWorkerData();

void calculateAvgStatistics();
void calculateLeftovers();
void endOfDay(const int type_exit);

void sigAlarmHandler(int signal);
void sigTermHandler(int signal);

void calculateTimespecVar(struct timespec *tempo, long long nsecs);


void blockSignal(int signal, sigset_t *orig_mask);
void unblockSignal(int signal);
void changeHandlers();



#endif